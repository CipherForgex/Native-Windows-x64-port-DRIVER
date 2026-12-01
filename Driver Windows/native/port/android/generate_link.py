"""Generate ARM64 pointer fixups and original-address symbol aliases."""
import importlib.util,os,re,subprocess
from pathlib import Path
from android_env import ndk_tool, build_dir
root=Path(__file__).resolve().parents[2];out=build_dir();os.chdir(root)
spec=importlib.util.spec_from_file_location('pcgen',root/'port/pc/pc_gendata.py');g=importlib.util.module_from_spec(spec);spec.loader.exec_module(g)
nm=ndk_tool('llvm-nm');os.environ['NM']=str(nm)
g.gen_fixups(str(root/'port/android/build/split'),str(out/'original_fixups.s'))
image=None;fix=[];decl=set()
for line in (out/'original_fixups.s').read_text().splitlines():
 m=re.match(r'pc_fixups_(\w+):',line)
 if m:image=m[1]
 m=re.match(r'\s*\.long (0x[0-9A-F]+), (.*)',line)
 if m:
  a,expr=m.groups();name=re.match(r'\w+',expr)[0];decl.add(name)
  fix.append((image,a,expr,name.startswith('func_') or name=='printf'))
objs=[str(p) for target in ['d1_game_objects','d1_platform_objects','d1_boot_objects'] for p in (out/'CMakeFiles'/f'{target}.dir').rglob('*.o')]
functions=[]
for obj in objs:
 for line in subprocess.check_output([str(nm),'-S',obj],text=True).splitlines():
  p=line.split()
  if len(p)==4 and p[2]=='T' and re.fullmatch(r'func_[0-9A-F]{5,8}',p[3]):functions.append((int(p[3][5:],16),p[3]))
for _,n in functions:decl.add(n)
init=[]
for p in (root/'src').rglob('*.c'):
 if 'pilot' not in p.parts:init+=re.findall(r'void (d1_init_data_\w+|d1_register_pause_callbacks)\(void\)',p.read_text())
lines=['#include "d1_port.h"','#include <string.h>','#include <stdlib.h>','extern unsigned char pc_psxram[];']
lines += [f'extern unsigned char d1_symbol_{n}[] __asm__("{n}");' for n in sorted(decl) if n!='pc_psxram']
lines += [f'extern void {n}(void);' for n in sorted(set(init))]
lines += ['void d1_init_all_data(void) {']+[f' {n}();' for n in sorted(set(init))]+['}']
lines += ['void d1_register_functions(void) {']+[f' if(!d1_function_map(&d1_game_addresses,0x{a:x},(D1Function)d1_symbol_{n})) abort();' for a,n in functions if a<0xe0000]+['}']
lines += ['void d1_apply_fixups(const char *image) {']
for ov in ['main','frontend','mcard','cred','iview']:
 lines += [f' if(!strcmp(image,"{ov}")) {{']
 for im,a,expr,isfunc in fix:
  if im==ov:
   expr=re.sub(r'\b([A-Za-z_]\w*)\b',lambda m:'d1_symbol_'+m[0] if m[0] in decl else m[0],expr)
   lines += [f'  d1_address_store(pc_psxram+{a}, '+(f'd1_encode_function((D1Function)({expr}))' if isfunc else f'd1_require_encoding({expr})')+');']
 lines+=[' }']
lines+=['}'];(out/'d1_fixups.c').write_text('\n'.join(lines)+'\n')
# Include fixup references when computing aliases.
cc=ndk_tool('clang')
subprocess.run([str(cc),'--target=aarch64-linux-android28','-DD1_ADDRESS32','-fPIC','-Iinclude','-Iport/android','-c',str(out/'d1_fixups.c'),'-o',str(out/'d1_fixups.o')],check=True)
objs.append(str(out/'d1_fixups.o'))
g.gen_syms(str(root),str(out/'d1_syms.ld'),objs,[str(out/'libd1_psycross.a')])
p=out/'d1_syms.ld';s=p.read_text();s=re.sub(r'PROVIDE\(pc_psxram = 0x0\);[^\n]*','',s);s=re.sub(r'PROVIDE\((\w+) = (0x[0-9A-F]+)\);',r'PROVIDE(\1 = pc_psxram + \2);',s);p.write_text(s)
print('Generated',len(fix),'data fixups and',len(functions),'function mappings')

