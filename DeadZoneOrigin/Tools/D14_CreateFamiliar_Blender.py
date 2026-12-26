"""Generate original dark-furred quadruped familiar and matching FBX clips.
Run: blender --background --factory-startup --python Tools/D14_CreateFamiliar_Blender.py
No external models, likenesses or textures are downloaded.
"""
import bpy
import math
from mathutils import Vector
from pathlib import Path
out=Path(__file__).resolve().parents[1]/'SourceArt'/'D14Familiar'
out.mkdir(parents=True,exist_ok=True)
bpy.ops.object.select_all(action='SELECT');bpy.ops.object.delete(use_global=False)
def mat(name,color,rough):
    m=bpy.data.materials.new(name);m.diffuse_color=(*color,1);m.use_nodes=True
    p=m.node_tree.nodes.get('Principled BSDF');p.inputs['Base Color'].default_value=(*color,1);p.inputs['Roughness'].default_value=rough
    return m
fur=mat('Obsidian_Fur',(.006,.008,.012),.82)
eyes=mat('Amber_Iris',(.68,.35,.035),.25)
pupil=mat('Black_Pupil',(.006,.007,.009),.31)
nose=mat('Nose',(.046,.025,.031),.5)
inner=mat('Inner_Ear',(.10,.055,.064),.78)
fur_objects=[]; accents=[]
def ell(name,loc,scale,material=fur,rot=(0,0,0),group=None):
    bpy.ops.mesh.primitive_uv_sphere_add(segments=32,ring_count=20,location=loc)
    ob=bpy.context.object;ob.name=name;ob.scale=scale;ob.rotation_euler=rot;ob.data.materials.append(material)
    bpy.ops.object.transform_apply(location=False,rotation=True,scale=True)
    for p in ob.data.polygons:p.use_smooth=True
    if group:accents.append((ob,group))
    else:fur_objects.append(ob)
    return ob
def limb(name,a,b,width):
    a=Vector(a);b=Vector(b);d=b-a
    return ell(name,(a+b)*.5,(width,width,d.length*.64),rot=d.to_track_quat('Z','Y').to_euler())
# Anatomical silhouette: muscular shoulders, torso, hips, cheeks, muzzle.
ell('Torso',(0,.015,.25),(.098,.245,.108))
ell('Shoulders',(0,-.17,.25),(.105,.134,.126))
ell('Haunches',(0,.20,.24),(.104,.133,.125))
ell('Neck',(0,-.235,.30),(.086,.105,.115))
ell('Skull',(0,-.31,.355),(.085,.096,.088))
for side in [-1,1]:
    ell('Cheek',(side*.055,-.36,.325),(.047,.054,.047))
    ell('Muzzle',(side*.027,-.405,.322),(.031,.039,.028))
ell('Chin',(0,-.385,.295),(.055,.055,.03))
ell('Nose',(0,-.448,.335),(.020,.012,.014),nose,group='head')
bones=[('root',(0,0,0),(0,0,.12),None),('spine',(0,.19,.25),(0,-.17,.25),'root'),('neck',(0,-.17,.25),(0,-.29,.34),'spine'),('head',(0,-.29,.34),(0,-.42,.34),'neck')]
for side,label in [(-1,'L'),(1,'R')]:
    x=side*.073
    for kind,hip,knee,ankle in [('front',(x,-.17,.27),(x,-.16,.135),(x,-.205,.045)),('hind',(x,.18,.27),(x,.075,.135),(x,.19,.045))]:
        a=kind+'_'+label+'_upper';b=kind+'_'+label+'_lower'
        limb(a,hip,knee,.049 if kind=='hind' else .037)
        limb(b,knee,ankle,.029)
        ell(kind+'Paw'+label,(x,ankle[1]-.017,.035),(.030,.042,.024))
        bones.extend([(a,hip,knee,'spine'),(b,knee,ankle,a)])
    # pointed ears, with original inner ear geometry
    bpy.ops.mesh.primitive_cone_add(vertices=32,radius1=.044,radius2=.003,depth=.107,location=(side*.066,-.298,.435))
    ob=bpy.context.object;ob.rotation_euler[1]=side*.18;ob.scale=(1,.76,1);ob.data.materials.append(fur)
    bpy.ops.object.transform_apply(location=False,rotation=True,scale=True);fur_objects.append(ob)
    ell('InnerEar'+label,(side*.066,-.332,.435),(.027,.008,.040),inner,group='head')
    ell('Iris'+label,(side*.055,-.386,.368),(.021,.012,.017),eyes,rot=(0,0,side*.35),group='head')
    ell('Pupil'+label,(side*.056,-.396,.368),(.004,.004,.014),pupil,group='head')
tail=[(0,.27,.25),(0,.39,.29),(0,.49,.39),(0,.54,.49),(0,.52,.56)]
for i in range(len(tail)-1):
    n='tail'+str(i)
    bones.append((n,tail[i],tail[i+1],'spine' if i==0 else 'tail'+str(i-1)))
# Continuous tapered curved tail; avoid the segmented sausage silhouette.
curve=bpy.data.curves.new('TailCurve','CURVE');curve.dimensions='3D';curve.resolution_u=16
curve.bevel_depth=.035;curve.bevel_resolution=6;curve.use_fill_caps=True
spline=curve.splines.new('BEZIER');spline.bezier_points.add(len(tail)-1)
for i,(point,co) in enumerate(zip(spline.bezier_points,tail)):
    point.co=co;point.handle_left_type='AUTO';point.handle_right_type='AUTO';point.radius=1.0-i*.13
