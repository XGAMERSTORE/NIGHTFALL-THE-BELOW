# -*- coding: utf-8 -*-
"""DEAD ZONE: ORIGIN - unified installation entry point.

Windows (no Unreal Python module):
    py -3 Tools\\DEAD_ZONE_INSTALOVAT_VSE.py --prepare
Unreal Editor:
    Tools > Execute Python Script > Tools/DEAD_ZONE_INSTALOVAT_VSE.py

All older helper scripts remain in Tools; they are called automatically.
Never trusts a downloaded asset as executable code and never overwrites source GLBs.
"""
from __future__ import annotations

import datetime
import json
import os
from pathlib import Path
import runpy
import shutil
import subprocess
import sys
import traceback

PROJECT = Path(__file__).resolve().parent.parent
TOOLS = PROJECT / "Tools"
SAVED = PROJECT / "Saved"
SAVED.mkdir(parents=True, exist_ok=True)
LOGFILE = SAVED / "DEAD_ZONE_INSTALACE_VSE_LOG.txt"
SUMMARY = SAVED / "DEAD_ZONE_INSTALACE_VSE_VYSLEDEK.json"
OUTCOMES = []

def log(message):
    line = "[DZ ALL] " + str(message)
    print(line)
    with LOGFILE.open("a", encoding="utf-8") as f:
        f.write(line + "\n")
    if "unreal" in sys.modules:
        try:
            import unreal
            unreal.log(line)
        except Exception:
            pass

def stage(name, function, required=False):
    log("START " + name)
    try:
        result = function()
        if result is False or (isinstance(result, int) and not isinstance(result, bool) and result != 0):
            raise RuntimeError("Navratovy kod oznacuje chybu: " + str(result))
        OUTCOMES.append({"stage": name, "status": "OK"})
        log("OK " + name)
        return True
    except Exception as exc:
        OUTCOMES.append({"stage": name, "status": "FAILED", "error": str(exc)})
        log("FAILED " + name + ": " + str(exc))
        log(traceback.format_exc())
        if required:
            raise
        return False

def save_report(mode):
    data = {"mode": mode, "date": datetime.datetime.now().isoformat(timespec="seconds"),
            "stages": OUTCOMES,
            "successful": sum(x['status']=='OK' for x in OUTCOMES),
            "failed": sum(x['status']!='OK' for x in OUTCOMES)}
    SUMMARY.write_text(json.dumps(data, ensure_ascii=False, indent=2), encoding="utf-8")
    log("REPORT " + str(SUMMARY))
    log("TOTAL: %s OK / %s FAILED" % (data['successful'], data['failed']))
    return data

def run_python_helper(filename):
    path = TOOLS / filename
    if not path.is_file():
        raise FileNotFoundError("Chybi pomocny skript: " + str(path))
    # Existing scripts use `if __name__ == '__main__': run()` in some cases.
    # Run in a private namespace; no changes to project-wide sys.argv.
    namespace = runpy.run_path(str(path), run_name="__dz_tool__")
    if callable(namespace.get("run")) and filename in {
        "D7PrepareCC0Characters.py", "D8GetZombies.py", "D7ImportRealCharactersInUnreal.py",
        "D8ImportInUnreal.py", "D13ImportSabrinaInUnreal.py", "D14ImportFamiliarInUnreal.py", "D15ImportWitchInUnreal.py",
        "D6InstallResidentLocomotionInUnreal.py", "SetupD5TownNavigationInUnreal.py"}:
        return namespace['run']()
    return True

def blender_exe():
    for value in (os.environ.get('BLENDER_EXE'), shutil.which('blender')):
        if value and Path(value).is_file():
            return str(value)
    for program in (os.environ.get('ProgramFiles',r'C:\Program Files'),
                    os.environ.get('ProgramFiles(x86)',r'C:\Program Files (x86)')):
        folder = Path(program) / 'Blender Foundation'
        if folder.is_dir():
            versions = sorted(folder.glob('Blender */blender.exe'), reverse=True)
            if versions:
                return str(versions[0])
    return None

