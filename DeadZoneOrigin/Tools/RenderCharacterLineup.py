"""Software-render a true preview from original GLB polygons, no Unreal needed.
This is an editorial preview of source geometry, not Unreal screenshot or photoreal output.
"""
from pathlib import Path
import cv2, numpy as np, trimesh
from PIL import Image, ImageDraw, ImageFont, ImageFilter
ROOT=Path(__file__).resolve().parent.parent
SRC=ROOT/'SourceArt'/'CharacterModels'
OUTPUT=ROOT/'CHARACTER_MODELS_PREVIEW.png'
POSES={
'SURVIVOR': [('Survivor','Torso',(0,0,.04)),('Survivor','Head',(0,0,.72)),('Survivor','ArmL',(.01,-.31,.32)),('Survivor','ArmR',(.01,.31,.32)),('Survivor','LegL',(0,-.15,-.10)),('Survivor','LegR',(0,.15,-.10)),('Weapon','Rifle',(.35,.28,.23))],
'INFECTED HUMAN':[('ZombieHuman','Torso',(0,0,.04)),('ZombieHuman','Head',(0,0,.73)),('ZombieHuman','ArmL',(0,-.33,.31)),('ZombieHuman','ArmR',(0,.33,.31)),('ZombieHuman','LegL',(0,-.15,-.10)),('ZombieHuman','LegR',(0,.15,-.10))],
'INFECTED DOG':[('ZombieDog','Torso',(0,0,0)),('ZombieDog','Head',(.56,0,.12)),('ZombieDog','LegFL',(.32,-.17,-.04)),('ZombieDog','LegFR',(.32,.17,-.04)),('ZombieDog','LegBL',(-.32,-.17,-.04)),('ZombieDog','LegBR',(-.32,.17,-.04)),('ZombieDog','Tail',(-.44,0,0))],
'INFECTED DEER':[('ZombieDeer','Torso',(0,0,.18)),('ZombieDeer','Head',(.72,0,.55)),('ZombieDeer','LegFL',(.42,-.19,0)),('ZombieDeer','LegFR',(.42,.19,0)),('ZombieDeer','LegBL',(-.41,-.19,0)),('ZombieDeer','LegBR',(-.41,.19,0)),('ZombieDeer','Tail',(-.61,0,.12))],
'INFECTED CROW':[('ZombieCrow','Torso',(0,0,.10)),('ZombieCrow','Head',(.32,0,.20)),('ZombieCrow','WingL',(0,-.15,.17)),('ZombieCrow','WingR',(0,.15,.17)),('ZombieCrow','LegL',(-.06,-.09,-.04)),('ZombieCrow','LegR',(-.06,.09,-.04))],
'MUTANT COLOSSUS':[('Mutant','Torso',(0,0,.15)),('Mutant','Head',(.18,0,1.19)),('Mutant','ArmL',(.03,-.56,.65)),('Mutant','ArmR',(.03,.56,.65)),('Mutant','LegL',(0,-.30,-.14)),('Mutant','LegR',(0,.30,-.14))],
}
W,H=1728,1180
canvas=np.zeros((H,W,3),dtype=np.uint8)
canvas[:]=[13,18,21] # BGR
# subtle smoky card backgrounds
for i,(label,pose) in enumerate(POSES.items()):
 row,col=divmod(i,3);x0=26+col*570;y0=145+row*493
 w,h=540,467
 layer=np.zeros((h,w,3),np.uint8)
 yy,xx=np.ogrid[:h,:w]
 radial=np.exp(-(((xx-w*.52)/(w*.62))**2 + ((yy-h*.43)/(h*.52))**2))
 layer[:,:,0]=15+22*radial;layer[:,:,1]=18+17*radial;layer[:,:,2]=20+9*radial
 # floor beam, colored accents
 line=np.clip((yy-h*.83)/h,-.5,.25)
 layer[:,:,2]=np.clip(layer[:,:,2].astype(float) + 24*np.exp(-((yy-h*.83)/19)**2),0,255)
 canvas[y0:y0+h,x0:x0+w]=layer
 # full high detail meshes and vertex colors
 vlist=[];flist=[];clist=[];k=0
 for ch,part,off in pose:
  m=trimesh.load(SRC/f'SM_{ch}_{part}.glb',force='mesh')
  # Convert source glTF RH Y-up back to authored UE-style Z-up for this preview.
  gv=np.asarray(m.vertices,dtype=np.float32)
  v=np.column_stack((gv[:,2],-gv[:,0],gv[:,1]))+np.asarray(off,dtype=np.float32)
  f=np.asarray(m.faces,dtype=np.int32)
  c=np.asarray(m.visual.vertex_colors,dtype=np.uint8)[:,:3][:,::-1]
  vlist.append(v);flist.append(f+k);clist.append(c);k+=len(v)
 v=np.concatenate(vlist);f=np.concatenate(flist);color=np.concatenate(clist)
 # Camera is at right-front of character, slightly above; generate orthonormal coordinates
 eye=np.array([4.5,-6.0,2.8]);eye=eye/np.linalg.norm(eye)
 forward=-eye
 right=np.cross(forward,np.array([0.,0.,1.]));right/=np.linalg.norm(right)
 up=np.cross(right,forward);up/=np.linalg.norm(up)
 sx=v@right;sy=v@up
 s=np.column_stack((sx,-sy))
 extrema=s.max(axis=0)-s.min(axis=0)
 scale=min((w-75)/max(extrema[0],.01),(h-105)/max(extrema[1],.01))
 center=(s.max(axis=0)+s.min(axis=0))*.5
 xy=(s-center)*scale + np.array([x0+w*.50,y0+h*.52])
 # Occlusion painter order from furthest to closest, orthographic approximation
 depth=v@eye
 tri_depth=depth[f].mean(axis=1)
 order=np.argsort(tri_depth) # farther (smaller dot) first
 # Diffuse lighting with cool fill and slightly warm key
 verts=v[f];n=np.cross(verts[:,1]-verts[:,0],verts[:,2]-verts[:,0]);n/=np.maximum(np.linalg.norm(n,axis=1,keepdims=True),1e-5)
 key=np.array([.5,-.4,.9]);key/=np.linalg.norm(key)
 facing=np.maximum(0,n@key)
 fill=np.maximum(0,n@np.array([-.1,.9,.3]))
 shade=np.clip(.60+facing*.47+fill*.10,.20,1.28)
 fc=color[f].mean(axis=1).astype(np.float32)*shade[:,None]
 fc=np.clip(fc,0,255).astype(np.uint8)
 xy=np.rint(xy).astype(np.int32)
 # avoid zbuffer artifacts on front and back surfaces by including all triangles
 for idx in order:
  cv2.fillConvexPoly(canvas,xy[f[idx]],(int(fc[idx,0]),int(fc[idx,1]),int(fc[idx,2])),lineType=cv2.LINE_8)
 # highlighted card boundary and baseline
 cv2.rectangle(canvas,(x0,y0),(x0+w-1,y0+h-1),(39,49,53),1)
 cv2.line(canvas,(x0+60,y0+h-55),(x0+w-60,y0+h-55),(42,57,59),1)

