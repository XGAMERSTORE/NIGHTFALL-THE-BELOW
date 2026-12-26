"""Dead Zone — official Poly Haven CC0 asset download helper.

Used by InstallRealisticWebAssetsInUnreal.py on the PLAYER'S Windows PC.
Never downloads anything when imported; call fetch_all(). Python 3 standard library.
Asset metadata is queried live so URL paths do not need to be guessed.
Poly Haven API: https://polyhaven.com/our-api (CC0 assets, credit for API use).
"""
import hashlib
import json
import os
import pathlib
import shutil
import urllib.parse
import urllib.request

API = 'https://api.polyhaven.com/files/'
USER_AGENT = 'DeadZoneOrigin-UE58-AssetInstaller/1.0 (PolyHaven CC0 integration)'
ALLOWED_HOSTS = {'api.polyhaven.com', 'dl.polyhaven.org', 'cdn.polyhaven.com'}

# Verified Poly Haven asset page slugs, 22 Nov 2026.
TEXTURE_SOURCES = {
    'Ground': 'leafy_grass',
    'Rock': 'rock_ground_02',
    'Road': 'asphalt_02',
    'Concrete': 'cracked_concrete_wall',
    'CoastalSand': 'coast_sand_rocks_02',
    'Soil': 'sparse_grass',
}
MODEL_SOURCES = {
    'SM_IslandTree01': 'island_tree_01',
    'SM_RockMossSet01': 'rock_moss_set_01',
    'SM_CoveredCar': 'covered_car',
    'SM_Barrel01': 'Barrel_01',
    'SM_DeadTrunk02': 'dead_tree_trunk_02',
}


def _safe_url(url):
    parts = urllib.parse.urlsplit(url)
    if parts.scheme != 'https' or parts.hostname not in ALLOWED_HOSTS or parts.username or parts.password:
        raise ValueError('Unexpected download URL: ' + str(url)[:180])
    return url


def _request_bytes(url, max_bytes=20 * 1024 * 1024):
    req = urllib.request.Request(_safe_url(url), headers={'User-Agent': USER_AGENT})
    with urllib.request.urlopen(req, timeout=50) as response:
        declared = response.headers.get('Content-Length')
        if declared and int(declared) > max_bytes:
            raise ValueError('File too big: %s bytes' % declared)
        chunks, total = [], 0
        while True:
            chunk = response.read(512 * 1024)
            if not chunk:
                break
            total += len(chunk)
            if total > max_bytes:
                raise ValueError('File exceeds %d bytes' % max_bytes)
            chunks.append(chunk)
        return b''.join(chunks)


def _json(url):
    return json.loads(_request_bytes(url, 15 * 1024 * 1024).decode('utf-8'))


def _variant(data, candidates, resolution='1k', extensions=('jpg','png','fbx','gltf')):
    """Pick a Poly Haven API map or model file, case-insensitively."""
    if not isinstance(data, dict):
        return None
    for cand in candidates:
        matching = next((val for key,val in data.items() if key.casefold() == cand.casefold()), None)
        if matching is None:
            continue
        if isinstance(matching, dict) and matching.get('url'):
            return matching
        if not isinstance(matching, dict):
            continue
        version = matching.get(resolution)
        if version is None:
            for res in ('1k','2k','4k'):
                if res in matching:
                    version = matching[res]
                    break
        if isinstance(version, dict) and version.get('url'):
            return version
        if isinstance(version, dict):
            for ext in extensions:
                rec = next((v for k,v in version.items() if k.casefold() == ext.casefold()), None)
                if isinstance(rec, dict) and rec.get('url'):
                    return rec
    return None


