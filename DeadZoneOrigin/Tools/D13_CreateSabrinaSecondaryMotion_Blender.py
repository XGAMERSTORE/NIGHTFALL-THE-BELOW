"""D13: Rig and animate Sabrina with independent coat tails, hair and blink bones.
Run in Blender 4.x: blender --background --python Tools/D13_CreateSabrinaSecondaryMotion_Blender.py
Requires the bundled D11 GLB and D12 PBR textures.
"""
import bpy
from math import radians, sin, pi
from pathlib import Path
project=Path(__file__).resolve().parents[1]
source=project/'SourceArt/D11Sabrina/D11_Sabrina_Original.glb'
out=project/'SourceArt/D10Sabrina'
texture_dir=project/'SourceArt/D12Sabrina'
out.mkdir(parents=True,exist_ok=True)
if not source.is_file():raise RuntimeError('Missing source GLB: '+str(source))
bpy.ops.object.select_all(action='SELECT');bpy.ops.object.delete(use_global=False)
bpy.ops.import_scene.gltf(filepath=str(source))
meshes=[o for o in bpy.context.scene.objects if o.type=='MESH']
if len(meshes)<20:raise RuntimeError('Sabrina GLB geometry missing')

# D12: original physically-based material set. Includes actual PNG maps,
# not just material names, for later export and import into Unreal.
def material_kind(label):
    if label.startswith('Head_Hair') or label.startswith('Head_Brow'): return 'Hair'
    if label.startswith('Head_Eye'): return 'Eyes'
    if label.startswith('Head_') or label.startswith('Hand_'): return 'Skin'
    if 'Gold' in label or 'Buckle' in label or 'Necklace' in label or 'Metal' in label or 'Sigil' in label: return 'Brass'
    if 'Coat' in label or 'Lapel' in label: return 'Velvet'
    if 'Boot' in label or 'Belt' in label or 'Sole' in label or 'Book_Cover' in label: return 'Leather'
    if 'Book_' in label: return 'Paper'
    return 'Cotton'

pbr_materials={}
for kind in ('Velvet','Skin','Leather','Hair','Brass','Paper','Cotton','Eyes'):
    mat=bpy.data.materials.new('D12_'+kind)
    mat.use_nodes=True
    nodes=mat.node_tree.nodes
    bsdf=nodes.get('Principled BSDF')
    bsdf.inputs['Metallic'].default_value=1.0 if kind=='Brass' else 0.0
    bsdf.inputs['Roughness'].default_value={'Velvet':.78,'Skin':.46,'Leather':.56,'Hair':.39,'Brass':.25,'Paper':.84,'Cotton':.86,'Eyes':.32}[kind]
    if kind=='Velvet' and 'Sheen Weight' in bsdf.inputs:
        bsdf.inputs['Sheen Weight'].default_value=.38
    for channel,suffix,inp in [('Color','BaseColor','Base Color'),('Rough','Roughness','Roughness')]:
        file=texture_dir/('T_'+kind+'_'+suffix+'.png')
        if not file.is_file():raise RuntimeError('Missing D12 texture: '+str(file))
        tex=nodes.new('ShaderNodeTexImage');tex.image=bpy.data.images.load(str(file),check_existing=True)
        tex.image.pack()
        if channel=='Rough':tex.image.colorspace_settings.name='Non-Color'
        mat.node_tree.links.new(tex.outputs['Color'],bsdf.inputs[inp])
    pbr_materials[kind]=mat

for obj in meshes:
    kind=material_kind(obj.name)
    obj.data.materials.clear()
    obj.data.materials.append(pbr_materials[kind])
    # Tri-planar face projection to tiled UVs on previously untextured GLB.
    layer=obj.data.uv_layers.active or obj.data.uv_layers.new(name='D12_UV')
    for poly in obj.data.polygons:
        n=poly.normal
        axis=max(range(3),key=lambda j:abs(n[j]))
        for li in poly.loop_indices:
            v=obj.data.vertices[obj.data.loops[li].vertex_index].co
            uv=(v.y,v.z) if axis==0 else ((v.x,v.z) if axis==1 else (v.x,v.y))
            layer.data[li].uv=(uv[0]*2.1,uv[1]*2.1)

for m in meshes:
    bpy.ops.object.select_all(action='DESELECT');m.select_set(True);bpy.context.view_layer.objects.active=m
    bpy.ops.object.transform_apply(location=False,rotation=True,scale=True)
