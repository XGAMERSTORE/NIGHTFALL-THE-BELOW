"""Blender background converter: skinned GLB -> model FBX + single-clip FBXs.
Usage: blender --background --factory-startup --python D8BlenderZombieFBX.py -- source.glb outputdir Key
"""
import sys
from pathlib import Path
import bpy

args=sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else []
if len(args)!=3: raise RuntimeError('Expected source.glb output_dir Name')
source,outdir,key=Path(args[0]),Path(args[1]),args[2]
outdir.mkdir(parents=True,exist_ok=True)
bpy.ops.object.select_all(action='SELECT')
bpy.ops.object.delete(use_global=False)
bpy.ops.import_scene.gltf(filepath=str(source))
rigs=[o for o in bpy.context.scene.objects if o.type=='ARMATURE']
meshes=[o for o in bpy.context.scene.objects if o.type=='MESH']
if not rigs or not meshes: raise RuntimeError('Downloaded GLB has no rigged mesh')
rig=max(rigs,key=lambda r:len(r.data.bones))
linked=[]
for obj in meshes:
    if any(m.type=='ARMATURE' and m.object==rig for m in obj.modifiers):
        linked.append(obj)
if not linked: raise RuntimeError('Meshes not skinned to primary armature')
rig.animation_data_create()
actions=list(bpy.data.actions)
print('[D8] Imported clips:',[a.name for a in actions])

def selected(with_mesh):
    bpy.ops.object.select_all(action='DESELECT')
    rig.select_set(True)
    if with_mesh:
        for m in linked: m.select_set(True)
    bpy.context.view_layer.objects.active=rig

def save_fbx(filepath,with_mesh,animate):
    selected(with_mesh)
    bpy.ops.export_scene.fbx(filepath=str(filepath),use_selection=True,
        object_types={'ARMATURE','MESH'},apply_unit_scale=True,
        add_leaf_bones=False,bake_anim=animate,
        bake_anim_use_nla_strips=False,bake_anim_use_all_actions=False,
        bake_anim_simplify_factor=0.0,path_mode='COPY',embed_textures=with_mesh)

save_fbx(outdir/(key+'.fbx'),True,False)
for clip in ('Idle','Walk','Run','Attack','Hit','Death'):
    candidates=[a for a in actions if a.name.lower().split('|')[-1].split('.')[0]==clip.lower()]
    if not candidates:
        candidates=[a for a in actions if clip.lower() in a.name.lower()]
    if not candidates:
        if clip in ('Run','Hit'): continue
        raise RuntimeError(f'Missing required animation {clip}: {[a.name for a in actions]}')
    action=candidates[0]
    rig.animation_data.action=action
    for track in rig.animation_data.nla_tracks: track.mute=True
    bpy.context.scene.frame_start=int(action.frame_range[0])
    bpy.context.scene.frame_end=int(action.frame_range[1])
    save_fbx(outdir/(key+'_'+clip+'.fbx'),False,True)
print('[D8] Exported model and clips:',key)
