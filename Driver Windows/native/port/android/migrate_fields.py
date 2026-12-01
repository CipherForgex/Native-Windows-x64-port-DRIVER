"""Migrate reads/stores of D1_PTR_TYPE fields using the original ARM32 AST.

Run once after introducing new storage fields. Macro-expanded sites and address-
of operations are deliberately left for manual conversion. Changes are logged.
"""
from pathlib import Path
import json
import subprocess

cc = Path.home() / 'AppData/Local/Android/Sdk/ndk/28.2.13676358/toolchains/llvm/prebuilt/windows-x86_64/bin/clang.exe'
flags = ['--target=armv7a-linux-androideabi28', '-fsyntax-only', '-std=gnu11', '-funsigned-char',
         '-DUSE_EXTENDED_PRIM_POINTERS=0', '-DUSE_PGXP=0', '-include', 'port/pc/pc_compat.h',
         '-Iinclude', '-Isrc', '-Iport/pc', '-Iport/android', '-Iport/psycross/include',
         '-Iport/psycross/include/psx', '-Wno-everything', '-ferror-limit=0', '-Xclang', '-ast-dump=json']
manifest = []
for path in sorted(Path('src').rglob('*.c')):
    if len(path.parts) > 3 or path.parent.name not in ('src','frontend','mcard','cred','iview','nfmv'):
        continue
    source = path.read_bytes().decode('ascii')
    proc = subprocess.run([str(cc), *flags, str(path)], capture_output=True, text=True)
    tree = json.loads(proc.stdout)
    fields = {}
    def find_fields(n):
        t = n.get('type', {}).get('qualType', '')
        expansion = n.get('range', {}).get('begin', {}).get('expansionLoc', {})
        if n.get('kind') == 'FieldDecl' and expansion.get('tokLen') in (11,12) and '*' in t and '(*' not in t:
            fields[n['id']] = t
        for child in n.get('inner', []): find_fields(child)
    find_fields(tree)

    def direct_location(location):
        if 'expansionLoc' not in location:
            return location
        expanded = location['expansionLoc']
        if 'includedFrom' in expanded or 'offset' not in expanded:
            return location
        start = expanded['offset']
        end = start + expanded.get('tokLen', 1)
        # Object-like aliases such as current are safe source spans. Function-
        # like macros have argument extents not represented by this location.
        if source[end:].lstrip().startswith('('):
            if source[start:end] not in ('PC_RAM', 'PC_SCRATCH'):
                return location
            cursor = end
            while source[cursor].isspace(): cursor += 1
            depth = 0
            for stop in range(cursor, len(source)):
                if source[stop] == '(': depth += 1
                elif source[stop] == ')':
                    depth -= 1
                    if depth == 0:
                        return {**expanded, 'tokLen': stop + 1 - start}
            return location
        return expanded

    def span(n):
        r = n.get('range', {}); b = direct_location(r.get('begin', {})); e = direct_location(r.get('end', {}))
        if any(k in x for x in (b,e) for k in ('includedFrom','expansionLoc','spellingLoc')): return None
        if any('file' in x and Path(x['file']).resolve() != path.resolve() for x in (b,e)): return None
        if 'offset' not in b or 'offset' not in e: return None
        a, z = b['offset'], e['offset'] + e.get('tokLen', 1)
        return (a,z) if 0 <= a < z <= len(source) else None

    def stored(n):
        if n.get('kind') in ('ParenExpr','ImplicitCastExpr') and n.get('inner'):
            return stored(n['inner'][0])
        if n.get('kind') == 'MemberExpr': return n.get('referencedMemberDecl') in fields
        if n.get('kind') == 'ArraySubscriptExpr': return stored(n['inner'][0])
        return False

    edits = []
    def walk(n):
        children = n.get('inner', []); t = n.get('type', {}).get('qualType', '')
        extent = span(n)
        if extent:
            if n.get('kind') == 'ImplicitCastExpr' and n.get('castKind') == 'LValueToRValue' and '*' in t and '(*' not in t and stored(children[0]):
                edits.append((extent, 'read', t.replace('unsigned long', 'unsigned int'), []))
            elif n.get('kind') == 'BinaryOperator' and n.get('opcode') == '=' and len(children) == 2 and stored(children[0]) and '*' in t and all(span(c) for c in children):
                edits.append((extent, 'write', t, [span(c) for c in children]))
            elif n.get('kind') == 'UnaryOperator' and n.get('opcode') in ('++','--') and stored(children[0]) and span(children[0]):
                edits.append((extent, 'advance', t, [span(children[0]), n['opcode'], n.get('isPostfix', False)]))
        for child in children: walk(child)
    walk(tree)

    def render(start, end, exclude=None):
        candidates = sorted((e for e in edits if e is not exclude and start <= e[0][0] and e[0][1] <= end), key=lambda e:(e[0][0], -e[0][1]))
        out = []; cursor = start
        for edit in candidates:
            (a,z), kind, t, parts = edit
            if a < cursor: continue
            if kind == 'read': replacement = f'D1_CAST_PTR({t}, {render(a,z,edit)})'
            elif kind == 'write': replacement = f'D1_STORE_PTR({render(*parts[0],edit)}, {render(*parts[1],edit)})'
            else: replacement = f'D1_ADVANCE_PTR({t}, {render(*parts[0],edit)}, {1 if parts[1]=="++" else -1}, {int(parts[2])})'
            out += [source[cursor:a], replacement]; cursor = z
        return ''.join(out) + source[cursor:end]
    if edits:
        path.write_bytes(render(0,len(source)).encode('ascii'))
        manifest.append({'file':str(path), 'edits':len(edits), 'expressions':[source[e[0][0]:e[0][1]] for e in edits]})
Path('port/android/build/field-migration.json').write_text(json.dumps(manifest,indent=2))
print(sum(m['edits'] for m in manifest), 'field operations migrated across',len(manifest),'files')