def glb_uses_meshopt(file):
    """Detect the extension inside glTF GLB JSON chunk; no decoding or trust needed."""
    import struct
    with Path(file).open('rb') as f:
        header = f.read(20)
        if len(header) < 20 or header[:4] != b'glTF':
            return False
        size = struct.unpack_from('<I', header, 12)[0]
        if size > 32*1024*1024 or header[16:20] != b'JSON':
            return False
        content = f.read(size)
    return b'EXT_meshopt_compression' in content

def try_repair_d7_meshopt():
    """Fix D7 Blender 4.5 EXT_meshopt_compression import failures.

    Requires Node.js+npx. glTF Transform `copy` decodes meshopt to plain GLB,
    after which the existing Blender exporter can read it. Originals are kept.
    """
    fbx = PROJECT / 'SourceArt' / 'D7Characters' / 'FBX'
    glb_dir = PROJECT / 'SourceArt' / 'D7Characters'
    blender = blender_exe()
    npx = shutil.which('npx.cmd') or shutil.which('npx')
    if not blender:
        raise RuntimeError('Blender nebyl nalezen. Nainstaluj Blender a opakuj BAT.')
    names = ('CasualWalker','Hiker','DogWalker','RoadWorker')
    bad = [name for name in names if not all(
        (fbx / (name+suffix+'.fbx')).is_file() and
        (fbx / (name+suffix+'.fbx')).stat().st_size>2000
        for suffix in ('','_Idle','_Walk'))]
    if not bad:
        log('D7 ctyri postavy jiz maji FBX: preskakuji prekonvertovani.')
        return True
    glb_files = [glb_dir / (name+'.glb') for name in bad]
    if not all(f.exists() for f in glb_files):
        raise RuntimeError('Chybi D7 GLB soubory: '+', '.join(str(f) for f in glb_files if not f.exists()))
    if not npx and any(glb_uses_meshopt(f) for f in glb_files):
        raise RuntimeError('D7 GLB jsou Meshopt komprimovane. Nainstaluj Node.js LTS (obsahuje npx), potom spust BAT znovu. Zombie a Sabrina se pritom zachovaji.')
    successes = 0
    for name in bad:
        original = glb_dir / (name + '.glb')
        source = original
        if glb_uses_meshopt(original):
            source = glb_dir / (name + '_UNCOMPRESSED.glb')
            if not source.is_file() or glb_uses_meshopt(source):
                log('D7 '+name+': rozbaluji EXT_meshopt_compression pres glTF Transform (npm).')
                # npx fetches official npm package when not already installed.
                cmd = [npx, '--yes', '@gltf-transform/cli', 'copy', str(original), str(source)]
                proc = subprocess.run(cmd, capture_output=True, text=True, timeout=360,
                                      cwd=str(PROJECT), errors='replace')
                if proc.returncode or not source.is_file() or glb_uses_meshopt(source):
                    log(proc.stdout[-1200:] + '\n' + proc.stderr[-1200:])
                    log('D7 '+name+': rozbaleni selhalo; puvodni GLB zustava.')
                    continue
        converter = TOOLS / 'D7BlenderGLBtoFBX.py'
        cmd = [blender, '--background', '--factory-startup','--python',str(converter),
               '--',str(source),str(fbx),name]
        try:
            proc = subprocess.run(cmd, capture_output=True, text=True, timeout=360,
                                  cwd=str(PROJECT), errors='replace')
        except subprocess.TimeoutExpired:
            log('D7 '+name+': Blender timeout')
            continue
        expected=[fbx/(name+suffix+'.fbx') for suffix in ('','_Idle','_Walk')]
        if proc.returncode or not all(f.exists() and f.stat().st_size>2000 for f in expected):
            log('D7 '+name+': Blender stale selhal:\n'+proc.stdout[-1200:]+'\n'+proc.stderr[-1200:])
        else:
            successes += 1
            log('D7 '+name+': FBX OK (vcetne Idle a Walk)')
    if successes != len(bad):
        raise RuntimeError('D7 oprava dokoncena jen pro '+str(successes)+'/'+str(len(bad))+' postav. Viz log.')
    return True

