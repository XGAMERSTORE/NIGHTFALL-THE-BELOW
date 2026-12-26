"""Build original modular vehicle and fortification GLB meshes (metric geometry, vertex colors).
This is stylized hard-surface concept art, not scanned photorealistic/rigged assets.
Requires numpy + trimesh. Used at authoring time, not by the packaged Unreal game.
"""
from pathlib import Path
from math import sin,cos,pi
import trimesh
import numpy as np
import json

OUT=Path(__file__).resolve().parents[1]/'SourceArt'/'VehicleModels'
OUT.mkdir(parents=True,exist_ok=True)

C={
'armor':(48,66,65,255),'olive':(68,84,74,255),'dark':(18,24,29,255),
'steel':(100,110,111,255),'rust':(109,53,39,255),'rubber':(15,17,18,255),
'glass':(38,87,94,255),'light':(78,236,206,255),'yellow':(238,178,61,255),
'red':(200,39,28,255),'bone':(151,149,123,255),'shadow':(9,14,17,255),
}
class Model:
 def __init__(self): self.meshes=[]
 def add(self,m,color,center=None):
  m.visual.vertex_colors=np.tile(np.array(C.get(color,color),dtype=np.uint8),(len(m.vertices),1))
  if center is not None:m.apply_translation(center)
  self.meshes.append(m)
 def box(self,center,size,color,rot=None):
  m=trimesh.creation.box(extents=size)
  if rot:
   m.apply_transform(trimesh.transformations.rotation_matrix(np.deg2rad(rot[1]),[0,0,1]))
   m.apply_transform(trimesh.transformations.rotation_matrix(np.deg2rad(rot[0]),[0,1,0]))
   m.apply_transform(trimesh.transformations.rotation_matrix(np.deg2rad(rot[2]),[1,0,0]))
  self.add(m,color,center)
 def tube(self,a,b,radius,color,sections=12):
  a=np.asarray(a,dtype=float);b=np.asarray(b,dtype=float)
  d=b-a
  if np.linalg.norm(d)<1e-7:return
  m=trimesh.creation.cylinder(radius=radius,height=np.linalg.norm(d),sections=sections)
  m.apply_transform(trimesh.geometry.align_vectors([0,0,1],d))
  self.add(m,color,(a+b)/2)
 def sphere(self,center,radii,color,detail=2):
  m=trimesh.creation.icosphere(subdivisions=detail,radius=1.)
  m.apply_scale(radii);self.add(m,color,center)
 def wheel(self,x,y,z,r=.65,width=.37):
  self.tube((x,y-width/2,z),(x,y+width/2,z),r,'rubber',20)
  self.tube((x,y-(width+.025)/2,z),(x,y+(width+.025)/2,z),r*.5,'steel',16)
  self.tube((x,y-(width+.07)/2,z),(x,y+(width+.07)/2,z),r*.19,'dark',12)
  # Raised tire lugs around the circumference for a chunky apocalyptic tread.
  for i in range(16):
   a=2*pi*i/16
   self.box((x+cos(a)*r*.94,y,z+sin(a)*r*.94),(.20,width+.10,.17),'dark',(0,np.rad2deg(a),0))
  for i in range(8):
   a=i*pi/4
   self.tube((x+cos(a)*r*.29,y-width*.63,z+sin(a)*r*.29),
             (x+cos(a)*r*.29,y+width*.63,z+sin(a)*r*.29),.043,'steel',8)
 def export(self,name):
  m=trimesh.util.concatenate(self.meshes)
  # Unreal mesh source is +X forward, +Y right, +Z up; glTF file is Y up.
  authored=np.asarray(m.vertices).copy()
  m.vertices=np.column_stack((-authored[:,1],authored[:,2],authored[:,0]))
  m.faces=m.faces[:,::-1]
  path=OUT/('SM_'+name+'.glb');m.export(path)
  return {'file':path.name,'name':name,'triangles':int(len(m.faces)),'parts':len(self.meshes),'bytes':path.stat().st_size}

