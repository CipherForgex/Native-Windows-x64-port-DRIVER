"""Package native Windows code and notices; never copy game assets or saves."""
import argparse,hashlib,shutil,subprocess,zipfile
from pathlib import Path
p=argparse.ArgumentParser(description=__doc__)
p.add_argument('--build',type=Path,default=Path(__file__).resolve().parent/'build')
p.add_argument('--toolchain',type=Path,required=True)
p.add_argument('--deps',type=Path,required=True)
p.add_argument('--output',type=Path,required=True)
a=p.parse_args();root=Path(__file__).resolve().parents[2];out=a.output.resolve()
out.mkdir(parents=True,exist_ok=True)
if any(out.iterdir()):raise SystemExit('Use an empty output directory; existing files are left untouched.')
files=[a.build/'driver.exe',a.build/'deps/SDL/SDL2d.dll',a.toolchain/'bin/libc++.dll',a.toolchain/'bin/libunwind.dll']
for src in files:shutil.copy2(src,out/src.name)
subprocess.run([str(a.toolchain/'bin/llvm-strip.exe'),'--strip-debug',str(out/'driver.exe')],check=True)
licenses=out/'licenses';licenses.mkdir()
for src,name in [(a.deps/'SDL/LICENSE.txt','SDL.txt'),(a.deps/'openal-soft/COPYING','OpenAL-Soft.txt'),
    (a.toolchain/'LICENSE.TXT','LLVM.txt'),(root/'port/psycross/LICENSE','PsyCross.txt')]:
    shutil.copy2(src,licenses/name)
shutil.copy2(root/'BUILD_WINDOWS_BYOR.md',out/'BUILD_WINDOWS_BYOR.md')
(out/'Start Driver.cmd').write_text('@echo off\ncd /d "%~dp0"\ndriver.exe\nif errorlevel 1 pause\n')
(out/'README.txt').write_text('Driver - native Windows x64 development build\n\n'
    'Place your own supported pcdata folder beside driver.exe, then double-click Start Driver.cmd.\n'
    'Use Driver US Rev 1 / USA v1.1 (SLUS-00842). UK/PAL has not been validated.\n'
    'No game assets, BIOS, WSL environment, or PS1 CPU emulator are included.\n\n'
    'Driving: W/S accelerate/brake, A/D steer (or arrows), Space handbrake, Left Shift burnout, Esc pause/resume.\nMenus: WASD/arrows navigate, Enter confirms, Backspace goes back. Options > View Controls shows the guide.\n'
    'Alt+Enter toggles fullscreen. The original copyright screen appears before the menu.\n'
    'Saves are written to card1.mcd. Keep this folder writable.\n\n'
    'Build/source/data instructions: BUILD_WINDOWS_BYOR.md. Preserve the licenses directory.\n'
    'This is a native development port, not a claim that every mission/peripheral has been tested.\n')
manifest=[]
for path in sorted(out.rglob('*')):
    if path.is_file():manifest.append(hashlib.sha256(path.read_bytes()).hexdigest()+'  '+path.relative_to(out).as_posix())
(out/'SHA256SUMS.txt').write_text('\n'.join(manifest)+'\n')
archive=out.with_suffix('.zip')
with zipfile.ZipFile(archive,'w',zipfile.ZIP_DEFLATED,compresslevel=9) as z:
    for path in sorted(out.rglob('*')):
        if path.is_file():z.write(path,out.name+'/'+path.relative_to(out).as_posix())
print(archive,hashlib.sha256(archive.read_bytes()).hexdigest())
