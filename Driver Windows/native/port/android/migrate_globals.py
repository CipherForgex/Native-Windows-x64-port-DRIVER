"""Convert game-symbol pointer storage and its typed uses, using the ARM32 AST.
Function-pointer declarations and complex declarators are recorded for follow-up.
This pass does not alter host/platform globals outside the game symbol map.
"""
from pathlib import Path
import json,re,subprocess
cc=Path.home()/'AppData/Local/Android/Sdk/ndk/28.2.13676358/toolchains/llvm/prebuilt/windows-x86_64/bin/clang.exe'
flags=['--target=armv7a-linux-androideabi28','-fsyntax-only','-std=gnu11','-funsigned-char','-DUSE_EXTENDED_PRIM_POINTERS=0','-DUSE_PGXP=0','-include','port/pc/pc_compat.h','-Iinclude','-Isrc','-Iport/pc','-Iport/android','-Iport/psycross/include','-Iport/psycross/include/psx','-Wno-everything','-ferror-limit=0','-Xclang','-ast-dump=json']
symbols=set()
for p in Path('.').glob('symbol_addrs*.txt'):
    symbols.update(re.findall(r'^\s*(\w+)\s*=',p.read_text(),re.M))
manifest=[]
for path in Path('src').rglob('*.c'):
    if len(path.parts)>3 or path.parent.name not in ('src','frontend','mcard','cred','iview','nfmv'):continue
    source=path.read_bytes().decode('ascii')
    tree=json.loads(subprocess.run([str(cc),*flags,str(path)],capture_output=True,text=True).stdout)
    variables={}; edits=[]; skipped=[]
    def direct_location(loc):
        if 'expansionLoc' not in loc:return loc
        expanded=loc['expansionLoc']
        spelling=loc.get('spellingLoc',{})
        if expanded.get('isMacroArgExpansion') and 'offset' in spelling and 'includedFrom' not in spelling:
            return spelling
        if 'offset' not in expanded or 'includedFrom' in expanded:return loc
        start=expanded['offset'];end=start+expanded.get('tokLen',1);pos=end
        while pos<len(source) and source[pos].isspace():pos+=1
        if pos<len(source) and source[pos]=='(':
            depth=0
            for stop in range(pos,len(source)):
                if source[stop]=='(':depth+=1
                elif source[stop]==')':
                    depth-=1
                    if depth==0:return {**expanded,'tokLen':stop+1-start}
        return expanded

    def span(n):
        r=n.get('range',{});b=direct_location(r.get('begin',{}));e=direct_location(r.get('end',{}))
        if any('offset' not in x or any(k in x for k in ('includedFrom','spellingLoc','expansionLoc')) for x in (b,e)):return None
        a,z=b['offset'],e['offset']+e.get('tokLen',1)
        return (a,z) if 0<=a<z<=len(source) else None
    def collect(n,local=False):
        name=n.get('name','');t=n.get('type',{}).get('qualType','');dt=n.get('type',{}).get('desugaredQualType',t)
        if n.get('kind')=='VarDecl' and (not local or n.get('storageClass')=='extern') and (name in symbols or name.startswith('D_')) and '*' in dt:
            extent=span(n);loc=n.get('loc',{}).get('offset');base=re.sub(r'(\[[^\]]*\])+$','',t)
            if n.get('range',{}).get('begin',{}).get('expansionLoc',{}).get('tokLen')==12:
                variables[n['id']]=n
            elif not extent or loc is None or not extent[0]<=loc<extent[1] or '(*' in base:
                skipped.append(name)
            elif ',' in source[extent[0]:loc] or source[extent[1]:].lstrip().startswith(','):
                skipped.append(name)
            else:
                variables[n['id']]=n
                storage=n.get('storageClass','')
                prefix=(storage+' ' if storage else '')+f'D1_PTR_VALUE({base}) '
                edits.append(((extent[0],loc),'declaration',prefix,[]))
        for c in n.get('inner',[]):collect(c,local or n.get('kind')=='FunctionDecl')
    collect(tree)
    def stored(n):
        if n.get('kind') in ('ImplicitCastExpr','ParenExpr') and n.get('inner'):return stored(n['inner'][0])
        if n.get('kind')=='DeclRefExpr':return n.get('referencedDecl',{}).get('id') in variables
        if n.get('kind')=='ArraySubscriptExpr':return stored(n['inner'][0])
        return False
    def init_value(n):
        if n.get('kind')=='InitListExpr':
            for c in n.get('inner',[]):init_value(c)
            return
        extent=span(n)
        if extent:
            text=source[extent[0]:extent[1]]
            if text.strip() not in ('0','NULL') and 'D1_ENCODE' not in text and 'D1_FUNCTION_ENCODE' not in text:
                edits.append((extent,'encode','',[]))
    def walk(n):
        extent=span(n);children=n.get('inner',[]);t=n.get('type',{}).get('qualType','')
        if extent and not source[extent[0]:extent[1]].lstrip().startswith(('D1_STORE_PTR(', 'D1_CAST_PTR(', 'D1_ADVANCE_PTR(', 'D1_ENCODE(')):
            if n.get('id') in variables and n.get('init') and children:
                init_value(children[-1])
            elif n.get('kind')=='ImplicitCastExpr' and n.get('castKind')=='LValueToRValue' and stored(children[0]) and '*' in t:
                prefix=source[:extent[0]];after=source[extent[1]:].lstrip()
                already=False
                for macro in ('D1_CAST_PTR','D1_PTR','D1_ENCODE'):
                    if macro+'(' in prefix and after.startswith(')'):
                        args=prefix.rsplit(macro+'(',1)[1]
                        if (macro=='D1_ENCODE' and not args.strip()) or (',' in args and not args.rsplit(',',1)[1].strip()):already=True
                if not already:edits.append((extent,'read',t,[]))
            elif n.get('kind')=='BinaryOperator' and n.get('opcode')=='=' and len(children)==2 and stored(children[0]) and '*' in t and all(span(c) for c in children):
                edits.append((extent,'write',t,[span(c) for c in children]))
            elif n.get('kind')=='UnaryOperator' and n.get('opcode') in ('++','--') and stored(children[0]) and span(children[0]):
                edits.append((extent,'advance',t,[span(children[0]),n['opcode'],n.get('isPostfix',False)]))
        for c in children:walk(c)
    walk(tree)
    def render(a,z,exclude=frozenset()):
        candidates=sorted((e for e in edits if id(e) not in exclude and a<=e[0][0] and e[0][1]<=z),key=lambda e:(e[0][0],-e[0][1],0 if e[1]=='encode' else 1))
        out=[];cursor=a
        for e in candidates:
            (b,end),kind,t,parts=e
            if b<cursor:continue
            if kind=='declaration':value=t
            elif kind=='read':value=f'D1_CAST_PTR({t}, {render(b,end,exclude | {id(e)})})'
            elif kind=='encode':value=f'D1_ENCODE({render(b,end,exclude | {id(e)})})'
            elif kind=='write':value=f'D1_STORE_PTR({render(*parts[0],exclude | {id(e)})}, {render(*parts[1],exclude | {id(e)})})'
            else:value=f'D1_ADVANCE_PTR({t}, {render(*parts[0],exclude | {id(e)})}, {1 if parts[1]=="++" else -1}, {int(parts[2])})'
            out.extend((source[cursor:b],value));cursor=end
        return ''.join(out)+source[cursor:z]
    if edits:
        result=render(0,len(source))
        if '#include "d1_port.h"' not in result:result='#include "d1_port.h"\n'+result
        path.write_bytes(result.encode('ascii'))
    if edits or skipped:manifest.append({'file':str(path),'globals':sorted({n['name'] for n in variables.values()}),'edits':len(edits),'skipped':sorted(set(skipped))})
Path('port/android/build/global-migration.json').write_text(json.dumps(manifest,indent=2))
print(sum(len(m['globals']) for m in manifest),'global pointer declarations/views;',sum(m['edits'] for m in manifest),'edits')
