"""Convert Grab3D CC0 witch GLB into separate UE mesh and animation FBXs."""
import bpy, math, json, hashlib
from pathlib import Path
from mathutils import Vector, Quaternion
P=Path(__file__).resolve().parents[1]/'SourceArt'/'D15Witch'
bpy.ops.object.select_all(action='SELECT');bpy.ops.object.delete(use_global=False)
bpy.ops.import_scene.gltf(filepath=str(P/'Witch.glb'))
rig=next(o for o in bpy.context.scene.objects if o.type=='ARMATURE')
mesh=next(o for o in bpy.context.scene.objects if o.type=='MESH' and any(m.type=='ARMATURE' for m in o.modifiers))
mesh.name='Witch_Body'
for obj in list(bpy.context.scene.objects):
    if obj not in (rig,mesh): bpy.data.objects.remove(obj,do_unlink=True)
actions={a.name.split('_')[0]:a for a in bpy.data.actions}
rig.animation_data_create()
for track in list(rig.animation_data.nla_tracks): rig.animation_data.nla_tracks.remove(track)
rig.animation_data.action=None
for bone in rig.pose.bones: bone.matrix_basis.identity()
bpy.context.view_layer.update()
# Export PBR channels as independent PNGs, not the combined glTF metallic/roughness texture.
import numpy as np
for name,out in [('rig_basecolor','T_Witch_BaseColor.png'),('rig_normal','T_Witch_Normal.png')]:
    img=bpy.data.images[name];img.filepath_raw=str(P/out);img.file_format='PNG';img.save()
img=bpy.data.images['rig_metallic-rig_roughness'];w,h=img.size
pixels=np.empty(w*h*4,dtype=np.float32);img.pixels.foreach_get(pixels);pixels=pixels.reshape(-1,4)
for channel,name in [(1,'Roughness'),(2,'Metallic')]:
    gray=np.ones_like(pixels);gray[:,:3]=pixels[:,channel:channel+1]
    result=bpy.data.images.new('Witch_'+name,width=w,height=h,alpha=False);result.colorspace_settings.name='Non-Color';result.pixels.foreach_set(gray.ravel());result.filepath_raw=str(P/('T_Witch_'+name+'.png'));result.file_format='PNG';result.save()
def export(name,withmesh,anim):
    bpy.ops.object.select_all(action='DESELECT');rig.select_set(True);mesh.select_set(withmesh);bpy.context.view_layer.objects.active=rig
    bpy.ops.export_scene.fbx(filepath=str(P/name),use_selection=True,object_types={'ARMATURE','MESH'} if withmesh else {'ARMATURE'},add_leaf_bones=False,axis_forward='-Y',axis_up='Z',apply_unit_scale=True,bake_anim=anim,bake_anim_use_all_actions=False,bake_anim_use_nla_strips=False,bake_anim_simplify_factor=0,embed_textures=False,path_mode='AUTO')
export('Witch.fbx',True,False)
scene=bpy.context.scene;scene.render.fps=24
def select_action(a):
    rig.animation_data.action=a
    scene.frame_start=int(a.frame_range[0]);scene.frame_end=int(a.frame_range[1]);scene.frame_set(scene.frame_start)
for key,name in [('walk','Walk'),('run','Run')]:
    a=actions[key];select_action(a);export('Witch_'+name+'.fbx',False,True)
def rotate_world(name,axis,angle):
    b=rig.pose.bones[name]
    # Convert desired rotation in armature space into the bone's local rest coordinates.
    q=b.bone.matrix_local.to_quaternion().inverted() @ Quaternion(Vector(axis),math.radians(angle)) @ b.bone.matrix_local.to_quaternion()
    b.rotation_mode='QUATERNION';b.rotation_quaternion=q
def make_action(name,frames):
    rig.animation_data.action=None
    a=bpy.data.actions.new(name);rig.animation_data.action=a
    for frame,breath,cast in frames:
        for b in rig.pose.bones:
            b.matrix_basis.identity();b.rotation_mode='QUATERNION'
        rotate_world('LeftArm',(0,1,0),24-15*cast)
        rotate_world('RightArm',(0,1,0),-24+62*cast)
        rotate_world('RightForeArm',(1,0,0),-28*cast)
        rotate_world('Spine',(1,0,0),breath)
        rotate_world('Head',(0,1,0),1.2*breath)
        for b in rig.pose.bones:
            b.keyframe_insert(data_path='rotation_quaternion',frame=frame,group=b.name)
            b.keyframe_insert(data_path='location',frame=frame,group=b.name)
            b.keyframe_insert(data_path='scale',frame=frame,group=b.name)
    select_action(a);return a
idle=make_action('Witch_Idle',[(0,0,0),(24,.7,0),(48,0,0)])
export('Witch_Idle.fbx',False,True)
cast=make_action('Witch_Cast',[(0,0,0),(7,-1,1),(15,-1,1),(24,0,0)])
export('Witch_Cast.fbx',False,True)
select_action(idle);scene.frame_set(0)
# Preview native textured model.
from mathutils import Vector
deps=bpy.context.evaluated_depsgraph_get();ev=mesh.evaluated_get(deps)
pts=[mesh.matrix_world@Vector(v) for v in ev.bound_box];lo=Vector([min(v[i] for v in pts) for i in range(3)]);hi=Vector([max(v[i] for v in pts) for i in range(3)])
print('D15 BOUNDS',lo,hi,'triangles',len(mesh.data.polygons),'bones',len(rig.data.bones))
center=(lo+hi)/2;h=hi.z-lo.z
bpy.ops.mesh.primitive_plane_add(size=h*100,location=(0,0,lo.z-.005))
plane=bpy.context.object;m=bpy.data.materials.new('Slate');m.diffuse_color=(.075,.085,.11,1);plane.data.materials.append(m)
def point(o,at):o.rotation_euler=(Vector(at)-o.location).to_track_quat('-Z','Y').to_euler()
bpy.ops.object.camera_add(location=center+Vector((.35,-3,.10))*h);cam=bpy.context.object;point(cam,center);cam.data.type='ORTHO';cam.data.ortho_scale=h*1.14;scene.camera=cam
for loc,energy,col,size in [((.65,-1,.8),120,(.96,.97,1),.85),((-.5,.65,.8),180,(.65,.78,1),.7),((-.9,-.35,.2),90,(1,.76,.53),.9)]:
    bpy.ops.object.light_add(type='AREA',location=center+Vector(loc)*h);l=bpy.context.object;l.data.energy=energy*h*h;l.data.color=col;l.data.size=size*h;point(l,center)
scene.world.color=(.12,.12,.12);scene.render.engine='CYCLES';scene.cycles.samples=32;scene.cycles.use_denoising=False
scene.render.resolution_x=850;scene.render.resolution_y=1100;scene.render.resolution_percentage=100
scene.render.filepath=str(P/'D15_WITCH_PREVIEW.png');bpy.ops.render.render(write_still=True)
print('D15 export complete')