entries=[]
# WRAITH: two-seat off-road buggy with exposed suspension, roof rack, armored panels.
m=Model()
m.box((0,0,.05),(4.55,2.30,.50),'armor')
m.box((1.23,0,.43),(1.85,2.10,.42),'olive')
m.box((-1.32,0,.57),(1.90,2.08,.66),'dark')
m.box((.20,0,1.10),(2.4,1.85,1.05),'dark')
m.box((.45,0,1.61),(2.42,1.92,.18),'armor')
m.box((1.19,0,1.24),(.08,1.85,.73),'glass',(0,-22,0))
for x in [-.67,1.42]:
 for y in [-.90,.90]:m.tube((x,y,.42),(x,y,1.65),.058,'steel')
for y in [-1.05,1.05]:
 for x1,x2 in [(-2.19,-.8),(.73,2.12)]:m.box(((x1+x2)/2,y,.36),(x2-x1,.07,.46),'armor')
for x in [-1.49,1.50]:
 for y in [-1.24,1.24]:
  m.wheel(x,y,-.42,.63,.47)
  m.tube((x,y*.67,-.18),(x,y*1.15,-.4),.085,'steel')
m.box((2.25,0,.30),(.20,2.35,.25),'steel')
m.box((-2.28,0,.26),(.13,2.34,.25),'rust')
for y in [-.75,.75]:
 m.sphere((2.32,y,.66),(.19,.21,.19),'light',1)
 m.box((-2.27,y,.48),(.08,.32,.18),'red')
for i in range(7):m.box((1.7-i*.25,0,.76),(.08,1.5,.04),'steel')
for y in [-.7,.7]:m.tube((-.8,y,1.73),(-1.7,y,1.73),.07,'steel')
for x in [-1.8,-.8]:m.tube((x,-.76,1.7),(x,.76,1.7),.06,'steel')
for x in [-1.9,-1.65]:
 for y in [-.5,.5]:m.box((x,y,1.78),(.20,.22,.10),'yellow')
entries.append(m.export('Buggy_Body'))

# TITAN: 6-wheel heavy armored evacuation vehicle, plating, cage, turret, exhausts.
m=Model()
m.box((0,0,.19),(6.6,2.9,.78),'olive')
m.box((1.65,0,.98),(2.65,2.65,1.68),'armor')
m.box((-1.18,0,1.02),(3.85,2.72,1.63),'dark')
m.box((1.68,0,1.93),(2.77,2.72,.26),'olive')
m.box((-1.27,0,1.95),(3.88,2.80,.29),'steel')
m.box((2.94,0,1.32),(.08,2.05,.72),'glass',(0,0,0))
for x in [-2.66,-.26,2.35]:
 for y in [-1.6,1.6]:
  m.wheel(x,y,-.44,.77,.46)
  m.box((x,y*.92,.1),(.70,.14,.35),'rust')
for y in [-1.42,1.42]:
 for x in [-2.4,-1.5,-.6,.4]:m.box((x,y,1.05),(.74,.08,.95),'steel')
for x in [-2.9,-1.7,-.5,.7]:m.box((x,0,2.09),(.07,2.75,.10),'dark')
m.box((3.30,0,.55),(.24,3.12,.57),'dark')
m.box((-3.30,0,.55),(.16,3.15,.56),'rust')
for y in [-.9,.9]:
 m.sphere((3.41,y,.80),(.24,.23,.19),'light',1)
 m.tube((-.72,y,1.99),(-.72,y,2.87),.10,'steel')
for y in [-1.25,1.25]:
 for x in [-2.1,-1.1,.1]:m.box((x,y,1.44),(.42,.07,.20),'rust')
for x in [-2.8,-2.2,-1.6]:m.box((x,0,1.97),(.20,2.9,.09),'armor')
m.box((.03,0,2.23),(1.25,1.15,.48),'armor')
m.tube((.12,0,2.34),(1.69,0,2.44),.17,'dark')
for y in [-1.2,1.2]:m.tube((-2.8,y,1.9),(-3.15,y,2.65),.08,'steel')
entries.append(m.export('ArmoredTruck_Body'))

