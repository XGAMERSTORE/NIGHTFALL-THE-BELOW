#!/usr/bin/env python3
"""Generate original high-detail 3D static body segments (GLB) for DEAD ZONE: ORIGIN.
Requires numpy and trimesh. Runtime Unreal does not require Python, only one-time import.
All measurements are in METERS; Unreal's glTF importer converts meters to centimetres.
Meshes are vertex-colored and assembled as static rigid parts for code-driven animations.
These are authored procedural models, not scanned, rigged or photoreal human assets.
"""
from pathlib import Path
import json, math, random
import numpy as np
import trimesh

ROOT=Path(__file__).resolve().parent.parent
OUT=ROOT/'SourceArt'/'CharacterModels'
OUT.mkdir(parents=True,exist_ok=True)
SEED=11107
rng=np.random.default_rng(SEED)

# Material palette. Geometry receives small per-vertex dirt/bleaching variations.
P={
 'cloth':(45,53,54), 'cloth2':(30,38,42), 'armor':(49,57,59),'armor2':(71,75,72),
 'steel':(85,96,99),'metal':(40,46,47),'black':(18,22,26), 'straps':(31,32,27),
 'buckles':(135,141,132),'light':(18,128,121), 'orange':(145,81,42),
 'skin':(111,109,98),'bone':(166,153,132),'dried':(65,29,27),'meat':(96,35,37),
 'infect':(131,29,25),'infect2':(78,18,23),'vein':(62,22,29),
 'pelt':(69,62,55),'pelt2':(42,40,40), 'fur':(48,42,40),
 'crowskin':(37,35,39), 'feather':(28,30,37), 'wing2':(54,54,63),
 'hooves':(28,29,26),'eye':(150,51,30), 'eye2':(110,22,27),
}