img=Image.fromarray(cv2.cvtColor(canvas,cv2.COLOR_BGR2RGB))
d=ImageDraw.Draw(img)
fontroot='/usr/share/fonts/truetype/dejavu/DejaVuSans'
font=lambda sz,bold=False:ImageFont.truetype(fontroot+('-Bold.ttf' if bold else '.ttf'),sz)
d.text((W//2,40),'DEAD ZONE / ORIGIN',font=font(51,True),fill='#e5eeed',anchor='mm',stroke_width=0)
d.text((W//2,94),'S U R V I V O R   V S   I N F E C T E D  —  3 D   C H A R A C T E R   L I N E U P',font=font(15),fill='#89a9a7',anchor='mm')
for i,label in enumerate(POSES):
 row,col=divmod(i,3);x0=26+col*570;y0=145+row*493
 d.text((x0+270,y0+23),label,font=font(20,True),fill='#e3ebe8',anchor='mm')
 d.text((x0+270,y0+434),'IMPROVED GAME MESH',font=font(14),fill='#86a5a7',anchor='mm')
d.text((W//2,H-19),'Rendered from the included GLB geometry • Work in progress • Not an Unreal Engine screenshot',font=font(14),fill='#829a9b',anchor='mm')
img.save(OUTPUT)
print(OUTPUT)
