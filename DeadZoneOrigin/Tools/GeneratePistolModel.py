"""Generates an original 3D pistol prop (visual-only, no functional weapon design).
Run outside Unreal: pip install trimesh numpy. The authored GLB is already bundled.
"""
from pathlib import Path
import json
import numpy as np
import trimesh
ROOT=Path(__file__).resolve().parents[1]
OUTPUT=ROOT/'SourceArt'/'CharacterModels'/'SM_Weapon_Pistol.glb'
parts=[]

def add_box(size,position,color,rot=0):
    obj=trimesh.creation.box(extents=size)
    if rot: obj.apply_transform(trimesh.transformations.rotation_matrix(np.radians(rot),[1,0,0]))
    obj.apply_translation(position)
    obj.visual.vertex_colors=np.tile(np.asarray(color,dtype=np.uint8),(len(obj.vertices),1))
    parts.append(obj)

def add_cylinder(r,h,position,color,sections=24):
    obj=trimesh.creation.cylinder(radius=r,height=h,sections=sections)
    obj.apply_translation(position)
    obj.visual.vertex_colors=np.tile(np.asarray(color,dtype=np.uint8),(len(obj.vertices),1))
    parts.append(obj)

metal=(29,37,43,255);rubber=(24,27,29,255);steel=(82,94,94,255);accent=(127,51,31,255)
add_box((.083,.135,.47),(0,0,.19),metal)
add_box((.106,.139,.345),(0,0,.385),steel)
add_box((.075,.105,.26),(0,-.045,-.09),rubber,15)
add_box((.083,.110,.028),(0,-.09,-.208),metal)
add_box((.115,.17,.033),(0,-.002,.548),rubber)
add_box((.064,.045,.018),(0,.08,.458),rubber)
add_box((.065,.045,.019),(0,-.06,.46),rubber)
add_box((.020,.06,.037),(0,.05,.51),accent)
add_box((.07,.024,.02),(0,.08,.57),rubber)
add_cylinder(.018,.16,(0,0,.548),rubber)
add_box((.047,.036,.072),(0,.070,.025),steel)
add_box((.04,.022,.032),(0,.103,.01),accent)
mesh=trimesh.util.concatenate(parts)
OUTPUT.write_bytes(mesh.export(file_type='glb'))
manifest=OUTPUT.parent/'character_manifest.json'
data=json.loads(manifest.read_text(encoding='utf-8'))
data['parts']=[p for p in data['parts'] if not(p['character']=='Weapon' and p['part']=='Pistol')]
data['parts'].append({'character':'Weapon','part':'Pistol','file':OUTPUT.name,'vertices':len(mesh.vertices),'triangles':len(mesh.faces),'material':'vertex_colors','scale':'meters'})
manifest.write_text(json.dumps(data,ensure_ascii=False,indent=2),encoding='utf-8')
print('Pistol 3D mesh:',OUTPUT.name,'vertices',len(mesh.vertices),'triangles',len(mesh.faces))