bpy.ops.object.armature_add(enter_editmode=True,location=(0,0,0))
rig=bpy.context.object;rig.name='Sabrina_Armature';rig.data.name='Sabrina_Skeleton'
rig.data.edit_bones.remove(rig.data.edit_bones[0])
poses=[('root',(0,0,.06),(0,0,.25),None),('pelvis',(0,0,.82),(0,0,1.02),'root'),('spine',(0,0,1.04),(0,0,1.33),'pelvis'),('neck',(0,0,1.35),(0,0,1.47),'spine'),('head',(0,0,1.49),(0,0,1.7),'neck'),('upperarm_L',(-.25,0,1.34),(-.35,0,1.10),'spine'),('forearm_L',(-.35,0,1.10),(-.37,-.10,.88),'upperarm_L'),('hand_L',(-.37,-.10,.88),(-.37,-.10,.78),'forearm_L'),('upperarm_R',(.25,0,1.34),(.35,0,1.10),'spine'),('forearm_R',(.35,0,1.10),(.37,-.10,.88),'upperarm_R'),('hand_R',(.37,-.10,.88),(.37,-.10,.78),'forearm_R'),('thigh_L',(-.13,0,.81),(-.13,0,.52),'pelvis'),('shin_L',(-.13,0,.52),(-.13,0,.14),'thigh_L'),('foot_L',(-.13,0,.14),(-.13,-.13,.08),'shin_L'),('thigh_R',(.13,0,.81),(.13,0,.52),'pelvis'),('shin_R',(.13,0,.52),(.13,0,.14),'thigh_R'),('foot_R',(.13,0,.14),(.13,-.13,.08),'shin_R')]
for name,head,tail,parent in poses:
    bone=rig.data.edit_bones.new(name);bone.head=head;bone.tail=tail
    if parent:bone.parent=rig.data.edit_bones[parent]
# D13 bones: physical animation proxies; NOT Unreal Chaos cloth simulation.
for bone_name,parent,head,tail in [
    ('hairBob_L','head',(-.13,0,1.54),(-.13,-.08,1.35)),
    ('hairBob_R','head',(.13,0,1.54),(.13,-.08,1.35)),
    ('coatTail_L','pelvis',(-.17,0,.88),(-.21,0,.37)),
    ('coatTail_R','pelvis',(.17,0,.88),(.21,0,.37)),
    ('blink_L','head',(-.054,-.155,1.57),(-.054,-.155,1.66)),
    ('blink_R','head',(.054,-.155,1.57),(.054,-.155,1.66)),
]:
    extra=rig.data.edit_bones.new(bone_name)
    extra.head=head; extra.tail=tail; extra.parent=rig.data.edit_bones[parent]
bpy.ops.object.mode_set(mode='OBJECT')
def mapped(name):
    if name.startswith('Head_'):return 'head'
    if name.startswith('Torso_'):return 'spine'
    if name.startswith('Arm_L_'):return 'upperarm_L'
    if name.startswith('Arm_R_'):return 'upperarm_R'
    if name.startswith('Hand_L') or name.startswith('Book_'):return 'hand_L'
    if name.startswith('Hand_R'):return 'hand_R'
    if name.startswith('Leg_'):
        side='L' if name.startswith('Leg_L') else 'R'
        part='foot' if ('BootToe' in name or 'Sole' in name) else ('shin' if 'Shin' in name or 'Boot' in name else 'thigh')
        return part+'_'+side
    return 'spine'
for m in meshes:
    # Assign each independent piece to the appropriate parent/secondary bone.
    # This avoids the D12 one-bone rigid coat and hair when Sabrina walks/casts.
    name=m.name
    key=mapped(name)
    if name.startswith('Head_Hair_Bob_L') or name.startswith('Head_HairStrand_L'):
        key='hairBob_L'
    elif name.startswith('Head_Hair_Bob_R') or name.startswith('Head_HairStrand_R'):
        key='hairBob_R'
    elif name.startswith('Torso_Coat_Hem_-1'):
        key='coatTail_L'
    elif name.startswith('Torso_Coat_Hem_1'):
        key='coatTail_R'
    elif name.startswith(('Head_Eyewhite_L','Head_Iris_L')):
        key='blink_L'
    elif name.startswith(('Head_Eyewhite_R','Head_Iris_R')):
        key='blink_R'
    vg=m.vertex_groups.new(name=key)
    vg.add(list(range(len(m.data.vertices))),1.0,'REPLACE')
    m.parent=rig
    md=m.modifiers.new('Skin','ARMATURE');md.object=rig
# Join subparts while keeping their material slots and vertex groups.
bpy.ops.object.select_all(action='DESELECT')
for m in meshes:m.select_set(True)
bpy.context.view_layer.objects.active=meshes[0]
bpy.ops.object.join();body=bpy.context.view_layer.objects.active;body.name='Sabrina_Body'
body.parent=rig
rig.animation_data_create()
bpy.context.scene.render.fps=30

