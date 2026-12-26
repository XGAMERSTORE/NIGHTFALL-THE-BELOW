"""Offline, game-authentic 3D mesh lineup. Not a screenshot from Unreal Engine."""
from pathlib import Path
import cv2,numpy as np,trimesh
from PIL import Image,ImageDraw,ImageFont
R=Path(__file__).resolve().parents[1]
SRC=R/'SourceArt'/'VehicleModels'
OUT=R/'VEHICLE_DEFENSE_PREVIEW.png'
SETS=[
('WRAITH / BUGGY',[('Buggy_Body',(0,0,0))]),
('TITAN / TRANSPORT',[('ArmoredTruck_Body',(0,0,0))]),
('RAVEN / HELICOPTER',[('Helicopter_Body',(0,0,0)),('Helicopter_Rotor',(0,0,2.36))]),
('AUTOMATIC TURRET',[('Turret_Base',(0,0,0)),('Turret_Head',(0,0,.74))]),
('ARMORED BARRICADE',[('Barricade_Body',(0,0,0))])]
W,H=1800,1150
img=np.empty((H,W,3),dtype=np.uint8)
img[:]=[13,17,21]
for i,(label,models) in enumerate(SETS):
 row,col=divmod(i,3);x0=27+col*589;y0=129+row*492
 w,h=559,467
 tile=np.zeros((h,w,3),dtype=np.uint8)
 yy,xx=np.ogrid[:h,:w]
 glow=np.exp(-(((xx-w*.51)/(w*.62))**2+((yy-h*.40)/(h*.50))**2))
 tile[:,:,0]=np.asarray(25+16*glow,dtype=np.uint8)
 tile[:,:,1]=np.asarray(25+21*glow,dtype=np.uint8)
 tile[:,:,2]=np.asarray(20+19*glow,dtype=np.uint8)
 img[y0:y0+h,x0:x0+w]=tile
 meshes=[]
 off=0
 vertices=[];faces=[];colors=[]
 for name,location in models:
  m=trimesh.load(SRC/('SM_'+name+'.glb'),force='mesh')
  gv=np.asarray(m.vertices,dtype=np.float32)
  v=np.column_stack((gv[:,2],-gv[:,0],gv[:,1]))+np.asarray(location)
  f=np.asarray(m.faces,dtype=np.int32)
  c=np.asarray(m.visual.vertex_colors,dtype=np.uint8)[:,:3][:,::-1]
  vertices.append(v);faces.append(f+off);colors.append(c);off+=len(v)
 v=np.concatenate(vertices);f=np.concatenate(faces);color=np.concatenate(colors)
 eye=np.array([4.2,-6.6,4.2]);eye/=np.linalg.norm(eye)
 forward=-eye
 right=np.cross(forward,[0,0,1]);right/=np.linalg.norm(right)
 up=np.cross(right,forward);up/=np.linalg.norm(up)
 s=np.column_stack((v@right,-v@up))
 e=s.max(axis=0)-s.min(axis=0)
 scale=min((w-80)/max(e[0],.01),(h-125)/max(e[1],.01))
 center=(s.min(axis=0)+s.max(axis=0))/2
 xy=((s-center)*scale + np.array([x0+w*.51,y0+h*.55])).astype(np.int32)
 d=(v@eye)[f].mean(axis=1)
 order=np.argsort(d)
 vv=v[f]
 n=np.cross(vv[:,1]-vv[:,0],vv[:,2]-vv[:,0]);n/=np.maximum(np.linalg.norm(n,axis=1,keepdims=True),1e-6)
 key=np.array([.6,-.25,1.0]);key/=np.linalg.norm(key)
 shade=np.clip(.78+np.maximum(0,n@key)*.57+np.maximum(0,n@np.array([-.2,.8,.3]))*.16,.26,1.48)
 tri=np.clip(color[f].mean(axis=1)*shade[:,None],0,255).astype(np.uint8)
 for idx in order:
  cv2.fillConvexPoly(img,xy[f[idx]],tuple(map(int,tri[idx])),lineType=cv2.LINE_8)
 cv2.rectangle(img,(x0,y0),(x0+w-1,y0+h-1),(51,67,66),1)
 cv2.line(img,(x0+65,y0+h-50),(x0+w-65,y0+h-50),(55,79,77),1)
# 6th panel for the controls summary
x0=27+2*589;y0=129+492;w,h=559,467
cv2.rectangle(img,(x0,y0),(x0+w-1,y0+h-1),(51,67,66),1)
pil=Image.fromarray(cv2.cvtColor(img,cv2.COLOR_BGR2RGB));d=ImageDraw.Draw(pil)
fontroot='/usr/share/fonts/truetype/dejavu/DejaVuSans'
def font(n,b=False):return ImageFont.truetype(fontroot+('-Bold.ttf' if b else '.ttf'),n)
d.text((W/2,34),'DEAD ZONE / ORIGIN',font=font(52,True),fill='#e6efeb',anchor='mt')
d.text((W/2,99),'V E H I C L E S   +   D E F E N S E   /   3 D   M O D E L S',font=font(15),fill='#8ca9a5',anchor='mm')
for i,(name,_) in enumerate(SETS):
 row,col=divmod(i,3);x0=27+col*589;y0=129+row*492
 d.text((x0+559/2,y0+18),name,font=font(18,True),fill='#dbece8',anchor='mt')
 d.text((x0+559/2,y0+427),'ORIGINAL 3D GAME MODEL',font=font(12),fill='#88aaa6',anchor='mt')
x0=27+2*589;y0=129+492
for j,line in enumerate(['DRIVE / FLY / DEFEND','X  ENTER / EXIT','Q  WINGSUIT GLIDE','T  AUTO TURRET','B  BARRICADE','SPACE / CTRL  HELICOPTER ALTITUDE']):
 d.text((x0+20,y0+55+j*49),line,font=font(16 if j else 24,j==0),fill='#dbebe8' if j==0 else '#9fccc3')
d.text((W/2,H-26),'Visual preview generated from included GLB polygons | Not an Unreal Engine screenshot',font=font(14),fill='#8ca5a3',anchor='mm')
pil.save(OUT)
print(OUT)
