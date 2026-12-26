"""UE editor: install validated D12 rig, idle/walk and optional cast clip.
Run D12 Blender export first. Will not overwrite existing assets.
"""
from pathlib import Path
import runpy
import unreal
base=Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))
module=runpy.run_path(str(base/'Tools/D10ImportSabrinaInUnreal.py'))
if not module['run']():
    unreal.log_error('[D12 SABRINA] Base rig incomplete; D12 cast import canceled.')
else:
    rig=module['load']('SK_Sabrina')
    skeleton=rig.get_editor_property('skeleton')
    clip=module['import_one']('A_SabrinaCast',base/'SourceArt/D10Sabrina/Sabrina_Cast.fbx',skeleton)
    if not isinstance(clip,unreal.AnimSequence):
        unreal.log_warning('[D12 SABRINA] Cast clip not ready. Idle/walk still work.')
    elif clip.get_editor_property('skeleton') != skeleton:
        unreal.log_error('[D12 SABRINA] Cast skeleton does not match; the game will ignore it.')
    else:
        unreal.log('[D12 SABRINA] READY: textured mesh, idle, walk and optional cast clip.')