class Sculpt:
 def __init__(self, name): self.name=name; self.parts=[]
 def add(self, mesh, color, grime=.12):
  if mesh is None or len(mesh.vertices)==0: return
  m=mesh.copy(); m.remove_unreferenced_vertices()
  base=np.array(P.get(color,color),dtype=float)
  coords=np.array(m.vertices)
  # hand-crafted noise for tonal variation; designed to survive vertex color import
  pat=np.sin(coords[:,0]*31+coords[:,2]*13)+np.cos(coords[:,1]*52-coords[:,0]*18)
  jitter=(pat*grime*0.30 + rng.normal(0,grime*.20,len(coords)))[:,None]
  col=np.maximum(2,np.minimum(255,base[None,:]*(1+jitter))).astype(np.uint8)
  m.visual.vertex_colors=np.column_stack([col,np.full(len(col),255,dtype=np.uint8)])
  self.parts.append(m)
 def sphere(self,p,rad,col,detail=2,grime=.12):
  # Finer organic silhouette; uneven skin/fabric instead of perfect game-primitive spheres.
  detail=max(detail,4 if col in ('skin','meat','pelt','pelt2','cloth','cloth2','dried','fur') else 3)
  mesh=trimesh.creation.icosphere(subdivisions=detail,radius=1.0)
  local=np.asarray(mesh.vertices).copy()
  verts=local*np.array(rad)
  if col in ('skin','meat','pelt','pelt2','cloth','cloth2','dried','fur'):
   ns=np.sin(local[:,0]*35+local[:,1]*7)*np.sin(local[:,2]*29-local[:,1]*13)
   ns+=.32*np.sin(local[:,0]*83+local[:,2]*26)*np.cos(local[:,1]*62)
   verts += local*(.0035*ns)[:,None]
  mesh.vertices=verts+np.array(p)
  self.add(mesh,col,grime)
 def cylinder(self,a,b,r,col,sections=12,r_end=None):
  a=np.array(a,dtype=float);b=np.array(b,dtype=float);d=b-a; ln=np.linalg.norm(d)
  if ln<1e-6:return
  # tapered, can be used for tapering limbs and spines
  if r_end is not None and abs(r-r_end)>0.001:
   v=[];f=[]
   for z,rr in ((0,r),(ln,r_end)):
    for j in range(sections):
     ang=j*2*np.pi/sections;v.append([rr*np.cos(ang),rr*np.sin(ang),z])
   for j in range(sections):
    k=(j+1)%sections;f.extend(((j,k,sections+k),(j,sections+k,sections+j)))
   f.extend([(i, (i+1)%sections, sections*2) for i in range(sections)])
   v.append([0,0,0]);bottom=sections*2
   f[-sections:]=[(bottom,(i+1)%sections,i) for i in range(sections)]
   v.append([0,0,ln]);top=len(v)-1
   f.extend([(sections+i,sections+(i+1)%sections,top) for i in range(sections)])
   mesh=trimesh.Trimesh(vertices=v,faces=f,process=False)
  else:
   mesh=trimesh.creation.cylinder(radius=r,height=ln,sections=sections)
   mesh.apply_translation((0,0,ln/2))
  rot=trimesh.geometry.align_vectors([0,0,1],d/ln)
  mesh.apply_transform(rot);mesh.apply_translation(a)
  self.add(mesh,col,grime=.07)
 def box(self,p,size,col,angle=0):
  # Rounded engineered edges: actual bevel topology, not six flat cube faces.
  m=trimesh.creation.box(extents=size)
  m=m.subdivide()
  m=m.subdivide()
  half=np.asarray(size,dtype=float)*.5
  bevel=min(.012,float(min(half))*.75)
  q=np.asarray(m.vertices,dtype=float)
  inner=np.clip(q,-half+bevel,half-bevel)
  d=q-inner
  n=np.linalg.norm(d,axis=1)
  m.vertices=inner+np.divide(d,n[:,None],out=np.zeros_like(d),where=n[:,None]>1e-9)*bevel
  if angle:m.apply_transform(trimesh.transformations.rotation_matrix(math.radians(angle),[0,0,1]))
  m.apply_translation(p);self.add(m,col,.045)
 def chain(self,pts,rad,col,sections=9):
  for i in range(len(pts)-1):
   rr=rad*(1-i/max(1,len(pts)))+.008
   self.cylinder(pts[i],pts[i+1],rr,col,sections=sections,r_end=rr*.77)
 def spike(self,a,b,rad,col):self.cylinder(a,b,rad,col,sections=9,r_end=.001)
 def surface(self):
  out=trimesh.util.concatenate(self.parts)
  out.metadata['name']=self.name
  return out

manifest=[]
def export(char,part,s):
 filename=f'SM_{char}_{part}.glb'
 mesh=s.surface()
 # Original sculpt coordinates follow Unreal convention (+X forward,+Y right,+Z up).
 # glTF requires RH Y-up (+Z forward, -X right). Reflect Y and permute axes;
 # reverse triangle winding to retain outward-facing normals under this reflection.
 original=np.asarray(mesh.vertices).copy()
 mesh.vertices=np.column_stack((-original[:,1],original[:,2],original[:,0]))
 mesh.faces=mesh.faces[:,::-1]
 if mesh.is_empty: raise RuntimeError(f'empty {char} {part}')
 glb=mesh.export(file_type='glb')
 (OUT/filename).write_bytes(glb)
 manifest.append({'character':char,'part':part,'file':filename,
                  'vertices':len(mesh.vertices),'triangles':len(mesh.faces),
                  'material':'vertex_colors','scale':'meters'})
 print(f'{char:12s} {part:8s} {len(mesh.vertices):>6} vertices {len(mesh.faces):>6} tris {len(glb)//1024} KiB')

def rivets(s,positions,col='buckles',rad=.009):
 for pt in positions:s.sphere(pt,(rad,rad,rad),'steel',detail=1)

def stripes(s,side=1,glow=False):
 for i in range(4):
  y=side*(.216+i*.002)
  s.box((.11,y,.23-i*.045),(.09,.013,.012),'armor2')
 if glow:s.box((.20,side*.234,.26),(.014,.012,.085),'light')

