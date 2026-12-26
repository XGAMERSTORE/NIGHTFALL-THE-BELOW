"""Runs inside Blender 4.x; 3 FBX files per CC0 humanoid.

A skeletal mesh and two skeleton-matching animation FBXs are generated.
Materials are packed into FBX where the exporter supports embedding them.
"""
import sys
from pathlib import Path
import bpy


def main():
    argv = sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else []
    if len(argv) != 3:
        raise ValueError('Expected: source.glb output_dir Name')
    source, output, name = Path(argv[0]), Path(argv[1]), argv[2]
    output.mkdir(parents=True, exist_ok=True)
    bpy.ops.object.select_all(action='SELECT')
    bpy.ops.object.delete(use_global=False)
    bpy.ops.import_scene.gltf(filepath=str(source))
    rigs = [o for o in bpy.context.scene.objects if o.type == 'ARMATURE']
    meshes = [o for o in bpy.context.scene.objects if o.type == 'MESH']
    if not rigs or not meshes:
        raise ValueError('GLB has no skinned humanoid rig: ' + str(source))
    rig = max(rigs, key=lambda x: len(x.data.bones))
    actions = list(bpy.data.actions)
    print('[D7 Blender] Actions:', [a.name for a in actions])
    def select_for_export(with_mesh: bool):
        bpy.ops.object.select_all(action='DESELECT')
        rig.select_set(True)
        if with_mesh:
            for m in meshes:
                m.select_set(True)
        bpy.context.view_layer.objects.active = rig
    def export(filename, with_mesh, with_animation):
        select_for_export(with_mesh)
        bpy.ops.export_scene.fbx(
            filepath=str(filename), use_selection=True, object_types={'ARMATURE','MESH'},
            apply_unit_scale=True, add_leaf_bones=False, use_mesh_modifiers=True,
            path_mode='COPY', embed_textures=True, bake_anim=with_animation,
            bake_anim_use_nla_strips=False, bake_anim_use_all_actions=False,
            bake_anim_simplify_factor=0.0)
    export(output / (name + '.fbx'), True, False)
    for keyword in ('Idle', 'Walk'):
        chosen = next((a for a in actions if a.name.lower().split('|')[-1].split('.')[0] == keyword.lower()), None)
        if not chosen:
            chosen = next((a for a in actions if keyword.lower() in a.name.lower()), None)
        if chosen is None:
            raise ValueError('GLB animation not found: ' + keyword + ' in ' + str([a.name for a in actions]))
        rig.animation_data_create()
        rig.animation_data.action = chosen
        for track in rig.animation_data.nla_tracks:
            track.mute = True
        bpy.context.scene.frame_start = int(chosen.frame_range[0])
        bpy.context.scene.frame_end = int(chosen.frame_range[1])
        export(output / (name + '_' + keyword + '.fbx'), False, True)
    print('[D7 Blender] Export complete:', name)


if __name__ == '__main__':
    main()
