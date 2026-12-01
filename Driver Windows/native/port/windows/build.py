"""Build the native x64 Windows executable from source and local BYOR split inputs."""
import argparse,os,subprocess,sys,shutil
from pathlib import Path
p=argparse.ArgumentParser(description=__doc__)
for name in ('cmake','ninja','toolchain','binutils','deps','split'):
    p.add_argument('--'+name,type=Path,required=True)
p.add_argument('--build',type=Path,default=Path(__file__).resolve().parent/'build')
p.add_argument('--jobs',default='6')
a=p.parse_args();source=Path(__file__).resolve().parent
env=os.environ.copy();env['PATH']=str(a.toolchain.resolve()/'bin')+os.pathsep+env['PATH']
def run(args):subprocess.run([str(x).replace('\\','/') if str(x).startswith('-D') else str(x) for x in args],env=env,check=True)
config=[a.cmake,'-S',source,'-B',a.build,'-G','Ninja',
    '-DCMAKE_BUILD_TYPE=Debug','-DCMAKE_MAKE_PROGRAM='+str(a.ninja.resolve()),
    '-DCMAKE_C_COMPILER='+str(a.toolchain.resolve()/'bin/x86_64-w64-mingw32-clang.exe'),
    '-DCMAKE_CXX_COMPILER='+str(a.toolchain.resolve()/'bin/x86_64-w64-mingw32-clang++.exe'),
    '-DCMAKE_RC_COMPILER='+str(a.toolchain.resolve()/'bin/x86_64-w64-mingw32-windres.exe'),
    '-DD1_GNU_LD='+str(a.binutils.resolve()/'ld.exe'),'-DD1_DEPS='+str(a.deps.resolve())]
run(config)
run([a.cmake,'--build',a.build,'--target','d1_game_objects','d1_platform_objects','d1_boot_objects','d1_psycross','d1_port_tests','d1_rle_tests','d1_mcard_tests','d1_keyboard_tests','-j',a.jobs])
run([sys.executable,source/'generate_link.py','--build',a.build,'--split',a.split,
    '--toolchain',a.toolchain,'--objdump',a.binutils/'objdump.exe'])
run(config)
run([a.cmake,'--build',a.build,'--target','driver','-j',a.jobs])
for src in [a.build/'deps/SDL/SDL2d.dll',a.toolchain/'bin/libc++.dll',a.toolchain/'bin/libunwind.dll']:
    shutil.copy2(src,a.build/src.name)
run([a.cmake.parent/'ctest.exe','--test-dir',a.build,'--output-on-failure'])