def survivor():
 char='Survivor'
 s=Sculpt(char+'Torso')
 s.sphere((0,0,-.06),(.27,.205,.40),'cloth',3)
 s.sphere((.08,0,.12),(.27,.215,.28),'armor',3)
 # front plate, six ribs with hard-edge detailed rim
 s.box((.258,0,.15),(.057,.35,.40),'armor2')
 s.box((.293,0,.19),(.025,.27,.29),'armor')
 for z in (.34,.265,.19,.115,.04):
  s.box((.307,0,z),(.018,.235,.008),'steel')
 for sy in (-1,1):
  s.sphere((0,sy*.28,.27),(.15,.13,.105),'armor2',2)
  s.box((.265,sy*.21,-.12),(.035,.065,.40),'straps')
  s.box((.286,sy*.2,-.13),(.044,.095,.055),'buckles')
  stripes(s,sy,glow=True)
  s.cylinder((-.23,sy*.15,.29),(.20,sy*.22,-.24),.026,'straps')
 # pouch belt, magazines and clips, survival equipment
 s.cylinder((0,0,-.30),(0,0,-.28),.305,'straps',20)
 for yy in (-.20,-.07,.08,.20):
  s.box((.23,yy,-.32),(.10,.10,.15),'pelt2')
  s.box((.288,yy,-.28),(.015,.07,.02),'buckles')
 s.box((-.26,0,.025),(.19,.35,.57),'cloth2')
 s.box((-.363,0,.045),(.055,.28,.40),'armor2')
 s.cylinder((-.29,.19,.27),(-.25,.19,.56),.012,'steel')
 s.sphere((-.25,.19,.58),(.032,.032,.05),'orange',1)
 # chest glowing status bar and ID patch
 s.box((.330,.12,.19),(.012,.076,.045),'light')
 s.box((.330,-.13,.31),(.008,.09,.050),'black')
 rivets(s,[(.325,yy,zz) for yy in (-.17,.17) for zz in (.33,.02)])
 export(char,'Torso',s)
 
 s=Sculpt(char+'Head')
 s.sphere((0,0,.0),(.14,.14,.175),'skin',3)
 s.sphere((-.018,0,.068),(.164,.161,.141),'armor',3)
 s.sphere((.11,0,.023),(.113,.141,.078),'black',3)
 s.box((.16,0,-.040),(.075,.20,.105),'armor2')
 s.box((.205,0,.029),(.018,.20,.037),'steel')
 for yy in (-.08,0,.08):s.box((.219,yy,-.072),(.025,.019,.065),'black')
 s.sphere((.147,-.058,.045),(.02,.035,.027),'light',2)
 s.sphere((.147,.058,.045),(.02,.035,.027),'light',2)
 for sy in (-1,1):
  s.sphere((-.01,sy*.15,-.012),(.07,.04,.10),'black',2)
  s.box((-.08,sy*.149,.06),(.17,.014,.027),'straps')
  s.box((.035,sy*.14,.115),(.14,.027,.040),'steel')
  rivets(s,[(.12,sy*.137,z) for z in (.03,-.03)])
 s.box((-.10,0,-.15),(.15,.18,.055),'cloth2')
 # Curved armored eyebrow rim, filtered respirator discs and non-glowing visor glass.
 s.sphere((.154,0,.092),(.049,.122,.013),'steel',3,.02)
 s.sphere((.195,0,-.053),(.050,.074,.049),'metal',4,.02)
 for sy in (-1,1):
  s.sphere((.205,sy*.104,-.059),(.042,.018,.042),'metal',4,.05)
  s.cylinder((.223,sy*.104,-.080),(.235,sy*.104,-.024),.006,'steel',8)
  for i in range(4):
   s.box((.234,sy*.088,-.06+i*.014),(.006,.032,.004),'armor2')
 s.box((-.10,0,-.165),(.11,.18,.017),'steel')
 export(char,'Head',s)
 for side,name in [(-1,'ArmL'),(1,'ArmR')]:
  s=Sculpt(char+name)
  s.sphere((0,0,-.09),(.15,.14,.23),'cloth',3)
  s.sphere((.018,0,-.29),(.125,.11,.24),'cloth2',3)
  s.sphere((.08,0,-.14),(.13,.12,.18),'armor2',2)
  s.box((.160,0,-.21),(.032,.13,.20),'armor')
  s.cylinder((.135,0,-.41),(.145,0,-.63),.09,'straps',14,r_end=.078)
  s.sphere((.148,0,-.66),(.12,.095,.104),'black',2)
  # articulating finger shapes (hand follows arm) 
  for yy in (-.062,-.020,.022,.062):s.cylinder((.19,yy,-.70),(.25,yy,-.78),.018,'armor2',8)
  s.box((.175,0,-.36),(.018,.135,.07),'light' if side==1 else 'orange')
  for z in (-.05,-.19,-.33):s.box((.135,0,z),(.018,.13,.014),'steel')
  export(char,name,s)
 for side,name in [(-1,'LegL'),(1,'LegR')]:
  s=Sculpt(char+name)
  s.sphere((0,0,-.19),(.15,.145,.28),'cloth',3)
  s.sphere((.018,0,-.47),(.115,.12,.29),'cloth2',3)
  s.box((.13,0,-.45),(.048,.16,.24),'armor2')
  s.box((.17,0,-.46),(.018,.13,.19),'armor')
  s.sphere((.07,0,-.75),(.155,.13,.11),'black',2)
  s.sphere((.18,0,-.83),(.21,.14,.10),'black',2)
  for z in (-.20,-.32,-.45,-.57):s.box((.135,0,z),(.03,.17,.014),'steel')
  s.box((.27,0,-.835),(.029,.17,.02),'steel')
  export(char,name,s)


