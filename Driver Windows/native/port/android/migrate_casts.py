"""Explicit migration aid: use Clang types, never guess pointer casts by regex.

Only direct source locations are changed. Macro expansions and function-pointer
casts are left for manual review. A manifest records every old/new expression.
Run from the repository root with --apply to write the source changes.
"""
from pathlib import Path
import argparse
import json
import subprocess

parser = argparse.ArgumentParser()
parser.add_argument('--apply', action='store_true')
args = parser.parse_args()
cc = Path.home() / 'AppData/Local/Android/Sdk/ndk/28.2.13676358/toolchains/llvm/prebuilt/windows-x86_64/bin/clang.exe'
flags = ['--target=aarch64-linux-android28', '-fsyntax-only', '-std=gnu11', '-funsigned-char',
         '-DUSE_EXTENDED_PRIM_POINTERS=0', '-DUSE_PGXP=0', '-DD1_ADDRESS32',
         '-include', 'port/pc/pc_compat.h', '-Iinclude', '-Isrc', '-Iport/pc', '-Iport/android',
         '-Iport/psycross/include', '-Iport/psycross/include/psx', '-Wno-everything',
         '-ferror-limit=0', '-Xclang', '-ast-dump=json']
manifest = []
for path in sorted(Path('src').rglob('*.c')):
    if len(path.parts) > 3 or path.parent.name not in ('src', 'frontend', 'mcard', 'cred', 'iview', 'nfmv'):
        continue
    # Clang offsets count bytes, including any CRLFs. Keep those bytes intact.
    source = path.read_bytes().decode('utf-8')
    if not source.isascii():
        raise SystemExit(f'Non-ASCII source needs byte-offset handling: {path}')
    proc = subprocess.run([str(cc), *flags, str(path)], capture_output=True, text=True)
    tree = json.loads(proc.stdout)
    edits = []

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

    def span(node):
        r = node.get('range', {})
        b, e = direct_location(r.get('begin', {})), direct_location(r.get('end', {}))
        if any(k in x for x in (b, e) for k in ('includedFrom', 'spellingLoc', 'expansionLoc')):
            return None
        if any('file' in x and Path(x['file']).resolve() != path.resolve() for x in (b, e)):
            return None
        if 'offset' not in b or 'offset' not in e:
            return None
        return b['offset'], e['offset'] + e.get('tokLen', 1)

    def walk(node):
        if node.get('kind') in ('CStyleCastExpr', 'ImplicitCastExpr') and node.get('inner'):
            kind = node.get('castKind')
            full, operand = span(node), span(node['inner'][0])
            target = node['type']['qualType']
            original = node['inner'][0].get('type', {}).get('qualType', '')
            if full and operand and 0 <= full[0] <= operand[0] < operand[1] <= full[1] <= len(source):
                if (node.get('kind') == 'ImplicitCastExpr' or source[full[0]] == '(') and '(*' not in target and '(*' not in original:
                    if kind == 'IntegralToPointer' and 'intptr' not in original:
                        edits.append((*full, *operand, 'decode', target))
                    elif kind == 'PointerToIntegral' and target in ('int', 'unsigned int', 'uint', 'u_int'):
                        edits.append((*full, *operand, 'encode', target))
        for child in node.get('inner', []):
            walk(child)
    walk(tree)

    def render(start, end, exclude=None):
        candidates = sorted((e for e in edits if e != exclude and start <= e[0] and e[1] <= end),
                            key=lambda e: (e[0], -e[1]))
        result, cursor = [], start
        for edit in candidates:
            b, e, ob, oe, kind, target = edit
            if b < cursor:
                continue
            value = render(ob, oe, edit)
            replacement = (f'D1_CAST_PTR({target}, {value})' if kind == 'decode'
                           else f'(({target})D1_ENCODE({value}))')
            result.extend((source[cursor:b], replacement))
            cursor = e
        return ''.join(result) + source[cursor:end]

    if edits:
        new_source = render(0, len(source))
        manifest.append({'file': str(path), 'casts': len(edits),
                         'expressions': [source[e[0]:e[1]] for e in edits]})
        if args.apply:
            path.write_bytes(new_source.encode('utf-8'))
Path('port/android/build/cast-migration.json').write_text(json.dumps(manifest, indent=2))
print(f'{sum(m["casts"] for m in manifest)} explicit casts across {len(manifest)} source files')