# RAVEN: helicopter fuselage with genuine tapered helicopter silhouettes, landing skids.
m=Model()
m.sphere((.50,0,.18),(2.75,1.32,.97),'armor',3)
m.sphere((2.15,0,.18),(1.0,1.14,.74),'glass',2)
m.box((1.55,-1.01,.04),(1.45,.06,.74),'steel')
m.box((1.55,1.01,.04),(1.45,.06,.74),'steel')
m.tube((-1.60,0,.48),(-5.80,0,1.05),.32,'olive',16)
m.box((-5.78,0,1.60),(.4,.14,2.08),'armor')
m.box((-5.8,0,2.42),(.85,.10,.14),'rust')
m.tube((-5.77,-.36,1.06),(-5.77,.36,1.06),.20,'dark')
for i in range(4):
 a=2*pi*i/4
 m.box((-5.78,cos(a)*.58,1.04+sin(a)*.59),(.12,.13,1.09),'steel',(np.rad2deg(a),0,0))
for y in [-1.25,1.25]:
 m.tube((-1.7,y,-1.04),(1.70,y,-1.04),.12,'steel')
 for x in [-1.15,1.05]:m.tube((x,y,-.9),(x,y*.78,-.24),.10,'steel')
m.tube((0,0,1.1),(0,0,2.24),.17,'dark')
m.box((0,0,2.20),(.80,.8,.20),'steel')
for x in [-.9,.2]:
 for y in [-.85,.85]:m.box((x,y,.86),(.52,.30,.11),'olive')
for y in [-1.16,1.16]:m.tube((-.6,y,-.13),(.84,y,-.13),.14,'rust')
m.box((-2.04,0,.18),(.31,2.8,.18),'armor')
for y in [-.65,.65]:m.sphere((2.70,y,.29),(.20,.19,.17),'light',1)
entries.append(m.export('Helicopter_Body'))

# Rotor is a separate asset so the Unreal game rotates it in flight.
m=Model()
for i in range(4):
 a=i*pi/2
 m.box((cos(a)*4.05,sin(a)*4.05,0),(8.1 if i%2==0 else .24,.24 if i%2==0 else 8.1,.065),'dark',(0,np.rad2deg(a),0))
m.sphere((0,0,0),(.37,.37,.18),'steel',1)
entries.append(m.export('Helicopter_Rotor'))

# Modular deployable automated turret, with rotating head asset and illuminated sensors.
m=Model()
m.box((0,0,-.62),(1.32,1.32,.32),'armor')
m.tube((0,0,-.46),(0,0,.20),.44,'steel')
m.box((0,0,-.02),(1.15,1.10,.18),'dark')
for x in [-.5,.5]:
 for y in [-.5,.5]:m.tube((x,y,-.47),(x,y,.05),.075,'steel')
for y in [-.47,.47]:m.box((0,y,-.57),(1.65,.12,.22),'rust')
entries.append(m.export('Turret_Base'))
m=Model()
m.box((0,0,0),(1.38,1.02,.68),'armor')
m.box((.62,0,.05),(.46,.85,.40),'dark')
for y in [-.31,.31]:
 m.tube((.65,y,-.07),(2.24,y,-.07),.15,'steel')
 m.tube((2.0,y,-.07),(2.30,y,-.07),.21,'dark')
m.sphere((.2,0,.49),(.27,.27,.13),'light',1)
for i in range(6):m.box((-.42+i*.17,.42,.36),(.09,.07,.16),'dark')
entries.append(m.export('Turret_Head'))

# Barricade: layered welded concrete and armoured fencing with hazards warning paint.
m=Model()
m.box((0,0,0),(4.1,.56,2.15),'armor')
m.box((0,-.35,.85),(4.5,.24,.52),'rust')
for x in np.linspace(-1.75,1.75,8):
 m.box((x,-.38,-.27),(.10,.21,1.54),'steel')
 m.box((x,0,1.26),(.13,.61,.32),'dark')
for x in [-1.8,-.9,0,.9,1.8]:
 m.box((x,.37,-.82),(.16,.46,.49),'steel')
for x in [-1.65,1.65]:m.box((x,-.48,.23),(.55,.06,.32),'yellow')
for x in [-2.05,2.05]:m.box((x,.25,-.44),(.21,.77,.45),'dark')
entries.append(m.export('Barricade_Body'))

(OUT/'vehicle_manifest.json').write_text(json.dumps({'models':entries},ensure_ascii=False,indent=2),encoding='utf-8')
print('Generated',len(entries),'GLB models:',sum(e['triangles'] for e in entries),'triangles')
for e in entries:print(e['name'],e['triangles'],e['bytes'])
