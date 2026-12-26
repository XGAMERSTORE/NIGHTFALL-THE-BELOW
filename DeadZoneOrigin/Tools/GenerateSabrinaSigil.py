"""Hand-authored parametric original 3D magic rune with 3 concentric rings and star."""
from pathlib import Path
import numpy as np,math,trimesh
ROOT=Path(__file__).resolve().parents[1]
out=ROOT/'SourceArt'/'SabrinaModels'/'SM_WitchSigil.glb'
components=[]
def line(a,b,r=.008,color=(121,82,255,255)):
    a=np.array(a);b=np.array(b);length=np.linalg.norm(b-a)
    if length<1e-6:return
    m=trimesh.creation.cylinder(radius=r,height=length,sections=8)
    m.apply_transform(trimesh.geometry.align_vectors([0,0,1],b-a));m.apply_translation((a+b)/2)
    m.visual.vertex_colors=np.repeat(np.array([color],dtype=np.uint8),len(m.vertices),axis=0)
    components.append(m)
for radius in [0.33,.41,.48]:
    for k in range(96):
        a=k*2*math.pi/96;b=(k+1)*2*math.pi/96
        line((radius*math.cos(a),radius*math.sin(a),0),(radius*math.cos(b),radius*math.sin(b),0),.005)
for k in range(5):
    a=(k*2)%5*2*math.pi/5+math.pi/2;b=((k*2+2)%5)*2*math.pi/5+math.pi/2
    line((.30*math.cos(a),.30*math.sin(a),0),(.30*math.cos(b),.30*math.sin(b),0),.008,(180,121,255,255))
for k in range(18):
    a=k*2*math.pi/18
    for r1,r2 in [(0.36,0.388),(0.38,0.395)]:
        line((r1*math.cos(a),r1*math.sin(a),0),(r2*math.cos(a+.06),r2*math.sin(a+.06),0),.004,(155,190,255,255))
trimesh.util.concatenate(components).export(out,file_type='glb')
print(out)
