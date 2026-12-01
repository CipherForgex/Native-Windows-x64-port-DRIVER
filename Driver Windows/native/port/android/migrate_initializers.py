"""Move address-bearing initializers to explicit post-mapping setup functions.

The original 32-bit initialization stays available. The ARM64 bootstrap must
register the native module's data region before calling these functions.
"""
from pathlib import Path
import re
import json

manifest_path = Path('port/android/build/initializer-migration.json')
manifest = json.loads(manifest_path.read_text()) if manifest_path.exists() else []
existing = {name for entry in manifest for name in entry['objects']}
for path in Path('src').glob('*.c'):
    source = path.read_text()
    edits, initializers = [], []
    pattern = r'^((?:(?:static|const)\s+)?(?:D1_PTR_VALUE\([^\n]+\)|[A-Za-z_]\w*(?:\s+[A-Za-z_]\w*)*)\s+\**\s*)([A-Za-z_]\w*)((?:\[[^\]\n]*\])*)\s*=\s*'
    for m in re.finditer(pattern, source, re.M):
        if m[2] in existing: continue
        start = m.end(); quote = None; escaped = False; depth = 0; end = None
        for i in range(start,len(source)):
            char = source[i]
            if quote:
                if escaped: escaped = False
                elif char == '\\': escaped = True
                elif char == quote: quote = None
            elif char in '\"\'': quote = char
            elif char in '{(': depth += 1
            elif char in '})': depth -= 1
            elif char == ';' and depth == 0:
                end = i; break
        if end is None: raise RuntimeError(f'Unterminated initializer in {path}')
        initializer = source[start:end]
        if 'D1_ENCODE' not in initializer and 'D1_FUNCTION_ENCODE' not in initializer and 'D1_CAST_PTR' not in initializer: continue
        name = m[2]
        declaration = f'{m[1]}{name}{m[3] or ""};'
        replacement = '#ifdef D1_ADDRESS32\n'+declaration+'\n#else\n'+source[m.start():end+1]+'\n#endif'
        edits.append((m.start(),end+1,replacement))
        initializers.append((name,initializer))
    if edits:
        for a,b,value in reversed(edits): source = source[:a]+value+source[b:]
        function = f'd1_init_data_{path.stem}'
        if function in source: function += '_extra' + str(len(manifest))
        source += f'\n#ifdef D1_ADDRESS32\nvoid {function}(void)\n{{\n'
        for name,value in initializers:
            source += f'    {{ __typeof__({name}) value = {value};\n      __builtin_memcpy(&{name}, &value, sizeof({name})); }}\n'
        source += '}\n#endif\n'
        path.write_text(source)
        manifest.append({'file':str(path),'function':function,'objects':[n for n,v in initializers]})
Path('port/android/build/initializer-migration.json').write_text(json.dumps(manifest,indent=2))
print(sum(len(m['objects']) for m in manifest),'initializers moved to',len(manifest),'explicit setup functions')
