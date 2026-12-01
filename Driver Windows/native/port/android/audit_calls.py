"""Check native call boundaries, resolving legacy __asm__ linkage aliases.
Uses Clang syntax/AST inspection only; produces no object files or APK.
"""
from pathlib import Path
import concurrent.futures
import json
import re
import subprocess

from android_env import ndk_tool
cc=ndk_tool('clang')
flags = ['--target=aarch64-linux-android28', '-DD1_ADDRESS32', '-DUSE_EXTENDED_PRIM_POINTERS=0', '-DUSE_PGXP=0', '-std=gnu11', '-include', 'port/pc/pc_compat.h', '-Iinclude', '-Isrc', '-Iport/pc', '-Iport/android', '-Iport/psycross/include', '-Iport/psycross/include/psx', '-Iport/android/deps/SDL/include', '-Wno-everything', '-fsyntax-only', '-Xclang', '-ast-dump=json']
sources = [p for p in Path('src').rglob('*.c') if 'pilot' not in p.parts and p.name != 'xmplay.c'] + list(Path('port/pc').glob('*.c'))


def typ(node):
    value = node.get('type', {})
    return value.get('desugaredQualType', value.get('qualType', ''))


def original(node):
    # Stale prototypes may have already implicitly truncated the expression.
    while node.get('inner') and node.get('kind') in ('ImplicitCastExpr', 'ParenExpr'):
        node = node['inner'][0]
    return node


def scan(path):
    result = subprocess.run([str(cc), *flags, str(path)], capture_output=True, text=True, timeout=30)
    error = {'file': str(path), 'error': result.stderr[-2000:]} if result.returncode else None
    if not result.stdout:
        return [], [], error
    tree = json.loads(result.stdout)
    definitions, calls, declarations = [], [], {}

    def walk(node):
        inner = node.get('inner', [])
        if node.get('kind') == 'FunctionDecl':
            # mangledName contains the AsmLabelAttr linkage spelling.
            symbol = node.get('mangledName', node['name'])
            declarations[node['id']] = symbol
            if any(child.get('kind') == 'CompoundStmt' for child in inner):
                definitions.append({'file': str(path), 'name': node['name'], 'symbol': symbol,
                                    'static': node.get('storageClass') == 'static',
                                    'args': [typ(child) for child in inner if child.get('kind') == 'ParmVarDecl'],
                                    'return': typ(node).split('(')[0].strip()})
        if node.get('kind') == 'CallExpr' and inner:
            function = original(inner[0])
            declaration = function.get('referencedDecl', {})
            if declaration.get('kind') == 'FunctionDecl':
                arguments = [original(child) for child in inner[1:]]
                calls.append({'file': str(path), 'name': declaration['name'],
                              'declaration_id': declaration['id'], 'return': typ(node),
                              'args': [typ(arg) for arg in arguments],
                              'null_args': [i for i, arg in enumerate(arguments)
                                            if arg.get('kind') == 'IntegerLiteral' and arg.get('value') == '0'],
                              'location': node.get('range', {}).get('begin', {})})
        for child in inner:
            walk(child)

    walk(tree)
    for call in calls:
        call['symbol'] = declarations.get(call.pop('declaration_id'), call['name'])
    return definitions, calls, error


def isptr(value):
    return '*' in value or '[' in value


def isint(value):
    return bool(re.fullmatch(r'(unsigned |signed )?(int|long|short|char|long long)|D1Address|u_int|uint|uint32_t|int32_t', value))


def mismatch(first, second):
    return (isptr(first) and isint(second)) or (isint(first) and isptr(second))


if __name__ == '__main__':
    with concurrent.futures.ThreadPoolExecutor(max_workers=2) as pool:
        results = list(pool.map(scan, sources))
    external = {entry['symbol']: entry for defs, calls, error in results for entry in defs if not entry['static']}
    local = {(entry['file'], entry['symbol']): entry for defs, calls, error in results for entry in defs}
    issues = []
    for defs, calls, error in results:
        for call in calls:
            definition = local.get((call['file'], call['symbol']), external.get(call['symbol']))
            if not definition:
                continue
            differences = []
            if mismatch(call['return'], definition['return']):
                differences.append({'return': True, 'actual': call['return'], 'expected': definition['return']})
            for index, (argument, parameter) in enumerate(zip(call['args'], definition['args'])):
                if mismatch(argument, parameter) and not (index in call['null_args'] and isptr(parameter)):
                    differences.append({'argument': index + 1, 'actual': argument, 'expected': parameter})
            if differences:
                call['mismatches'] = differences
                call['definition'] = definition
                issues.append(call)
    errors = [error for defs, calls, error in results if error]
    Path('port/android/build/call-audit.json').write_text(json.dumps(issues, indent=2))
    Path('port/android/build/call-audit-errors.json').write_text(json.dumps(errors, indent=2))
    print(len(issues), 'pointer/integer call mismatches; details in build/call-audit.json')
    print(len(errors), 'translation units had syntax errors; details in build/call-audit-errors.json')
    for issue in issues:
        print(issue['file'], issue['name'], '=>', issue['symbol'], issue['mismatches'])
