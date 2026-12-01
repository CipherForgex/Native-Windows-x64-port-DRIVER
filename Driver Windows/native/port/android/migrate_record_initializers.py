"""Encode pointer-valued initializers for migrated record fields.
The ARM32 AST supplies the record schema and array element order; native pointer
arrays outside those records are deliberately not changed by this pass.
"""
from pathlib import Path
import json, subprocess
cc=Path.home()/'AppData/Local/Android/Sdk/ndk/28.2.13676358/toolchains/llvm/prebuilt/windows-x86_64/bin/clang.exe'
flags=['--target=armv7a-linux-androideabi28','-fsyntax-only','-std=gnu11','-funsigned-char','-DUSE_EXTENDED_PRIM_POINTERS=0','-DUSE_PGXP=0','-include','port/pc/pc_compat.h','-Iinclude','-Isrc','-Iport/pc','-Iport/android','-Iport/psycross/include','-Iport/psycross/include/psx','-Wno-everything','-ferror-limit=0','-Xclang','-ast-dump=json']
manifest=[]
for path in Path('src').rglob('*.c'):
    if len(path.parts)>3 or path.parent.name not in ('src','frontend','mcard','cred','iview','nfmv'):continue
    source=path.read_bytes().decode('ascii')
    tree=json.loads(subprocess.run([str(cc),*flags,str(path)],capture_output=True,text=True).stdout)
    records={}; aliases={}; edits={}
    def collect(n):
        if n.get('kind')=='RecordDecl' and n.get('completeDefinition'):
            records[n['id']]=[c for c in n.get('inner',[]) if c.get('kind')=='FieldDecl']
            if n.get('name'):aliases['struct '+n['name']]=n['id']
        if n.get('kind')=='TypedefDecl':
            for c in n.get('inner',[]):
                if 'ownedTagDecl' in c:aliases[n['name']]=c['ownedTagDecl']['id']
        for c in n.get('inner',[]):collect(c)
    collect(tree)
    def location(loc):
        loc=loc.get('expansionLoc',loc)
        if 'includedFrom' in loc or 'offset' not in loc:return None
        start=loc['offset']; end=start+loc.get('tokLen',1)
        if end>len(source):return None
        pos=end
        while pos<len(source) and source[pos].isspace():pos+=1
        if pos<len(source) and source[pos]=='(' and source[start:end].isidentifier():
            depth=0
            for i in range(pos,len(source)):
                if source[i]=='(':depth+=1
                elif source[i]==')':
                    depth-=1
                    if not depth:end=i+1;break
        return start,end
    def encode(n):
        if n.get('kind')=='InitListExpr':
            for c in n.get('inner',[]):encode(c)
            return
        r=n.get('range',{});b=location(r.get('begin',{}));e=location(r.get('end',{}))
        if not b or not e or not 0<=b[0]<e[1]<=len(source):return
        text=source[b[0]:e[1]]
        if text.strip() in ('0','NULL') or any(m in text for m in ('D1_ENCODE','D1_FUNCTION_ENCODE','D1_MENU_')):return
        t=n.get('type',{}).get('qualType','')
        macro='D1_FUNCTION_ENCODE' if '(*' in t else 'D1_ENCODE'
        edits[(b[0],e[1])]=f'{macro}({text})'
    def walk(n):
        if n.get('kind')=='InitListExpr':
            name=n.get('type',{}).get('qualType','');fields=records.get(aliases.get(name),[])
            for field,value in zip(fields,n.get('inner',[])):
                expansion=field.get('range',{}).get('begin',{}).get('expansionLoc',{})
                if expansion.get('tokLen') in (11,12):encode(value)
        for c in n.get('inner',[]):walk(c)
    walk(tree)
    if edits:
        for (a,b),value in sorted(edits.items(),reverse=True):source=source[:a]+value+source[b:]
        path.write_bytes(source.encode('ascii'));manifest.append({'file':str(path),'initializers':len(edits)})
Path('port/android/build/record-initializers.json').write_text(json.dumps(manifest,indent=2))
print(sum(x['initializers'] for x in manifest),'pointer initializers converted')
