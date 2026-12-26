"""Create original 3D Sabrina-inspired witch companion assets (no licensed photos, scans or MetaHuman).
Procedural vertex-color meshes are good placeholders for cinematic custom rigged mesh.
Units: meters. glTF Y up / front +Z. Run with pip install trimesh numpy.
"""
import os, math, json
from pathlib import Path
import numpy as np
import trimesh
from scipy.spatial.transform import Rotation

ROOT=Path(__file__).resolve().parents[1]
OUT=ROOT/'SourceArt'/'SabrinaModels'
OUT.mkdir(parents=True, exist_ok=True)
rng=np.random.default_rng(1407)
parts={k:[] for k in ['Coat','Face','Hair','ArmL','ArmR','LegL','LegR','Book']}

COL={
'coat':(123,18,28,255),'coatshadow':(73,12,24,255),'lining':(155,45,40,255),
'velvet':(30,24,39,255),'skin':(202,151,135,255),'blush':(185,125,117,255),
'gold':(193,143,59,255),'hair':(192,153,98,255),'hairshadow':(131,101,58,255),
'hairlight':(213,185,128,255),'blue':(98,166,193,255),'black':(21,20,27,255),
'boot':(42,36,41,255),'bone':(225,208,183,255),'paper':(179,148,113,255),
'ink':(58,39,50,255),'red':(153,63,64,255),'white':(231,214,197,255)
}

def add(part,mesh,color):
    if not isinstance(color,str): c=color
    else:c=COL[color]
    mesh.visual.vertex_colors=np.repeat(np.asarray([c],dtype=np.uint8),len(mesh.vertices),axis=0)
    parts[part].append(mesh)

def ell(part,at,size,color,sub=3):
    m=trimesh.creation.icosphere(subdivisions=sub,radius=1)
    m.apply_scale(size);m.apply_translation(at)
    add(part,m,color)
    return m

def box(part,at,size,color):
    m=trimesh.creation.box(extents=size);m.apply_translation(at);add(part,m,color)

def cyl_between(part,a,b,r,color,sections=14,r_end=None):
    a=np.asarray(a,dtype=float); b=np.asarray(b,dtype=float)
    d=b-a
    if np.linalg.norm(d)<1e-6:return
    if r_end is None:
        m=trimesh.creation.cylinder(radius=r,height=np.linalg.norm(d),sections=sections)
    else:
        # use cone for tapered hair strands and fabric pleats
        m=trimesh.creation.cone(radius=r,height=np.linalg.norm(d),sections=sections)
        m.apply_translation((0,0,-np.linalg.norm(d)*.5))
    m.apply_transform(trimesh.geometry.align_vectors([0,0,1],d))
    m.apply_translation((a+b)*.5)
    add(part,m,color)

def coat_surface(part,profiles,color,segments=36,distortion=0.0):
    # Long tapered tailored coat with folds and cloth seam contours.
    vertices=[];faces=[]
    for j,(y,rx,rz) in enumerate(profiles):
        for i in range(segments):
            a=i/segments*2*math.pi
            flutter=1+distortion*(.5*math.sin(7*a+y*12)+.25*math.cos(11*a-y*9))
            x=rx*math.cos(a)*flutter
            z=rz*math.sin(a)*flutter
            vertices.append((x,y,z))
    for j in range(len(profiles)-1):
        for i in range(segments):
            a=j*segments+i;b=j*segments+(i+1)%segments;c=(j+1)*segments+i;d=(j+1)*segments+(i+1)%segments
            faces.extend(((a,b,c),(b,d,c)))
    faces.extend((0,i+1,i) for i in range(1,segments-1))
    base=(len(profiles)-1)*segments
    faces.extend((base,base+i,base+i+1) for i in range(1,segments-1))
    m=trimesh.Trimesh(vertices=vertices,faces=faces,process=False)
    add(part,m,color)

