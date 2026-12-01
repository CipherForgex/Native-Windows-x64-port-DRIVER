from pathlib import Path
import subprocess,json,concurrent.futures
root=Path.cwd()
from android_env import ndk_tool
cc=ndk_tool('clang')
flags=['-fsyntax-only','-std=gnu11','-funsigned-char','-DUSE_EXTENDED_PRIM_POINTERS=0','-DUSE_PGXP=0','-include','port/pc/pc_compat.h','-Iinclude','-Isrc','-Iport/pc','-Iport/android','-Iport/psycross/include','-Iport/psycross/include/psx','-Wno-everything','-Werror=int-conversion','-Werror=pointer-to-int-cast','-Werror=int-to-pointer-cast','-ferror-limit=0']
sources=list(Path('src').glob('*.c'))
for sub in ['frontend','mcard','cred','iview','nfmv']: sources+=list((Path('src')/sub).glob('*.c'))
logs=Path('port/android/build/compile');logs.mkdir(parents=True,exist_ok=True)
def run(src):
 p=subprocess.run([str(cc),'--target=aarch64-linux-android28','-DD1_ADDRESS32',*flags,str(src)],capture_output=True,text=True)
 log=p.stdout+p.stderr
 (logs/(str(src).replace('\\','_').replace('/','_')+'.log')).write_text(log)
 return {'file':str(src),'errors':log.count('error:'),'exit_code':p.returncode}
with concurrent.futures.ThreadPoolExecutor(max_workers=2) as pool: result=list(pool.map(run,sources))
(logs/'summary.json').write_text(json.dumps(result,indent=2))
print('files',len(result),'clean',sum(x['exit_code']==0 for x in result),'errors',sum(x['errors'] for x in result))
print('\n'.join(f"{r['file']}: {r['errors']}" for r in result if r['errors']))

raise SystemExit(1 if any(r["exit_code"] for r in result) else 0)
