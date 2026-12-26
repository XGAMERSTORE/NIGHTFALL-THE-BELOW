"""DEAD ZONE D7: downloads 4 verified CC0 human GLBs and converts to FBX.

Run in WINDOWS outside Unreal: py -3 Tools\\D7PrepareCC0Characters.py
Uses Blender if installed. Does not change your project assets automatically.
Only downloads explicitly pinned HTTPS URLs from tevy.dev, checks the site's
published SHA256/length metadata, and never executes downloaded content.
"""
from __future__ import annotations

import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import urllib.error
import urllib.request

PROJECT = Path(__file__).resolve().parent.parent
SRC = PROJECT / "SourceArt" / "D7Characters"
FBX = SRC / "FBX"
MODELS = {
    "CasualWalker": "casual-walker",
    "Hiker": "hiker",
    "DogWalker": "dog-walker",
    "RoadWorker": "road-worker",
}
CATALOG = "https://tevy.dev/models.json"
USER_AGENT = "DEAD-ZONE-ORIGIN-D7-CC0-Importer/1.0"


def get(url: str, dest: Path) -> None:
    request = urllib.request.Request(url, headers={"User-Agent": USER_AGENT})
    tmp = dest.with_suffix(dest.suffix + ".partial")
    try:
        with urllib.request.urlopen(request, timeout=50) as source, open(tmp, "wb") as target:
            while True:
                data = source.read(128 * 1024)
                if not data:
                    break
                target.write(data)
        tmp.replace(dest)
    finally:
        if tmp.exists():
            tmp.unlink()


def checksum(path: Path) -> str:
    h = hashlib.sha256()
    with open(path, "rb") as file:
        for chunk in iter(lambda: file.read(256 * 1024), b""):
            h.update(chunk)
    return h.hexdigest()


def find_blender() -> str | None:
    for possible in (os.environ.get("BLENDER_EXE", ""), shutil.which("blender") or ""):
        if possible and Path(possible).is_file():
            return possible
    for prefix in [Path(os.environ.get("ProgramFiles", "C:/Program Files")),
                   Path(os.environ.get("ProgramFiles(x86)", "C:/Program Files (x86)"))]:
        folder = prefix / "Blender Foundation"
        if folder.exists():
            for exe in sorted(folder.glob("Blender */blender.exe"), reverse=True):
                return str(exe)
    return None


def run() -> int:
    SRC.mkdir(parents=True, exist_ok=True)
    FBX.mkdir(parents=True, exist_ok=True)
    print("[D7] Licensed, skinned character model download: tevy.dev, CC0 1.0")
    try:
        request = urllib.request.Request(CATALOG, headers={"User-Agent": USER_AGENT})
        with urllib.request.urlopen(request, timeout=40) as response:
            catalog = json.load(response)
        published = {m["slug"]: m for m in catalog["models"]}
    except Exception as exc:
        print("[D7] Nelze overit katalog/licenci: ", exc)
        print("[D7] Skonceno bez stahovani kvuli bezpecnosti.")
        return 2

    blender = find_blender()
    if blender:
        print("[D7] Blender:", blender)
    else:
        print("[D7] Blender nebyl nalezen; ulozim pouze GLB, prevod FBX preskocim.")
    report = []
    failures = 0
    for key, slug in MODELS.items():
        meta = published.get(slug)
        if not meta or meta.get("license") != "CC0-1.0":
            print("[D7] Licence nevhodna nebo model v katalogu chybi:", slug)
            failures += 1
            continue
        lod0 = next((f for f in meta.get("files", []) if f.get("lod") == 0), None)
        if not lod0 or not str(lod0.get("path", "")).startswith("/models/"):
            print("[D7] Chybi oficialni LOD0 URL:", slug)
            failures += 1
            continue
        url = "https://tevy.dev" + lod0["path"]
        file = SRC / (key + ".glb")
        if file.exists() and checksum(file) != lod0.get("sha256", ""):
            print("[D7] Existujici GLB ma jiny kontrolni soucet, neprepisuji:", file)
            failures += 1
            continue
        if not file.exists():
            print("[D7] Stahuji:", url)
            try:
                get(url, file)
            except (OSError, urllib.error.URLError) as exc:
                print("[D7] DOWNLOAD FAILED:", exc)
                failures += 1
                continue
        with file.open("rb") as stream:
            signature = stream.read(4)
        if (signature != b"glTF" or file.stat().st_size != lod0["bytes"] or
                checksum(file) != lod0["sha256"]):
            print("[D7] CHYBA INTEGRITY:", file, "ocekavany sha256:", lod0["sha256"])
            failures += 1
            continue
        print("[D7] OK, CC0 + SHA256:", key)
        record = {"name": key, "slug": slug, "url": url, "license": "CC0-1.0",
                  "sha256": lod0["sha256"], "glb": file.name}
        if blender:
            converter = PROJECT / "Tools" / "D7BlenderGLBtoFBX.py"
            result = subprocess.run([blender, "--background", "--factory-startup",
                "--python", str(converter), "--", str(file), str(FBX), key],
                text=True, capture_output=True)
            model = FBX / f"{key}.fbx"
            idle = FBX / f"{key}_Idle.fbx"
            walk = FBX / f"{key}_Walk.fbx"
            if result.returncode != 0 or not all(p.is_file() and p.stat().st_size>2000
                                                   for p in (model,idle,walk)):
                print("[D7] Blender conversion FAILED for", key)
                print(result.stdout[-2200:])
                print(result.stderr[-2200:])
                failures += 1
                record["fbx_ready"] = False
            else:
                print("[D7] FBX OK:", key)
                record["fbx_ready"] = True
        else:
            record["fbx_ready"] = False
        report.append(record)

    (SRC / "D7_license_manifest.json").write_text(
        json.dumps(report, ensure_ascii=False, indent=2), encoding="utf-8")
    print("[D7] Hotovo: ", len(report), "GLB modelu, selhani:", failures)
    if blender and failures == 0:
        print("[D7] Ted spust Tools/D7ImportRealCharactersInUnreal.py v Unreal Editoru.")
    elif not blender:
        print("[D7] Pro automaticky prevod nainstaluj Blender nebo nastav BLENDER_EXE.")
    return 0 if failures == 0 and blender else 1


if __name__ == "__main__":
    sys.exit(run())