def zombie_human():
 char='ZombieHuman'
 s=Sculpt(char+'Torso')
 s.sphere((0,0,-.07),(.28,.21,.40),'pelt',3)
 s.sphere((.05,0,.20),(.305,.25,.23),'pelt2',3)
 s.sphere((.215,-.09,.045),(.09,.18,.21),'meat',2)
 s.sphere((.278,-.09,.085),(.065,.09,.13),'infect',2)
 for j in range(5):s.cylinder((.281,-.22+j*.055,.18),(.301,-.22+j*.055,-.07),.012,'bone')
 s.chain([(-.17,-.12,.37),(-.08,-.08,.40),(.06,-.08,.41),(.13,-.06,.37)],.04,'bone')
 for side in (-1,1):
  s.sphere((.03,side*.27,.26),(.16,.14,.13),'skin',2)
  s.cylinder((.01,side*.21,.26),(.20,side*.18,-.16),.018,'dried')
 s.sphere((-.27,.10,-.03),(.09,.07,.19),'infect2',2)
 for j in range(14):
  a=rng.uniform(-.26,.3);b=rng.uniform(-.22,.22);z=rng.uniform(-.32,.31)
  s.sphere((a,b,z),(.018,.014,.025),'meat' if j%3 else 'infect',1)
 export(char,'Torso',s)
 s=Sculpt(char+'Head')
 s.sphere((0,0,0),(.144,.14,.178),'skin',3)
 s.sphere((-.072,.02,.118),(.125,.125,.088),'pelt2',2)
 # swollen face and asymmetrical infected jaw
 s.sphere((.11,.07,-.070),(.10,.083,.060),'meat',2)
 s.sphere((.135,-.034,.052),(.032,.052,.047),'black',2)
 s.sphere((.156,-.057,.051),(.025,.028,.029),'eye',2)
 s.sphere((.13,.075,.04),(.032,.04,.035),'eye2',2)
 s.sphere((.175,0,-.075),(.054,.104,.030),'dried',2)
 for yy in np.linspace(-.075,.075,7):s.spike((.205,float(yy),-.074),(.235,float(yy),-.115),.008,'bone')
 s.cylinder((.122,-.1,.13),(.19,-.07,-.018),.015,'vein')
 s.sphere((-.11,.126,-.055),(.076,.042,.071),'infect2',2)
 for j in range(10):
  y=rng.uniform(-.11,.11);x=rng.uniform(-.13,.02)
  s.spike((x,y,.17),(x-.015,y,.20+rng.uniform(.01,.08)),.011,'pelt2')
 # Facial planes: cheekbones, temples, nose bridge, brow, lips and ears.
 # Asymmetrical swollen tissues read more like an infected person than a glowing skull.
 for sy in (-1,1):
  s.sphere((.068,sy*.093,-.033),(.065,.056,.045),'skin',4,.18)
  s.sphere((.075,sy*.068,.065),(.055,.061,.025),'dried',4,.1)
  s.sphere((-.025,sy*.15,-.035),(.036,.02,.060),'skin',4,.1)
  s.sphere((.138,sy*.064,-.022),(.024,.014,.014),'dried',3,.1)
  for k in range(4):
   px=.067+k*.017
   s.cylinder((px,sy*(.100-k*.011),.095), (px+.021,sy*(.104-k*.014),.075),.005,'vein',8)
 s.sphere((.13,0,-.008),(.049,.035,.059),'skin',4)
 s.sphere((.167,0,-.035),(.029,.043,.018),'dried',4)
 s.sphere((.160,0,-.116),(.042,.091,.012),'dried',4)
 for i in range(10):
  yy=(i-4.5)*.017
  s.cylinder((.163,yy,-.108),(.184,yy,-.122),.0038,'bone',6)
 export(char,'Head',s)
 for side,name in [(-1,'ArmL'),(1,'ArmR')]:
  s=Sculpt(char+name)
  s.sphere((0,0,-.14),(.132,.128,.22),'skin',3)
  s.sphere((.014,0,-.40),(.103,.097,.25),'skin',3)
  s.sphere((.11,0,-.2),(.06,.12,.13),'dried',2)
  s.cylinder((.17,0,-.22),(.24,0,-.41),.018,'bone')
  for j in range(7):
   z=-rng.uniform(.1,.64)
   s.sphere((rng.uniform(.07,.13),rng.uniform(-.07,.07),z),(.02,.018,.041),'infect' if j%2 else 'meat',1)
  s.sphere((.01,0,-.65),(.08,.10,.10),'dried',2)
  for y in (-.07,-.035,0,.035,.07):
   s.cylinder((.035,y,-.7),(.18,y,-.84),.014,'bone',9)
  export(char,name,s)
 for side,name in [(-1,'LegL'),(1,'LegR')]:
  s=Sculpt(char+name)
  s.sphere((0,0,-.21),(.151,.14,.29),'pelt',3)
  s.sphere((.035,0,-.54),(.116,.102,.26),'skin',3)
  s.sphere((.11,0,-.50),(.043,.09,.17),'meat',2)
  s.cylinder((.144,0,-.46),(.155,0,-.69),.011,'bone')
  s.sphere((.17,0,-.86),(.20,.115,.11),'pelt2',2)
  for j in range(7):
   z=-rng.uniform(.1,.71)
   s.sphere((rng.uniform(.07,.1),rng.uniform(-.09,.09),z),(.022,.016,.035),'infect' if j%2 else 'dried',1)
  export(char,name,s)