# torso: upper waist & flared coat, seam piping, lapels, belt, buttons, neck, jewelry
coat_surface('Coat',[(-.56,.39,.26),(-.39,.34,.24),(-.25,.28,.19),(-.06,.26,.175),(.14,.29,.18),(.28,.35,.20),(.38,.28,.17)],'coat',48,.06)
coat_surface('Coat',[(-.43,.25,.19),(-.19,.24,.17),(.08,.25,.16),(.29,.28,.18)],'velvet',32,.018)
for side in [-1,1]:
    for n in range(6):
        y=-.55+n*.13
        cyl_between('Coat',(side*(.28+n*.004),y,-.14),(side*(.20+n*.004),min(.36,y+.12),-.17),.009,'coatshadow',8)
    cyl_between('Coat',(side*.16,.30,.17),(side*.04,.16,.24),.022,'lining')
    cyl_between('Coat',(side*.04,.16,.24),(side*.13,.10,.235),.015,'gold')
    cyl_between('Coat',(side*.17,.31,-.08),(side*.22,.25,-.08),.038,'coatshadow',12)
for y in np.linspace(-.31,.18,6):
    ell('Coat',(.03,y,.225),(.023,.021,.012),'gold',2)
box('Coat',(0,-.11,.19),(.55,.048,.045),'coatshadow')
box('Coat',(0,-.11,.221),(.075,.045,.018),'gold')
ell('Coat',(0,.255,.204),(.052,.06,.010),'gold',2)
ell('Coat',(0,.255,.22),(.034,.043,.014),'blue',2)

# face fine smooth head, cheekbones, ears, eye sockets, iris, brows, lips and faint freckles
ell('Face',(0,.006,0),(.177,.224,.146),'skin',4)
ell('Face',(-.177,-.013,-.015),(.032,.069,.028),'skin',3)
ell('Face',(.177,-.013,-.015),(.032,.069,.028),'skin',3)
for s in [-1,1]:
    ell('Face',(s*.077,-.013,.131),(.049,.023,.018),'white',3)
    ell('Face',(s*.078,-.013,.150),(.020,.021,.009),'blue',3)
    ell('Face',(s*.078,-.013,.16),(.010,.014,.009),'black',3)
    ell('Face',(s*.084,-.001,.168),(.004,.005,.005),'white',2)
    cyl_between('Face',(s*.12,.039,.135),(s*.035,.041,.142),.005,'hairshadow',8)
    ell('Face',(s*.10,-.074,.121),(.025,.010,.003),'blush',2)
    for _ in range(24):
        x=s*rng.uniform(.05,.13);y=rng.uniform(-.10,-.042)
        ell('Face',(x,y,.138-abs(x)*.13),(.0025,.002,.0015), (190,112,87,255),1)
ell('Face',(0,-.069,.157),(.019,.07,.021),'skin',3)
ell('Face',(0,-.102,.167),(.034,.016,.015),'blush',2)
ell('Face',(0,-.145,.136),(.053,.011,.012),'blush',3)
# subtle chin shadow line
cyl_between('Face',(-.055,-.14,.144),(.055,-.14,.144),.004,'coatshadow',8)

# iconic short loose blond bob, side part and separated sculpted strands around face
ell('Hair',(0,.148,-.033),(.193,.120,.153),'hairshadow',3)
for i in range(185):
    angle=rng.uniform(-math.pi,math.pi)
    # hair roots mostly back/sides and crown, no large opaque mass in front of the eyes
    if math.cos(angle)>.7 and rng.random()<.78: continue
    x=.174*math.cos(angle)
    z=.139*math.sin(angle)-.010
    y=.17+rng.uniform(-.015,.07)
    length=rng.uniform(.17,.38)
    x2=x+math.copysign(rng.uniform(.0,.055),x)
    z2=z-rng.uniform(.005,.045)
    y2=y-length
    color='hairlight' if i%7==0 else 'hair' if i%3 else 'hairshadow'
    cyl_between('Hair',(x,y,z),(x2,y2,z2),rng.uniform(.003,.007),color,6)
for i in range(34):
    x=-.15+i/33*.30
    y=.22-(abs(x)*.28)
    cyl_between('Hair',(x,y,-.06),(x*.86,.09+rng.uniform(-.015,.018),.11),.0045, 'hairlight' if i%4==0 else 'hair',6)
