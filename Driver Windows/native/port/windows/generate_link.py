"""Generate Windows-native callback and data mappings from BYOR split inputs."""
import argparse,importlib.util,json,os,re,subprocess
from pathlib import Path
from coff_sizes import object_sizes
p=argparse.ArgumentParser()
p.add_argument('--build',type=Path,required=True);p.add_argument('--split',type=Path,required=True)
p.add_argument('--toolchain',type=Path,required=True);p.add_argument('--objdump',type=Path,required=True)
a=p.parse_args();root=Path(__file__).resolve().parents[2];out=a.build.resolve()
spec=importlib.util.spec_from_file_location('pcgen',root/'port/pc/pc_gendata.py');g=importlib.util.module_from_spec(spec);spec.loader.exec_module(g)
nm=a.toolchain/'bin/llvm-nm.exe';os.environ['NM']=str(nm)
g.gen_fixups(str(a.split),str(out/'original_fixups.s'))
image=None;fix=[];decl=set()
for line in (out/'original_fixups.s').read_text().splitlines():
    m=re.match(r'pc_fixups_(\w+):',line)
    if m:image=m[1]
    m=re.match(r'\s*\.long (0x[0-9A-F]+), (.*)',line)
    if m:
        address,expr=m.groups();name=re.match(r'\w+',expr)[0];decl.add(name)
        fix.append((image,address,expr,name.startswith('func_') or name=='printf'))
objs=[str(p) for target in ['d1_game_objects','d1_platform_objects','d1_boot_objects'] for p in (out/'CMakeFiles'/f'{target}.dir').rglob('*.obj')]
functions=[];sizes={}
for obj in objs:
    sizes.update(object_sizes(a.objdump,obj))
    for line in subprocess.check_output([str(nm),'-S',obj],text=True).splitlines():
        fields=line.split()
        if len(fields)==4 and fields[2]=='T' and re.fullmatch(r'func_[0-9A-F]{5,8}',fields[3]):functions.append((int(fields[3][5:],16),fields[3]))
for _,n in functions:decl.add(n)
init=[]
for path in (root/'src').rglob('*.c'):
    if 'pilot' not in path.parts:init+=re.findall(r'void (d1_init_data_\w+|d1_register_pause_callbacks)\(void\)',path.read_text())
lines=['#include "d1_port.h"','#include <string.h>','#include <stdlib.h>','extern unsigned char pc_psxram[];']
lines += [f'extern unsigned char d1_symbol_{n}[] __asm__("{n}");' for n in sorted(decl) if n!='pc_psxram']
lines += [f'extern void {n}(void);' for n in sorted(set(init))]
lines += ['void d1_init_all_data(void) {']+[f' {n}();' for n in sorted(set(init))]+['}']
lines += ['void d1_register_functions(void) {']+[f' if(!d1_function_map(&d1_game_addresses,0x{address:x},(D1Function)d1_symbol_{n})) abort();' for address,n in functions if address<0xe0000]+['}']
lines += ['void d1_apply_fixups(const char *image) {']
for ov in ['main','frontend','mcard','cred','iview']:
    lines += [f' if(!strcmp(image,"{ov}")) {{']
    for im,address,expr,isfunc in fix:
        if im==ov:
            expr=re.sub(r'\b([A-Za-z_]\w*)\b',lambda m:'d1_symbol_'+m[0] if m[0] in decl and m[0]!='pc_psxram' else m[0],expr)
            lines += [f'  d1_address_store(pc_psxram+{address}, '+(f'd1_encode_function((D1Function)({expr}))' if isfunc else f'd1_require_encoding({expr})')+');']
    lines+=[' }']
lines+=['}'];(out/'d1_fixups.c').write_text('\n'.join(lines)+'\n')
cc=a.toolchain/'bin/x86_64-w64-mingw32-clang.exe'
subprocess.run([str(cc),'-DD1_ADDRESS32','-I'+str(root/'include'),'-I'+str(root/'port/android'),'-c',str(out/'d1_fixups.c'),'-o',str(out/'d1_fixups.obj')],check=True)
objs.append(str(out/'d1_fixups.obj'))
g.gen_syms(str(root),str(out/'d1_syms.ld'),objs,[str(out/'libd1_psycross.a')],symbol_sizes=sizes)
path=out/'d1_syms.ld';s=path.read_text();s=re.sub(r'PROVIDE\(pc_psxram = 0x0\);[^\n]*','',s);s=re.sub(r'PROVIDE\((\w+) = (0x[0-9A-F]+)\);',r'PROVIDE(\1 = pc_psxram + \2);',s)
# COFF absolute symbols do not receive PE base relocations. Define aliases in
# the first real section so their positive section offsets relocate with the image.
externs=re.findall(r'EXTERN\([^\n]+',s)
s=re.sub(r'EXTERN\([^\n]+\n','',s)
verbose=subprocess.check_output([str(a.objdump.parent/'ld.exe'),'--verbose'],text=True)
script=verbose.split('==================================================')[1]
marker='KEEP (*(SORT_NONE(.init)))'
assert marker in script
script=script.replace(marker,s+'\n'+marker,1)
path.write_text('\n'.join(externs)+'\n'+script)
(out/'symbol_sizes.json').write_text(json.dumps(sizes,indent=2))
print('Generated',len(fix),'fixups,',len(functions),'function mappings,',len(sizes),'object sizes')