def canine():
 char='ZombieDog'
 s=Sculpt(char+'Torso')
 s.sphere((0,0,0),(.46,.21,.245),'pelt2',3)
 s.sphere((.23,0,.05),(.25,.265,.30),'pelt',3)
 s.sphere((-.27,0,-.01),(.22,.23,.20),'pelt2',3)
 # ribs exposed on side, muscle slashes, bony dorsal spines
 for side in (-1,1):
  s.sphere((.04,side*.207,.01),(.25,.045,.19),'meat',2)
  for k in range(6):
   x=-.21+k*.084
   s.chain([(x,side*.22,.12),(x+.013,side*.26,.035),(x+.01,side*.23,-.11)],.022,'bone')
 for k in range(8):
  x=-.4+k*.11
  s.spike((x,0,.20),(x-.06,0,.32+0.1*(k%3)),.04,'bone')
 export(char,'Torso',s)
 s=Sculpt(char+'Head')
 s.sphere((0,0,0),(.23,.17,.18),'pelt',3)
 s.sphere((.19,0,-.06),(.23,.12,.09),'dried',3)
 s.sphere((.23,0,-.105),(.20,.09,.05),'black',2)
 s.sphere((.17,0,-.14),(.19,.10,.038),'meat',2)
 for sy in (-1,1):
  s.sphere((.09,sy*.14,.06),(.04,.037,.035),'eye',2)
  s.spike((-.16,sy*.115,.14),(-.22,sy*.15,.42),.06,'pelt2')
  s.chain([(0,sy*.12,-.03),(.10,sy*.14,-.055),(.25,sy*.12,-.10)],.024,'bone')
  for k in range(5):
   x=.15+k*.045
   s.spike((x,sy*.1,-.11),(x+.015,sy*.082,-.17),.012,'bone')
 s.sphere((.39,0,-.06),(.065,.09,.07),'black',2)
 export(char,'Head',s)
 for name in ['LegFL','LegFR','LegBL','LegBR']:
  s=Sculpt(char+name)
  s.sphere((0,0,-.12),(.115,.11,.17),'pelt',3)
  s.sphere((.018,0,-.35),(.075,.072,.18),'pelt2',3)
  s.sphere((.075,0,-.5),(.145,.10,.07),'black',2)
  for yy in (-.05,0,.05):s.spike((.14,yy,-.50),(.245,yy,-.52),.025,'bone')
  for j in range(4):
   z=-.13-j*.09
   s.sphere((-.056,.04,z),(.015,.024,.045),'meat',1)
  export(char,name,s)
 s=Sculpt(char+'Tail')
 s.chain([(0,0,0),(-.16,0,.1),(-.31,0,.14),(-.47,0,.2)],.06,'pelt2')
 for j in range(5):s.spike((-.16-j*.065,0,.13+j*.017),(-.19-j*.065,0,.25+j*.015),.03,'bone')
 export(char,'Tail',s)