# dark headband
for i in range(21):
    a=math.pi*i/20
    cyl_between('Hair',(.19*math.cos(a),.22+math.sin(a)*.016,-.01),(.19*math.cos(a),.225+math.sin(a)*.016,-.022),.009,'velvet',7)

# arms: cloth sleeve with realistic elbow creases and skin exposed at wrist
for s,part in [(-1,'ArmL'),(1,'ArmR')]:
    cyl_between(part,(0,.24,0),(s*.032,-.08,0),.105,'coat',28)
    ell(part,(s*.032,-.075,.0),(.10,.15,.103),'coatshadow',3)
    cyl_between(part,(s*.03,-.12,.0),(s*.02,-.32,.035),.076,'coat',24)
    for i in range(7):
        yy=-.3+i*.065
        cyl_between(part,(-.055,yy,.045),(.055,yy,.045),.004,'lining',8)
    cyl_between(part,(s*.02,-.33,.04),(s*.03,-.45,.06),.055,'skin',20)
    ell(part,(s*.03,-.455,.065),(.071,.075,.046),'skin',3)
    for n in range(4):
        cyl_between(part,(s*.03+(n-1.5)*.023,-.475,.082),(s*.03+(n-1.5)*.027,-.52,.08),.012,'skin',8)
    box(part,(0,-.32,.03),(.21,.024,.19),'gold')

# legs dark stockings, lace up ankle boots and laces
for s,part in [(-1,'LegL'),(1,'LegR')]:
    cyl_between(part,(0,.24,0),(s*.012,-.18,.01),.12,'black',24)
    ell(part,(0,-.19,0),(.12,.11,.12),'velvet',3)
    cyl_between(part,(s*.007,-.23,.01),(0,-.51,.018),.088,'boot',24)
    box(part,(0,-.50,.04),(.17,.15,.25),'boot')
    box(part,(0,-.55,.125),(.18,.058,.23),'black')
    for k in range(6):
        y=-.28-k*.034
        cyl_between(part,(-.03,y,.105),(.03,y-.022,.108),.005,'gold',8)

# spellbook leather cover, double pages, metal corners and hand-drawn occult geometry
box('Book',(0,0,0),(.38,.52,.075),'velvet')
box('Book',(0,0,.052),(.348,.50,.022),'paper')
box('Book',(0,0,.071),(.37,.51,.017),'coatshadow')
for s in [-1,1]:
    for t in [-1,1]:
        box('Book',(s*.17,t*.23,.082),(.042,.042,.009),'gold')
ell('Book',(0,0,.084),(.092,.092,.006),'gold',3)
ell('Book',(0,0,.091),(.074,.074,.005),'velvet',3)
for k in range(5):
    a=2*math.pi*k/5+math.pi/2;b=2*math.pi*(k+2)/5+math.pi/2
    cyl_between('Book',(.065*math.cos(a),.065*math.sin(a),.103),(.065*math.cos(b),.065*math.sin(b),.103),.005,'gold',6)
for n in range(7):
    y=.13+n*.021
    cyl_between('Book',(-.12,y,.081),(.12,y,.081),.0018,'ink',6)

manifest={'name':'Sabrina Spellman — original fan-game procedural visual placeholder','license':'original geometry generated for this project; TV character IP remains with its owners', 'rigged':False, 'physically_based_texturing':False,'parts':[]}
for part,meshes in parts.items():
    combined=trimesh.util.concatenate(meshes)
    # export glb with vertex colors, one contiguous UStaticMesh per body segment
    file=f'SM_Sabrina_{part}.glb'
    combined.export(OUT/file,file_type='glb')
    manifest['parts'].append(dict(part=part,file=file,vertices=int(len(combined.vertices)),triangles=int(len(combined.faces)),bounds_m=np.around(combined.bounds,3).tolist()))
(OUT/'sabrina_manifest.json').write_text(json.dumps(manifest,indent=2,ensure_ascii=False),encoding='utf-8')
print('Sabrina parts:',len(parts),'vertices:',sum(x['vertices'] for x in manifest['parts']))
