"""Make file-local game record fields explicit about the original 32-bit ABI.
Uses Clang field declarations and source locations; ambiguous multi-declarator
statements are reported, not rewritten. Existing address fields are skipped.
"""
from pathlib import Path
import subprocess, json, re
cc=Path.home()/'AppData/Local/Android/Sdk/ndk/28.2.13676358/toolchains/llvm/prebuilt/windows-x86_64/bin/clang.exe'
flags=['--target=aarch64-linux-android28','-DD1_ADDRESS32','-fsyntax-only','-std=gnu11','-funsigned-char','-DUSE_EXTENDED_PRIM_POINTERS=0','-DUSE_PGXP=0','-include','port/pc/pc_compat.h','-Iinclude','-Isrc','-Iport/pc','-Iport/android','-Iport/psycross/include','-Iport/psycross/include/psx','-Wno-everything','-ferror-limit=0','-Xclang','-ast-dump=json']
manifest=[]
for path in Path('src').rglob('*.c'):
    if len(path.parts)>3 or path.parent.name not in ('src','frontend','mcard','cred','iview','nfmv'): continue
    source=path.read_bytes().decode('ascii'); edits=[]; skipped=[]
    proc=subprocess.run([str(cc),*flags,str(path)],capture_output=True,text=True)
    tree=json.loads(proc.stdout)
    def walk(n):
        if n.get('kind')=='FieldDecl' and n.get('name'):
            r=n.get('range',{}); b=r.get('begin',{}); e=r.get('end',{}); loc=n.get('loc',{})
            if all('offset' in x and not any(k in x for k in ('includedFrom','spellingLoc','expansionLoc')) for x in (b,e,loc)):
                start,end=b['offset'],e['offset']+e.get('tokLen',1); at=loc['offset']; name=n['name']
                if 0<=start<=at<end<=len(source) and source[at:at+len(name)]==name:
                    prefix=source[start:at]; suffix=source[at+len(name):end]
                    t=n.get('type',{}).get('qualType',''); desugared=n.get('type',{}).get('desugaredQualType',t)
                    if '*' in desugared:
                        if ',' in prefix or '{' in prefix or 'unnamed' in t:
                            skipped.append(source[start:end])
                        else:
                            if '(*' in t:
                                replacement=f'D1_PTR_VALUE({t}) {name}'
                            else:
                                arrays=re.search(r'(\[[^\]]*\])+$',t)
                                if arrays: t=t[:arrays.start()]
                                replacement=f'D1_PTR_VALUE({t}) {name}{suffix}'
                            edits.append((start,end,replacement))
                    elif re.fullmatch(r'(?:unsigned )?long(?:\[[^\]]*\])*',t) and ',' not in prefix:
                        replacement=('D1_ULONG ' if t.startswith('unsigned') else 'D1_LONG ')+name+suffix
                        edits.append((start,end,replacement))
        for c in n.get('inner',[]):walk(c)
    walk(tree)
    # Reject overlapping edits (multiple declarators sharing the type spelling).
    clean=[]
    for edit in sorted(set(edits)):
        if any(edit[0]<b and a<edit[1] for a,b,_ in edits if (a,b)!=(edit[0],edit[1])):
            skipped.append(source[edit[0]:edit[1]])
        else: clean.append(edit)
    if clean:
        for a,b,value in reversed(clean):source=source[:a]+value+source[b:]
        path.write_bytes(source.encode('ascii'))
    if clean or skipped:manifest.append({'file':str(path),'changed':len(clean),'skipped':skipped})
Path('port/android/build/record-migration.json').write_text(json.dumps(manifest,indent=2))
print(sum(m['changed'] for m in manifest),'fields converted;',sum(len(m['skipped']) for m in manifest),'ambiguous fields left for review')
