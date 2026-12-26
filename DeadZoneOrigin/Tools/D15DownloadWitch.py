"""Reproduce the exact CC0 GLB shipped in D15, verifying SHA256."""
from pathlib import Path
import hashlib, urllib.request
ROOT=Path(__file__).resolve().parents[1]/'SourceArt'/'D15Witch'
URL='https://grab3d.com/dl/witch-rigged/witch-rigged.glb'
SHA='8e3bfc4c5969ef4b2c88f25a1122709ad3cd728c87b744af60519560d634c63d'
SIZE=15563920
def run():
    ROOT.mkdir(parents=True,exist_ok=True)
    file=ROOT/'Witch.glb'
    if file.exists() and file.stat().st_size==SIZE and hashlib.sha256(file.read_bytes()).hexdigest()==SHA:return True
    tmp=file.with_suffix('.partial')
    try:
        req=urllib.request.Request(URL,headers={'User-Agent':'DeadZoneOrigin/D15'})
        with urllib.request.urlopen(req,timeout=60) as response:
            data=response.read(SIZE+1)
        if len(data)!=SIZE or hashlib.sha256(data).hexdigest()!=SHA:
            raise RuntimeError('Source asset changed; review its license and integrity manually.')
        tmp.write_bytes(data);tmp.replace(file)
    finally:
        if tmp.exists():tmp.unlink()
    return True
if __name__=='__main__':run()