def deer():
 char='ZombieDeer'
 s=Sculpt(char+'Torso')
 s.sphere((0,0,0),(.62,.25,.32),'pelt',3)
 s.sphere((.31,0,.12),(.30,.26,.38),'pelt2',3)
 s.sphere((-.36,0,-.07),(.26,.27,.24),'pelt2',3)
 for sy in (-1,1):
  s.sphere((.12,sy*.24,.05),(.24,.05,.27),'dried',2)
  s.chain([(-.15,sy*.28,.22),(.11,sy*.3,.16),(.35,sy*.29,-.06)],.017,'bone')
 for x in np.linspace(-.48,.45,10):s.spike((float(x),0,.27),(float(x)-.015,0,.34+rng.uniform(.03,.20)),.032,'bone')
 export(char,'Torso',s)
 s=Sculpt(char+'Head')
 s.sphere((0,0,0),(.22,.14,.21),'pelt',3)
 s.sphere((.14,0,-.04),(.26,.11,.11),'skin',3)
 s.sphere((.345,0,-.022),(.055,.087,.05),'black',2)
 for sy in (-1,1):
  s.sphere((.08,sy*.13,.04),(.04,.035,.04),'eye',2)
  s.sphere((-.12,sy*.20,.08),(.12,.075,.05),'pelt2',2)
  s.chain([(-.1,sy*.10,.16),(-.14,sy*.17,.48),(-.2,sy*.22,.79),(-.28,sy*.30,1.05)],.045,'bone')
  for b in (0,1,2):
   z=.41+b*.20
   x=-.12-b*.045
   s.chain([(x,sy*(.17+b*.03),z),(x+.20,sy*(.22+b*.06),z+.13),(x+.34,sy*(.25+b*.07),z+.23)],.023,'bone')
 s.sphere((.11,-.05,-.02),(.07,.025,.06),'meat',2)
 export(char,'Head',s)
 for name in ['LegFL','LegFR','LegBL','LegBR']:
  s=Sculpt(char+name)
  s.sphere((0,0,-.15),(.12,.12,.24),'pelt',3)
  s.sphere((.01,0,-.49),(.078,.078,.29),'bone',2)
  s.cylinder((0,0,-.58),(.01,0,-.85),.052,'pelt2',10,r_end=.040)
  s.sphere((.08,0,-.94),(.125,.095,.066),'hooves',2)
  s.box((.17,0,-.95),(.02,.01,.07),'bone')
  export(char,name,s)
 s=Sculpt(char+'Tail')
 s.chain([(0,0,0),(-.13,0,.07),(-.27,0,.02)],.06,'pelt2')
 s.sphere((-.28,0,.02),(.10,.08,.06),'pelt',2)
 export(char,'Tail',s)


