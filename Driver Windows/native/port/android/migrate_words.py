from pathlib import Path
import re,json
literals=re.compile(r'("(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'|//[^\n]*|/\*.*?\*/)',re.S)
longs=re.compile(r'\b(?:(?:unsigned|signed)\s+)?long\s+long(?:\s+int)?\b|\b(?:(?:unsigned|signed)\s+)?long(?:\s+int)?\b')
manifest=[]
for p in Path('src').rglob('*.c'):
 if len(p.parts)>3 or p.parent.name not in ('src','frontend','mcard','cred','iview','nfmv'):continue
 s=p.read_text();parts=literals.split(s);count=[0]
 def sub(m):
  if len(re.findall(r'\blong\b',m[0]))==2:return m[0]
  count[0]+=1
  return 'D1_ULONG' if m[0].startswith('unsigned') else 'D1_LONG'
 for i in range(0,len(parts),2):parts[i]=longs.sub(sub,parts[i])
 if count[0]:
  out=''.join(parts)
  if '#include "d1_port.h"' not in out:out='#include "d1_port.h"\n'+out
  p.write_text(out);manifest.append({'file':str(p),'types':count[0]})
Path('port/android/build/word-width-migration.json').write_text(json.dumps(manifest,indent=2))
print(sum(m['types'] for m in manifest),'legacy long types made explicit')