def export(name, mesh, animated):
    bpy.ops.object.select_all(action='DESELECT');rig.select_set(True)
    if mesh:body.select_set(True)
    bpy.context.view_layer.objects.active=rig
    bpy.ops.export_scene.fbx(filepath=str(out/name),use_selection=True,object_types={'ARMATURE','MESH'} if mesh else {'ARMATURE'},add_leaf_bones=False,axis_forward='-Y',axis_up='Z',apply_unit_scale=True,bake_anim=animated,bake_anim_use_all_actions=False,bake_anim_use_nla_strips=False,bake_anim_simplify_factor=0,embed_textures=mesh,path_mode='COPY')

def pose(frame,angles):
    for p in rig.pose.bones:
        p.rotation_mode='XYZ';p.rotation_euler=tuple(radians(v) for v in angles.get(p.name,(0,0,0)))
        p.keyframe_insert(data_path='rotation_euler',frame=frame,group=p.name)

rig.animation_data.action=None
export('Sabrina.fbx',True,False)

def extras(frame, sway, coat, blink=1.0):
    # Side hair follows head motion with a small delay; coat hems swing from pelvis.
    angles={
        'hairBob_L':(2.4*sway,0,4.3*sway),
        'hairBob_R':(-2.4*sway,0,-4.3*sway),
        'coatTail_L':(11.0*coat,0,2.6*sway),
        'coatTail_R':(-9.0*coat,0,-2.6*sway),
    }
    for name,degrees in angles.items():
        bone=rig.pose.bones[name]
        bone.rotation_mode='XYZ'
        bone.rotation_euler=tuple(radians(v) for v in degrees)
        bone.keyframe_insert(data_path='rotation_euler',frame=frame,group=name)
    # The eye materials are separate submeshes, so eyelid bone deformation
    # can temporarily compress the eyeball shape (a stylized blink, not a face rig).
    for name in ('blink_L','blink_R'):
        bone=rig.pose.bones[name]
        bone.scale=(1.0,blink,1.0)
        bone.keyframe_insert(data_path='scale',frame=frame,group=name)

idle=bpy.data.actions.new('Sabrina_Idle');rig.animation_data.action=idle
for frame in (1,8,9,10,16,24,30):
    breathe=1 if frame==16 else 0
    pose(frame,{'spine':(breathe*.9,0,0),'upperarm_R':(breathe*1.6,0,0),'head':(0,breathe*.6,0)})
    # Short two-frame blink at frames 9–10.
    extras(frame,sin(frame*2*pi/30)*.4,0.13*sin(frame*2*pi/30),.12 if frame in (9,10) else 1.0)
bpy.context.scene.frame_start=1;bpy.context.scene.frame_end=30
export('Sabrina_Idle.fbx',False,True)
walk=bpy.data.actions.new('Sabrina_Walk');rig.animation_data.action=walk
for frame in (1,7,13,19,25,31):
    phase=(frame-1)*2*pi/30;stride=23*sin(phase);swing=16*sin(phase)
    pose(frame,{'thigh_L':(stride,0,0),'thigh_R':(-stride,0,0),'shin_L':(max(0,-stride)*.5,0,0),'shin_R':(max(0,stride)*.5,0,0),'upperarm_L':(-swing,0,0),'upperarm_R':(swing,0,0),'spine':(1.7*sin(2*phase),0,1.5*sin(phase))})
    extras(frame,sin(phase-.5),sin(phase-1.1),1.0)
bpy.context.scene.frame_start=1;bpy.context.scene.frame_end=31
export('Sabrina_Walk.fbx',False,True)
cast=bpy.data.actions.new('Sabrina_Cast');rig.animation_data.action=cast
for frame in (1,9,17,25,34):
    # Raise right arm to cast and slightly lean toward the target.
    weight={1:0,9:.5,17:1,25:.9,34:0}[frame]
    pose(frame,{
        'spine':(-9*weight,0,4*weight),
        'upperarm_R':(-65*weight,0,14*weight),
        'forearm_R':(-28*weight,0,-12*weight),
        'hand_R':(-12*weight,0,0),
        'upperarm_L':(-18*weight,0,-5*weight),
        'head':(2*weight,0,6*weight)})
    extras(frame,weight*.45,-weight*.6,1.0)
bpy.context.scene.frame_start=1;bpy.context.scene.frame_end=34
export('Sabrina_Cast.fbx',False,True)
for name in ('Sabrina.fbx','Sabrina_Idle.fbx','Sabrina_Walk.fbx','Sabrina_Cast.fbx'):
    p=out/name
    if not p.exists() or p.stat().st_size<1000:raise RuntimeError('FBX export failed: '+str(p))
    print('[D13 SABRINA] Created',p,p.stat().st_size)