def crow():
 char='ZombieCrow'
 s=Sculpt(char+'Torso')
 s.sphere((0,0,0),(.31,.17,.175),'feather',3)
 s.sphere((.12,0,-.052),(.25,.15,.14),'crowskin',2)
 for side in (-1,1):
  for k in range(12):
   x=-.23+k*.043
   s.spike((x,side*.13,.06),(x-.08,side*.16,-.10),.028,'wing2')
 for j in range(6):
  sy=(j-2.5)*.037
  s.spike((-.26,sy,.02),(-.65,sy*1.5,.03),.036,'feather')
 export(char,'Torso',s)
 s=Sculpt(char+'Head')
 s.sphere((0,0,0),(.14,.12,.13),'crowskin',3)
 s.spike((.09,0,.005),(.33,0,-.07),.10,'bone')
 for sy in (-1,1):
  s.sphere((.055,sy*.1,.04),(.027,.015,.028),'eye',2)
  s.sphere((-.11,sy*.07,.11),(.05,.035,.06),'dried',2)
 export(char,'Head',s)
 for side,name in [(-1,'WingL'),(1,'WingR')]:
  s=Sculpt(char+name)
  s.sphere((0,0,0),(.10,.18,.04),'feather',2)
  s.chain([(0,0,0),(-.11,side*.21,.04),(-.28,side*.45,.11)],.038,'bone')
  for k in range(13):
   t=k/12
   x=-.07-k*.023; y=side*(.12+t*.48)
   s.sphere((x,y,0),(.07,.065,.017),'wing2' if k%3==0 else 'feather',2)
   s.spike((x,y,0),(x-.09,y+side*(.16+t*.13),.01),.029,'feather')
  export(char,name,s)
 for side,name in [(-1,'LegL'),(1,'LegR')]:
  s=Sculpt(char+name)
  s.chain([(0,0,0),(.04,0,-.11),(-.03,0,-.22)],.016,'bone')
  for yy in (-.045,0,.045):s.chain([(-.03,0,-.22),(.09,yy,-.245),(.15,yy*1.5,-.26)],.012,'bone')
  export(char,name,s)


