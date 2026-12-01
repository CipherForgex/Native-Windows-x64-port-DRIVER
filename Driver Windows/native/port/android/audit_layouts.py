from pathlib import Path
import subprocess,re,json,concurrent.futures
from android_env import ndk_tool
cc=ndk_tool('clang')
base=['-fsyntax-only','-std=gnu11','-funsigned-char','-DUSE_EXTENDED_PRIM_POINTERS=0','-DUSE_PGXP=0','-include','port/pc/pc_compat.h','-Iinclude','-Isrc','-Iport/pc','-Iport/android','-Iport/psycross/include','-Iport/psycross/include/psx','-Wno-everything','-ferror-limit=0','-Xclang','-fdump-record-layouts-complete']
paths=[p for p in Path('src').rglob('*.c') if len(p.parts)<=3 and p.parent.name in ('src','frontend','mcard','cred','iview','nfmv')]
def parse(text):
 result={}
 for block in text.split('*** Dumping AST Record Layout'):
  lines=block.strip().splitlines()
  if not lines:continue
  title=re.match(r'\s*0\s*\|\s*(.*)',lines[0]);size=re.search(r'\[sizeof=(\d+), align=(\d+)\]',block)
  if not title or not size:continue
  if 'src/' not in title[1] and 'src\\' not in title[1] and 'include/structs.h' not in title[1] and 'include/frontend.h' not in title[1] and 'include/mcard.h' not in title[1]:continue
  result[title[1]]={'size':int(size[1]),'align':int(size[2]),'layout':lines}
 return result
def run(path):
 reports=[]
 for target,defs in [('armv7a-linux-androideabi28',[]),('aarch64-linux-android28',['-DD1_ADDRESS32'])]:
  proc=subprocess.run([str(cc),'--target='+target,*defs,*base,str(path)],capture_output=True,text=True)
  reports.append((parse(proc.stdout),proc.returncode,proc.stderr))
 before,after=reports[0][0],reports[1][0]
 return {'file':str(path),'compile_exit_codes':[r[1] for r in reports], 'differences':[{'record':name,'arm32':v,'arm64':after[name]} for name,v in before.items() if name in after and (v['size'],v['align'])!=(after[name]['size'],after[name]['align'])]}
with concurrent.futures.ThreadPoolExecutor(max_workers=2) as pool: results=list(pool.map(run,paths))
Path('port/android/build/layout-audit.json').write_text(json.dumps(results,indent=2))
for r in results:
 if r['differences'] or any(r['compile_exit_codes']):print(r['file'],r['compile_exit_codes'],'changed records',len(r['differences']))
print('Total:',sum(len(r['differences']) for r in results))
