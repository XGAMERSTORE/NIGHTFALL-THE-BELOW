"""Offline preview of actual GLB geometry. Not a screenshot of gameplay or UE photorealism."""
from pathlib import Path
import numpy as np,cv2,trimesh,math
from PIL import Image,ImageDraw,ImageFont
ROOT=Path(__file__).resolve().parents[1]
SOURCE=ROOT/'SourceArt'/'SabrinaModels'
placements={'Coat':(0,1.16,0),'Face':(0,1.82,.045),'Hair':(0,1.85,-.025),'ArmL':(-.38,1.19,0),'ArmR':(.38,1.19,0),'LegL':(-.15,.68,0),'LegR':(.15,.68,0),'Book':(-.43,1.00,.24)}
meshes=[]
for part,pos in placements.items():
    m=trimesh.load(SOURCE/('SM_Sabrina_'+part+'.glb'),force='mesh')
    m.apply_translation(pos)
    meshes.append(m)
combined=trimesh.util.concatenate(meshes)
verts=np.asarray(combined.vertices)
faces=np.asarray(combined.faces)
colors=np.asarray(combined.visual.vertex_colors[:,:3],dtype=np.float64)
# viewport software rasterizer with z-sort; emissive-like rim light
w,h=720,890
background=(9,11,21)

def draw(yaw,idx):
    arr=np.empty((h,w,3),dtype=np.uint8);arr[:]=background
    # rotate around vertical Y axis, front is +Z
    ca,sa=math.cos(yaw),math.sin(yaw)
    pts=verts.copy()
    pts[:,0]=ca*verts[:,0]+sa*verts[:,2]
    pts[:,2]=-sa*verts[:,0]+ca*verts[:,2]
    camera_depth=4.2
    perspective=camera_depth/(camera_depth-pts[:,2])
    sc=312
    xp=w*.5+pts[:,0]*sc*perspective
    yp=h-115-pts[:,1]*sc*perspective
    triangles=np.stack((xp[faces],yp[faces]),axis=-1)
    depth=pts[faces,2].mean(axis=1)
    tri_colors=colors[faces].mean(axis=1)
    # calculate 3D lighting from face normal
    edge1=pts[faces[:,1]]-pts[faces[:,0]]
    edge2=pts[faces[:,2]]-pts[faces[:,0]]
    normals=np.cross(edge1,edge2)
    norms=np.linalg.norm(normals,axis=1)+.0001
    normals/=norms[:,None]
    light=np.array([-.30,.62,1]); light/=np.linalg.norm(light)
    diffuse=np.maximum(0,normals@light)
    facing=np.abs(normals[:,2])
    shade=.47+.37*diffuse+.18*facing
    tri_colors=np.clip(tri_colors*shade[:,None],0,255).astype(np.uint8)
    for fid in np.argsort(depth):
        pts2=np.round(triangles[fid]).astype(np.int32)
        if np.max(pts2[:,1])<0 or np.min(pts2[:,1])>=h:continue
        if np.max(pts2[:,0])<0 or np.min(pts2[:,0])>=w:continue
        # opencv BGR
        c=tri_colors[fid][::-1].tolist()
        cv2.fillConvexPoly(arr,pts2,c,lineType=cv2.LINE_AA)
    # soft ground glow and shadows
    arr=cv2.cvtColor(arr,cv2.COLOR_BGR2RGB)
    return Image.fromarray(arr)

front=draw(0,0)
three=draw(-.55,1)
out=Image.new('RGB',(1440,980),(9,11,21))
out.paste(front,(0,65));out.paste(three,(720,65))
d=ImageDraw.Draw(out)
try:
    font=ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf',29)
    bold=ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf',43)
except OSError:font=ImageFont.load_default();bold=font
for x,label in [(36,'PREVIEW • FRONT'),(752,'PREVIEW • 3/4')]:
    d.text((x,18),label,font=font,fill=(218,195,237))
d.text((42,905),'SABRINA SPELLMAN  /  companion mesh concept',font=bold,fill=(243,231,242))
d.text((44,956),'Procedural segmented GLB mesh. Not a photorealistic render.',font=font,fill=(170,154,170))
path=ROOT/'SABRINA_CHARACTER_PREVIEW.png'
out.save(path)
print(path)