def prepare():
    log('Priprava vsech dostupnych assetu: D7 + D8 + D13')
    def d7():
        # Original converter may report error because Blender 4.5 lacks Meshopt.
        # Do not mark the entire step as failed until fallback decompression runs.
        try:
            run_python_helper('D7PrepareCC0Characters.py')
        except Exception as exc:
            log('D7 zakladni prevod nevysel ('+str(exc)+'); zkousim Meshopt fallback.')
        return try_repair_d7_meshopt()
    stage('D7 lide: stazeni, Meshopt oprava a Blender FBX', d7)
    def d8():
        source = PROJECT/'SourceArt'/'D8Zombies'/'FBX'
        keys=('Walker','Woman','Runner','Brute','Nurse','Soldier')
        if all((source/(key+'_'+anim+'.fbx')).is_file() and
               (source/(key+'_'+anim+'.fbx')).stat().st_size>1000
               for key in keys for anim in ('Idle','Walk','Attack','Death')) and all(
               (source/(key+'.fbx')).is_file() and (source/(key+'.fbx')).stat().st_size>1000
               for key in keys):
            log('D8: vsech sest zombie modelu i animaci uz ma FBX; preskakuji stahovani.')
            return True
        return run_python_helper('D8GetZombies.py')
    stage('D8 zombie + FBX', d8)
    def sabrina():
        blender=blender_exe()
        if not blender:
            raise RuntimeError('Blender nenalezen; nelze vytvorit Sabrinu.')
        outputs=PROJECT/'SourceArt'/'D10Sabrina'
        files=[outputs/x for x in ('Sabrina.fbx','Sabrina_Idle.fbx','Sabrina_Walk.fbx','Sabrina_Cast.fbx')]
        if all(f.is_file() and f.stat().st_size>1000 for f in files):
            log('D13 Sabrina FBX uz existuji. Nebudu je zbytecne generovat.')
            return True
        script=TOOLS/'D13_CreateSabrinaSecondaryMotion_Blender.py'
        proc=subprocess.run([blender,'--background','--factory-startup','--python',str(script)],
                            cwd=str(PROJECT),capture_output=True,text=True,timeout=420,errors='replace')
        log(proc.stdout[-2200:]+'\n'+proc.stderr[-800:])
        if proc.returncode or not all(f.is_file() and f.stat().st_size>1000 for f in files):
            raise RuntimeError('D13 Blender export neselhal bez chyby. Zkontroluj log a SourceArt/D10Sabrina.')
        return True
    stage('D13 model a animace Sabriny', sabrina)
    def familiar():
        out=PROJECT/'SourceArt'/'D14Familiar'
        files=[out/x for x in ('Familiar.fbx','Familiar_Idle.fbx','Familiar_Walk.fbx')]
        if all(f.is_file() and f.stat().st_size>1000 for f in files): return True
        blender=blender_exe()
        if not blender: raise RuntimeError('Blender not found')
        proc=subprocess.run([blender,'--background','--factory-startup','--python',str(TOOLS/'D14_CreateFamiliar_Blender.py')],capture_output=True,text=True,timeout=420,errors='replace')
        log(proc.stdout[-1800:]+'\n'+proc.stderr[-800:])
        return proc.returncode==0 and all(f.is_file() and f.stat().st_size>1000 for f in files)
    stage('D14 originalni kocour + animace',familiar)
    def d15():
        out=PROJECT/'SourceArt/D15Witch'
        files=[out/f for f in ('Witch.fbx','Witch_Idle.fbx','Witch_Walk.fbx','Witch_Run.fbx','Witch_Cast.fbx','T_Witch_BaseColor.png','T_Witch_Normal.png','T_Witch_Roughness.png','T_Witch_Metallic.png')]
        if all(f.is_file() and f.stat().st_size>1000 for f in files):return True
        downloader=runpy.run_path(str(TOOLS/'D15DownloadWitch.py'))
        if not downloader['run']():return False
        blender=blender_exe()
        if not blender:raise RuntimeError('D15: Blender not found')
        proc=subprocess.run([blender,'--background','--factory-startup','--python',str(TOOLS/'D15PrepareWitch_Blender.py')],capture_output=True,text=True,timeout=420,errors='replace')
        log(proc.stdout[-1800:]+'\n'+proc.stderr[-800:])
        return proc.returncode==0 and all(f.is_file() and f.stat().st_size>1000 for f in files)
    stage('D15 model a PBR textury',d15)
    data=save_report('windows-prepare')
    log('DALSI KROK: Unreal Editor > Tools > Execute Python Script > Tools/DEAD_ZONE_INSTALOVAT_VSE.py')
    return 0 if not data['failed'] else 2

