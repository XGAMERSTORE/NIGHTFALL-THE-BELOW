"""DEAD ZONE D8: obtain six CC BY 4.0 animated infected GLBs from vinish.dev.

Run with Python 3 on your own Windows machine. Blender 4.x is used for FBX conversion.
Official download URLs were checked against the publisher's zombie model page.
Files are not bundled into the project. The game itself does not perform downloads.
"""
from __future__ import annotations
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import urllib.request

PROJECT=Path(__file__).resolve().parent.parent
SOURCE=PROJECT/'SourceArt'/'D8Zombies'
FBX=SOURCE/'FBX'
BASE='https://vinish-models.pages.dev/zombies/'
MODELS={
 'Walker':'zombie-walker.glb',
 'Woman':'zombie-woman.glb',
 'Runner':'zombie-runner.glb',
 'Brute':'zombie-brute.glb',
 'Nurse':'zombie-nurse.glb',
 'Soldier':'zombie-soldier.glb',
}
CREDIT='3D Zombie models by vinish.dev (https://vinish.dev/free-3d-models/zombies), CC BY 4.0'

def blender_exe():
    candidates=[os.getenv('BLENDER_EXE'),shutil.which('blender')]
    for root in [Path(os.getenv('ProgramFiles','C:/Program Files')) /'Blender Foundation',
                 Path(os.getenv('ProgramFiles(x86)','C:/Program Files (x86)'))/'Blender Foundation']:
        if root.exists():
            candidates.extend(str(p) for p in sorted(root.glob('Blender */blender.exe'),reverse=True))
    return next((str(p) for p in candidates if p and Path(p).is_file()),None)

def verify_glb(path):
    size=path.stat().st_size
    if not (150_000 <= size <= 50_000_000):
        raise ValueError(f'Invalid GLB length: {size}')
    with path.open('rb') as f:
        head=f.read(12)
    if head[:4]!=b'glTF' or int.from_bytes(head[4:8],'little')!=2 or int.from_bytes(head[8:12],'little')!=size:
        raise ValueError('Invalid glTF 2.0 binary header/length')
    return hashlib.sha256(path.read_bytes()).hexdigest()

def download(url,path):
    partial=path.with_suffix('.partial')
    try:
        req=urllib.request.Request(url,headers={'User-Agent':'DeadZoneOrigin-D8-AssetInstaller/1.0'})
        with urllib.request.urlopen(req,timeout=55) as remote,partial.open('wb') as file:
            if not remote.geturl().startswith('https://vinish-models.pages.dev/zombies/'):
                raise ValueError('Unexpected download redirect; refused')
            size=0
            while True:
                chunk=remote.read(128*1024)
                if not chunk: break
                size+=len(chunk)
                if size>50_000_000: raise ValueError('File too large')
                file.write(chunk)
        verify_glb(partial)
        partial.replace(path)
    finally:
        if partial.exists(): partial.unlink()

def run():
    SOURCE.mkdir(parents=True,exist_ok=True)
    FBX.mkdir(parents=True,exist_ok=True)
    blender=blender_exe()
    print('[D8] Zombie models: vinish.dev, CC BY 4.0 (credit REQUIRED).')
    print('[D8] Blender:',blender or 'NOT FOUND (download GLBs only)')
    report={}; failed=0
    for key,filename in MODELS.items():
        path=SOURCE/filename
        url=BASE+filename
        try:
            if not path.is_file():
                print('[D8] Download:',url)
                download(url,path)
            digest=verify_glb(path)
            record={'source':url,'sha256_local':digest,'license':'CC BY 4.0','author':'vinish.dev'}
            # Publisher does not supply a public SHA256 manifest; hash records the downloaded bytes.
            if blender:
                converter=PROJECT/'Tools'/'D8BlenderZombieFBX.py'
                cmd=[blender,'--background','--factory-startup','--python',str(converter),'--',str(path),str(FBX),key]
                result=subprocess.run(cmd,capture_output=True,text=True,timeout=300)
                needed=[FBX/f'{key}.fbx']+[FBX/f'{key}_{a}.fbx' for a in ('Idle','Walk','Attack','Death')]
                if result.returncode or not all(f.is_file() and f.stat().st_size>1000 for f in needed):
                    print('[D8] BLENDER FAIL',key,result.stdout[-1200:],result.stderr[-1200:])
                    failed+=1
                    record['fbx_ready']=False
                else:
                    record['fbx_ready']=True
                    print('[D8] FBX OK:',key)
            else:
                record['fbx_ready']=False
            report[key]=record
        except Exception as exc:
            failed+=1
            report[key]={'error':str(exc),'source':url}
            print('[D8] ERROR:',key,exc)
    (SOURCE/'D8_download_report.json').write_text(json.dumps(report,indent=2,ensure_ascii=False),encoding='utf8')
    (SOURCE/'CREDITS.txt').write_text(CREDIT+'\nLicense: https://creativecommons.org/licenses/by/4.0/\n',encoding='utf8')
    print('[D8] Done. Errors:',failed,'Report:',SOURCE/'D8_download_report.json')
    if not blender: print('[D8] Install Blender 4.x and rerun for FBX export.')
    if not failed and blender: print('[D8] Next: Unreal Editor > Tools > Execute Python Script > D8ImportInUnreal.py')
    return 0 if not failed and blender else 1

if __name__=='__main__':sys.exit(run())
