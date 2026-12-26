"""One-click Unreal Editor setup for DEAD ZONE: ORIGIN Remaster.
Use Tools > Execute Python Script and choose this file. Requires the UE5.8
project and its C++ module to be built before this script runs.
This checks actual Unreal assets, not only files that happen to be in SourceArt.
"""
import os
import json
import unreal

project = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())
script = os.path.join(project, 'Tools', 'ImportArtInUnreal.py')
if not os.path.isfile(script):
    raise RuntimeError('Missing Tools/ImportArtInUnreal.py in project!')

unreal.log('=== DEAD ZONE REMASTER: BEGIN ART INSTALL / REIMPORT ===')
with open(script, 'r', encoding='utf-8') as file:
    exec(compile(file.read(), script, 'exec'), {'__name__': '__dz_remaster_install__'})

# Second stage: actual CC0 production environment assets from Poly Haven.
# This is a live HTTPS operation, so offline runs keep the original fallback art.
real_installer = os.path.join(project, 'Tools', 'InstallRealisticWebAssetsInUnreal.py')
if os.path.isfile(real_installer):
    unreal.log('DEAD ZONE: starting Poly Haven production art import (internet required).')
    try:
        with open(real_installer, 'r', encoding='utf-8') as file:
            exec(compile(file.read(), real_installer, 'exec'), {'__name__': '__dz_prod_assets__'})
    except Exception as exc:
        unreal.log_error('Production art import failed: %s. See Output Log; fallback geometry stays.' % exc)

# Import locally included organic nest models and non-opaque membrane material.
mega_script=os.path.join(project,'Tools','InstallMegaNestArtInUnreal.py')
if os.path.isfile(mega_script):
    unreal.log('DEAD ZONE: creating giant nest membrane and organic geometry.')
    try:
        with open(mega_script,'r',encoding='utf-8') as file:
            exec(compile(file.read(),mega_script,'exec'),{'__name__':'__dz_mega_nest_install__'})
    except Exception as exc:
        unreal.log_error('MegaNest art install failed: '+str(exc))

# Build D2 animated foliage, wet surfaces, rain and translucent tornado mist.
weather_script=os.path.join(project,'Tools','InstallLivingWeatherShadersInUnreal.py')
if os.path.isfile(weather_script):
    unreal.log('DEAD ZONE D2: installing living-world weather shaders.')
    try:
        with open(weather_script,'r',encoding='utf-8') as file:
            exec(compile(file.read(),weather_script,'exec'),{'__name__':'__dz_weather_shaders__'})
    except Exception as exc:
        unreal.log_error('D2 weather shader install failed: %s' % exc)

manifest_path = os.path.join(project, 'SourceArt', 'CharacterModels', 'character_manifest.json')
with open(manifest_path, encoding='utf-8') as file:
    manifest = json.load(file)['parts']
missing = []
for item in manifest:
    name = 'SM_%s_%s' % (item['character'], item['part'])
    path = '/Game/Characters/%s/%s' % (item['character'], name)
    if not isinstance(unreal.EditorAssetLibrary.load_asset(path), unreal.StaticMesh):
        missing.append(path)
for path in ('/Game/Generated/Materials/M_Tint',
             '/Game/Characters/Materials/M_Survivor_RemasterPBR',
             '/Game/Characters/Materials/M_Infected_RemasterPBR'):
    if not unreal.EditorAssetLibrary.load_asset(path):
        missing.append(path)
if missing:
    message = ('Unreal failed to import %d required meshes/materials. Check Output Log.\n' % len(missing)) + '\n'.join(missing[:30])
    unreal.log_error(message)
    raise RuntimeError(message)
unreal.log('DEAD ZONE REMASTER READY: %d installed character parts; press Play, then V for camera.' % len(manifest))
