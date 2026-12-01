"""Extract only the six reference executables directly from a private raw disc image."""
from pathlib import Path
import hashlib,json,struct,datetime
import argparse
parser=argparse.ArgumentParser(description=__doc__)
parser.add_argument('disc',type=Path,help='Your own raw MODE2/2352 BIN image')
parser.add_argument('output',type=Path,help='Directory for the six extracted files')
args=parser.parse_args()
disc=args.disc
out=args.output
out.mkdir(parents=True,exist_ok=True)
wanted={'SLUS_008.42','FRONTEND.BIN','MCARD.BIN','CRED.BIN','IVIEW.BIN','NFMV.EXE'}
found=[]
with disc.open('rb') as f:
    def sector(lba):
        f.seek(lba*2352);raw=f.read(2352)
        assert len(raw)==2352 and raw[15]==2, 'Expected Mode 2 raw sector'
        assert not raw[18]&0x20, 'Expected Form 1 file data'
        return raw[24:2072]
    def read_file(lba,size):
        return b''.join(sector(lba+i) for i in range((size+2047)//2048))[:size]
    def walk(lba,size,parent=''):
        data=read_file(lba,size);i=0
        while i<len(data):
            n=data[i]
            if not n:i=(i//2048+1)*2048;continue
            r=data[i:i+n];i+=n
            assert len(r)>=34
            name=r[33:33+r[32]]
            if name in (b'\0',b'\1'):continue
            name=name.decode('ascii').split(';')[0]
            elba=struct.unpack_from('<I',r,2)[0];size=struct.unpack_from('<I',r,10)[0]
            if r[25]&2:walk(elba,size,parent+name+'/')
            elif name in wanted:
                assert not any(x['name']==name for x in found)
                content=read_file(elba,size);(out/name).write_bytes(content)
                found.append({'name':name,'disc_path':parent+name,'start_lba':elba,
                    'file_bytes':size,'sha256':hashlib.sha256(content).hexdigest()})
    pvd=sector(16);assert pvd[:7]==b'\x01CD001\x01'
    root=pvd[156:190];walk(struct.unpack_from('<I',root,2)[0],struct.unpack_from('<I',root,10)[0])
assert {x['name'] for x in found}==wanted
with disc.open('rb') as f:disc_hash=hashlib.file_digest(f,'sha256').hexdigest()
report={'extracted_at_utc':datetime.datetime.now(datetime.timezone.utc).isoformat(),
    'disc_filename':disc.name,'disc_bytes':disc.stat().st_size,'disc_sha256':disc_hash,
    'image_format':'BIN/CUE single MODE2/2352 track, ISO9660 filesystem',
    'extraction':'Read directory records from the image; extract exact file lengths from Mode 2 Form 1 user data.',
    'files':sorted(found,key=lambda x:x['name']),
    'scope':'Six executable files inside the original disc image. No rebuilt whole-disc image was produced or compared.'}
(out/'disc-extraction.json').write_text(json.dumps(report,indent=2)+'\n')
print(json.dumps(report,indent=2))
