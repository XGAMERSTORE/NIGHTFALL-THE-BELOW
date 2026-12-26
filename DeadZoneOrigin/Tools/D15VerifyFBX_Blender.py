"""Reimport and check each D15 FBX in Blender; not an Unreal build test."""
import bpy, json, math
from pathlib import Path
from mathutils import Vector
p=Path(__file__).resolve().parents[1]/'SourceArt'/'D15Witch'
results={}
for file in ('Witch.fbx','Witch_Idle.fbx','Witch_Walk.fbx','Witch_Run.fbx','Witch_Cast.fbx'):
    bpy.ops.object.select_all(action='SELECT');bpy.ops.object.delete(use_global=False)
    for a in list(bpy.data.actions):bpy.data.actions.remove(a)
    bpy.ops.import_scene.fbx(filepath=str(p/file))
    rigs=[o for o in bpy.context.scene.objects if o.type=='ARMATURE']
    assert len(rigs)==1,file
    rig=rigs[0];names=sorted(b.name for b in rig.data.bones)
    if file=='Witch.fbx':
        reference=names
        mesh=[o for o in bpy.context.scene.objects if o.type=='MESH']
        assert len(mesh)==1
        verts=len(mesh[0].data.vertices);faces=len(mesh[0].data.polygons)
        assert faces==300000 and len(names)==24
        coords=[mesh[0].matrix_world@Vector(v) for v in mesh[0].bound_box]
        dims=[max(v[i] for v in coords)-min(v[i] for v in coords) for i in range(3)]
        assert 1.6<max(dims)<1.9
        results[file]={'vertices':verts,'triangles':faces,'bones':len(names),'bounds_m':dims}
    else:
        assert names==reference,(file,names,reference)
        actions=list(bpy.data.actions)
        assert actions and any(a.frame_range[1]>a.frame_range[0] for a in actions),file
        results[file]={'bones':len(names),'clips':[(a.name,list(a.frame_range)) for a in actions]}
print(json.dumps(results,indent=2)); (p/'D15_FBX_VERIFICATION.json').write_text(json.dumps(results,indent=2))
