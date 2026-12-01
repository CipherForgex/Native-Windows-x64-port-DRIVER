"""Fetch pinned open-source build dependencies; never downloads game data."""
from pathlib import Path
import subprocess

DEPS = {
    'SDL': ('https://github.com/libsdl-org/SDL.git', '5d249570393f7a37e037abf22cd6012a4cc56a71'),
    'openal-soft': ('https://github.com/kcat/openal-soft.git', 'dc7d7054a5b4f3bec1dc23a42fd616a0847af948'),
}

def main():
    root=Path(__file__).resolve().parent/'deps';root.mkdir(exist_ok=True)
    for name,(url,commit) in DEPS.items():
        dest=root/name
        if not dest.exists():
            subprocess.run(['git','clone','--no-checkout',url,str(dest)],check=True)
            subprocess.run(['git','-C',str(dest),'checkout','--detach',commit],check=True)
        head=subprocess.check_output(['git','-C',str(dest),'rev-parse','HEAD'],text=True).strip()
        dirty=subprocess.check_output(['git','-C',str(dest),'status','--porcelain'],text=True).strip()
        if head!=commit or dirty:
            raise RuntimeError(str(dest)+' differs from the pinned clean dependency; inspect it before proceeding.')
        print(name,head)

if __name__=='__main__':main()