ob=bpy.data.objects.new('ContinuousTail',curve);bpy.context.collection.objects.link(ob)
ob.data.materials.append(fur)
bpy.ops.object.select_all(action='DESELECT');ob.select_set(True);bpy.context.view_layer.objects.active=ob
bpy.ops.object.convert(target='MESH');fur_objects.append(bpy.context.object)
# Merge fur into a continuous smooth skin rather than leaving disconnected spheres.
bpy.ops.object.select_all(action='DESELECT')
for ob in fur_objects:ob.select_set(True)
bpy.context.view_layer.objects.active=fur_objects[0];bpy.ops.object.join()
body=bpy.context.object;body.name='Familiar_Black_Coat'
rem=body.modifiers.new('ContinuousSkin','REMESH');rem.mode='VOXEL';rem.voxel_size=.005
bpy.ops.object.modifier_apply(modifier=rem.name)
sm=body.modifiers.new('SkinSmooth','SMOOTH');sm.factor=.65;sm.iterations=4;bpy.ops.object.modifier_apply(modifier=sm.name)
for poly in body.data.polygons:poly.use_smooth=True
# Create armature and continuous distance-based skin weights.
bpy.ops.object.armature_add(enter_editmode=True,location=(0,0,0))
rig=bpy.context.object;rig.name='Familiar_Armature';rig.data.name='Familiar_Skeleton'
rig.data.edit_bones.remove(rig.data.edit_bones[0])
for name,a,b,parent in bones:
    bone=rig.data.edit_bones.new(name);bone.head=a;bone.tail=b
    if parent:bone.parent=rig.data.edit_bones[parent]
bpy.ops.object.mode_set(mode='OBJECT')
def dseg(p,a,b):
    a=Vector(a);v=Vector(b)-a
    t=max(0,min(1,(p-a).dot(v)/v.length_squared))
    return (p-a-v*t).length
groups={name:body.vertex_groups.new(name=name) for name,*_ in bones if name!='root'}
for v in body.data.vertices:
    p=body.matrix_world@v.co
    candidates=[]
    for name,a,b,_ in bones:
        if name=='root':continue
        if p.z>.23 and ('front_' in name or 'hind_' in name): penalty=.045
        else:penalty=0
        if p.y<-.25 and name.startswith('tail'):continue
        candidates.append((dseg(p,a,b)+penalty,name))
    best=sorted(candidates)[:3]
    weights=[(1/(d+.016)**4,n) for d,n in best];total=sum(w for w,n in weights)
    for w,n in weights:groups[n].add([v.index],w/total,'REPLACE')
def skin(ob):
    ob.parent=rig;modifier=ob.modifiers.new('Skin','ARMATURE');modifier.object=rig
skin(body)
for ob,group in accents:
    vg=ob.vertex_groups.new(name=group);vg.add(list(range(len(ob.data.vertices))),1,'REPLACE');skin(ob)
# Combine all materials and vertex groups into one skeletal mesh.
bpy.ops.object.select_all(action='DESELECT')
for ob in [body]+[x[0] for x in accents]:ob.select_set(True)
bpy.context.view_layer.objects.active=body;bpy.ops.object.join()
body=bpy.context.object;body.name='SK_Familiar'
bpy.context.scene.render.fps=30
def selected():
    bpy.ops.object.select_all(action='DESELECT');body.select_set(True);rig.select_set(True);bpy.context.view_layer.objects.active=rig
def export(name,anim):
    selected();bpy.ops.export_scene.fbx(filepath=str(out/name),use_selection=True,object_types={'ARMATURE','MESH'},add_leaf_bones=False,axis_forward='-Y',axis_up='Z',bake_anim=anim,bake_anim_use_all_actions=False,bake_anim_use_nla_strips=False,bake_anim_simplify_factor=0)
export('Familiar.fbx',False)
for label,frames in [('Idle',61),('Walk',31)]:
    rig.animation_data_clear()
    for f in range(1,frames+1):
        phase=(f-1)/(frames-1)*math.tau
        for pb in rig.pose.bones:
            pb.rotation_mode='XYZ';pb.rotation_euler=(0,0,0)
            if pb.name.startswith('tail'):pb.rotation_euler.z=.18*math.sin(phase+.35*int(pb.name[-1]))
            if pb.name=='head':pb.rotation_euler.x=.04*math.sin(phase)
            if label=='Walk' and ('front_' in pb.name or 'hind_' in pb.name):
                sign=1 if ('front_L' in pb.name or 'hind_R' in pb.name) else -1
                pb.rotation_euler.x=sign*(.39 if pb.name.endswith('upper') else -.25)*math.sin(phase)
            pb.keyframe_insert(data_path='rotation_euler',frame=f,group=pb.name)
    bpy.context.scene.frame_start=1;bpy.context.scene.frame_end=frames;bpy.context.scene.frame_set(1)
    rig.animation_data.action.name='Familiar_'+label
    export('Familiar_'+label+'.fbx',True)
print('D14 Familiar exported:',[(p.name,p.stat().st_size) for p in out.glob('*.fbx')])