def in_unreal():
    import unreal
    log('Unreal import: zaklad, priroda, skaly, domy, hnizda, pocasi, zombie, Sabrina.')
    # Remaster already chains ImportArt + PolyHaven + MegaNest + Weather internally.
    stage('Zakladni svet a graficke assety (Remaster + Poly Haven + MegaNest + Weather)',
          lambda: run_python_helper('InstallRemasterInUnreal.py'))
    stage('D5 navigace NPC (jen aktivni mapa!)',
          lambda: run_python_helper('SetupD5TownNavigationInUnreal.py'))
    stage('D7 postavy mestecek', lambda: run_python_helper('D7ImportRealCharactersInUnreal.py'))
    stage('D8 zombie', lambda: run_python_helper('D8ImportInUnreal.py'))
    stage('D6 blend-space pohyb obyvatel (pokud jsou vstupni soubory)',
          lambda: run_python_helper('D6InstallResidentLocomotionInUnreal.py'))
    stage('D13 hratelna carodejka', lambda: run_python_helper('D13ImportSabrinaInUnreal.py'))
    stage('D15 detailni licencovana carodejka', lambda: run_python_helper('D15ImportWitchInUnreal.py'))
    stage('D14 magicky kocour', lambda: run_python_helper('D14ImportFamiliarInUnreal.py'))
    for label, script in (
        ('Kontrola D7 lidi','D7CheckCharactersInUnreal.py'),
        ('Kontrola D8 zombie','D8CheckInUnreal.py'),
        ('Kontrola D13 Sabriny','D13CheckSabrinaInUnreal.py')):
        stage(label, lambda script=script: run_python_helper(script))
    data=save_report('unreal-import')
    if data['failed']:
        unreal.log_warning('[DZ ALL] Nektere volitelne kroky selhaly. Viz Saved/DEAD_ZONE_INSTALACE_VSE_LOG.txt a Output Log. FBX a starsi podoby postav zustavaji zachovane.')
    else:
        unreal.log('[DZ ALL] Vsechny spustene kroky prosly. Zastav a znovu spust Play a zkontroluj vizualni assety.')
    return not data['failed']

if __name__ in ('__main__','<run_path>','__dz_unified__'):
    LOGFILE.write_text('DEAD ZONE: ORIGIN - ONE CLICK INSTALLER\n',encoding='utf-8')
    if '--prepare' in sys.argv:
        sys.exit(prepare())
    elif '--check' in sys.argv:
        print('Project',PROJECT)
        print('Existing tool scripts:',len(list(TOOLS.glob('*.py'))))
    else:
        try:
            import unreal
        except ImportError:
            print('Tento rezim spoustej v Unreal Editoru. Ve Windows spust INSTALOVAT_VSE.bat.')
            sys.exit(1)
        in_unreal()