def _file_from_record(record, dest):
    url = _safe_url(record['url'])
    dest = pathlib.Path(dest)
    dest.parent.mkdir(parents=True, exist_ok=True)
    desired_md5 = str(record.get('md5') or '').lower()
    if dest.exists() and dest.stat().st_size > 0:
        if not desired_md5 or hashlib.md5(dest.read_bytes()).hexdigest() == desired_md5:
            return str(dest)
    data = _request_bytes(url, 128 * 1024 * 1024)
    if desired_md5 and hashlib.md5(data).hexdigest() != desired_md5:
        raise ValueError('MD5 mismatch for ' + str(dest))
    tmp = dest.with_suffix(dest.suffix + '.part')
    tmp.write_bytes(data)
    os.replace(str(tmp), str(dest))
    return str(dest)


def _safe_basename(value):
    raw = urllib.parse.unquote(urllib.parse.urlsplit(value).path)
    name = os.path.basename(raw.replace('\\', '/'))
    if not name or name in ('.','..'):
        raise ValueError('Unsafe asset filename')
    return name


def _includes(obj, prefix=''):
    """Handles both flattened include maps and nested dependency maps."""
    if not isinstance(obj, dict):
        return
    for name, val in obj.items():
        if isinstance(val, dict) and 'url' in val:
            yield name, val
        elif isinstance(val, dict):
            for inner_name, inner in _includes(val, prefix + name + '/'):
                yield inner_name, inner


def fetch_all(project_root, logger=print):
    root = pathlib.Path(project_root) / 'SourceArt' / 'PolyHavenDownloads'
    root.mkdir(parents=True, exist_ok=True)
    results = {'textures': {}, 'models': {}, 'failed': {}, 'source': 'Poly Haven CC0 / api.polyhaven.com'}
    for name, slug in TEXTURE_SOURCES.items():
        logger('DEAD ZONE | PBR texture: %s (%s)' % (name, slug))
        try:
            file_desc = _json(API + urllib.parse.quote(slug))
            bundle={}
            for label, keys, exts in (
                ('A', ('Diffuse', 'diff', 'base_color', 'albedo'), ('jpg', 'png')),
                ('N', ('nor_dx', 'normal_dx', 'nor_gl', 'normal_gl'), ('jpg','png')),
                ('R', ('Rough', 'rough', 'roughness'), ('jpg','png')),
            ):
                record = _variant(file_desc, keys, extensions=exts)
                if record:
                    bundle[label] = _file_from_record(record,root / 'Textures' / slug / ('T_%s_%s.%s' % (name,label,_safe_basename(record['url']).split('.')[-1])))
                    if label=='N': bundle['_normal_is_gl']='nor_gl' in record['url'].lower()
            if 'A' not in bundle:
                raise ValueError('No diffuse texture found in Poly Haven API')
            results['textures'][name]=bundle
        except Exception as exc:
            results['failed'][name]='%s: %s' % (type(exc).__name__,exc)
            logger('WARNING ' + results['failed'][name])
    for name,slug in MODEL_SOURCES.items():
        logger('DEAD ZONE | 3D model: %s (%s)' % (name, slug))
        try:
            file_desc = _json(API + urllib.parse.quote(slug))
            record=_variant(file_desc, ('fbx','FBX'), extensions=('fbx',))
            if not record:
                raise ValueError('No FBX available for model')
            folder=root / 'Models' / slug
            path=_file_from_record(record,folder / _safe_basename(record['url']))
            dependencies=[]
            for _, dep in _includes(record.get('include',{})):
                filename=_safe_basename(dep['url'])
                dependencies.append(_file_from_record(dep, folder / filename))
            results['models'][name]={'path':path,'dependencies':dependencies}
        except Exception as exc:
            results['failed'][name]='%s: %s' % (type(exc).__name__,exc)
            logger('WARNING ' + results['failed'][name])
    report=root / 'DOWNLOAD_REPORT.json'
    report.write_text(json.dumps(results,ensure_ascii=False,indent=2),encoding='utf-8')
    return results


if __name__ == '__main__':
    # Can run outside UE if Python is on PATH: python Tools/DownloadPolyHavenAssets.py PROJECT_DIR
    import sys
    if len(sys.argv)!=2:
        raise SystemExit('Usage: python DownloadPolyHavenAssets.py C:/UnrealProjects/HorrorGame')
    fetch_all(sys.argv[1])