def mutant():
 char='Mutant'
 s=Sculpt(char+'Torso')
 s.sphere((0,0,-.05),(.49,.43,.60),'pelt2',3)
 s.sphere((.33,-.15,.18),(.38,.30,.42),'meat',3)
 s.sphere((.25,.31,-.22),(.31,.28,.38),'infect2',3)
 s.sphere((.37,-.20,.20),(.17,.20,.28),'infect',2)
 for j in range(14):
  y=rng.uniform(-.37,.37);z=rng.uniform(-.47,.49);x=rng.uniform(-.20,.40)
  s.sphere((x,y,z),(.06,.06,.08),'infect' if j%3==0 else 'vein',2)
 for sy in (-1,1):
  s.sphere((.05,sy*.44,.35),(.26,.28,.24),'pelt',3)
  for j in range(5):
   x=-.32+j*.15
   s.spike((x,sy*.30,.45),(x-.10,sy*(.28+rng.uniform(.06,.25)),.77+rng.uniform(.01,.23)),.077,'bone')
 # exposed rib cage
 for j in range(5):
  z=-.28+j*.15
  s.chain([(.21,-.31,z+.06),(.47,-.26,z),(.58,0,z-.06)],.028,'bone')
 export(char,'Torso',s)
 s=Sculpt(char+'Head')
 s.sphere((0,0,0),(.265,.25,.30),'skin',3)
 s.sphere((.17,-.12,.11),(.14,.19,.16),'infect2',3)
 s.sphere((.19,.13,-.06),(.16,.14,.10),'meat',3)
 for yy in (-.16,.0,.16):
  s.sphere((.23,yy,.04),(.064,.042,.047),'eye',2)
  s.spike((.20,yy,-.14),(.34,yy,-.25),.034,'bone')
 for k in range(8):
  y=rng.uniform(-.17,.17);x=rng.uniform(-.17,.08)
  s.spike((x,y,.24),(x-.1,y,.40+rng.uniform(0,.16)),.038,'bone')
 export(char,'Head',s)
 for side,name in [(-1,'ArmL'),(1,'ArmR')]:
  s=Sculpt(char+name)
  s.sphere((0,0,-.18),(.24,.22,.34),'pelt',3)
  s.sphere((.04,0,-.55),(.20,.18,.32),'meat',3)
  s.sphere((.18,0,-.35),(.15,.145,.2),'infect2',2)
  for k in range(7):
   z=-.09-k*.10
   s.spike((-.18,0,z),(-.35,0,z+.09),.045,'bone')
  s.sphere((.06,0,-.87),(.25,.215,.17),'pelt2',2)
  for y in np.linspace(-.16,.16,5):s.spike((.22,float(y),-.93),(.43,float(y),-1.08),.035,'bone')
  export(char,name,s)
 for side,name in [(-1,'LegL'),(1,'LegR')]:
  s=Sculpt(char+name)
  s.sphere((0,0,-.29),(.28,.27,.40),'pelt2',3)
  s.sphere((.025,0,-.64),(.205,.20,.28),'meat',3)
  s.sphere((.19,0,-.55),(.09,.13,.13),'infect',2)
  s.sphere((.15,0,-.95),(.33,.23,.15),'black',2)
  for y in (-.11,0,.11):s.spike((.33,y,-.96),(.48,y,-1.02),.06,'bone')
  export(char,name,s)


def weapon():
 s=Sculpt('Rifle')
 s.box((0,0,0),(.62,.12,.16),'armor')
 s.box((.36,0,.01),(.36,.085,.11),'steel')
 s.cylinder((.4,0,.002),(.97,0,.002),.043,'black',18)
 s.cylinder((.92,0,.002),(1.04,0,.002),.061,'metal',18)
 for i in range(13):s.box((.45+i*.037,0,.048),(.018,.122,.014),'armor2')
 s.box((-.31,0,-.03),(.40,.105,.12),'black')
 s.box((-.28,0,-.12),(.12,.09,.21),'straps',angle=13)
 s.box((.07,0,-.18),(.145,.07,.28),'metal',angle=15)
 s.box((-.07,0,-.16),(.08,.06,.22),'straps')
 s.box((.07,0,.115),(.27,.09,.039),'metal')
 s.box((.10,0,.19),(.18,.095,.105),'armor2')
 s.cylinder((.18,0,.20),(.20,0,.20),.055,'black')
 s.sphere((.21,0,.20),(.04,.043,.038),'light',2)
 s.box((.53,0,-.084),(.18,.15,.055),'armor2')
 for sign in (-1,1):
  for j in range(4):s.box((.48+j*.053,sign*.075,-.08),(.024,.008,.05),'steel')
 s.box((.17,-.071,-.02),(.013,.011,.035),'orange')
 export('Weapon','Rifle',s)

if __name__=='__main__':
 survivor(); zombie_human(); canine(); deer(); crow(); mutant(); weapon()
 # Do not silently remove separately generated pistol or future custom character parts.
 current=OUT/'character_manifest.json'
 old=json.loads(current.read_text(encoding='utf-8'))['parts'] if current.is_file() else []
 known={entry['file'] for entry in manifest}
 others=[entry for entry in old if entry['file'] not in known and (OUT/entry['file']).is_file()]
 full_manifest=manifest+others
 current.write_text(json.dumps({'author':'Original procedural geometry for DEAD ZONE: ORIGIN', 'license':'CC0 (project-original)', 'parts':full_manifest},indent=2),encoding='utf-8')
 print('Exported',len(manifest),'GLBs + preserved',len(others),'optional meshes')
