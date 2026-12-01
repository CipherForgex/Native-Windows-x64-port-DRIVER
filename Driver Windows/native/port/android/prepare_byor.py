"""Validate the owner's extracted game and regenerate private linker inputs.

Run pc_extract.py on your own US Rev 1 BIN/CUE first. The extracted data and
generated output are local build products and must never be committed.
"""
import argparse, hashlib, shutil, subprocess, sys
from pathlib import Path

FILES={
 'SLUS_008.42':'94b44a84de2f9fa2dcaf120db2e7b3d74bc70d3d',
 'FRONTEND.BIN':'62f9e054eccd83f0aa688b6e1b5aad5693f35849',
 'MCARD.BIN':'d25d51e8bf2226168551f46da83b238f7a62754b',
 'CRED.BIN':'ea5a8e516f3642789131882aa5a2d17edd09ad4d',
 'IVIEW.BIN':'8ef018b016a0fd9679c87659ef16433fac2d26da',
 'NFMV.EXE':'45592283155ef3bcf04d64d68aa5b54d7dc87834',
}

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('pcdata',type=Path)
    parser.add_argument('--output-dir',type=Path,help='Optional private split output directory for validation.')
    args=parser.parse_args()
    data=args.pcdata.resolve(); root=Path(__file__).resolve().parents[2]
    if not (data/'DISC.LBA').is_file():raise SystemExit('DISC.LBA missing: use pc_extract.py on your own raw BIN/CUE first.')
    indexed={}
    for p in data.rglob('*'):
        if p.is_file():indexed.setdefault(p.name.upper(),[]).append(p)
    matched={}
    for name,expected in FILES.items():
        matches=[p for p in indexed.get(name,[]) if hashlib.sha1(p.read_bytes()).hexdigest()==expected]
        if len(matches)!=1:raise SystemExit(name+': expected exactly one matching US Rev 1 file; found '+str(len(matches)))
        matched[name]=matches[0]
    split=(args.output_dir or root/'port/android/build/split').resolve();(split/'orig').mkdir(parents=True,exist_ok=True)
    for name,p in matched.items():shutil.copy2(p,split/'orig'/name)
    for pattern in ['*.yaml','symbol_addrs*.txt','reloc_addrs*.txt','undefined_syms_manual.txt']:
        for p in root.glob(pattern):shutil.copy2(p,split/p.name)
    # Splat resolves extensions relative to the isolated split directory.
    source=root/'tools/splat_ext'
    if source.is_dir():shutil.copytree(source,split/'tools/splat_ext',dirs_exist_ok=True)
    for target in ['slus_008.42','frontend','mcard','cred','iview']:
        subprocess.run([sys.executable,'-m','splat','split',target+'.yaml'],cwd=split,check=True)
    print('Validated six original files and regenerated private data/fixup inputs:',split)

if __name__=='__main__':main()
