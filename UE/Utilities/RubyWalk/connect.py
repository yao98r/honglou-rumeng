from collections import defaultdict
from scipy.sparse import coo_matrix
from scipy.sparse.csgraph import connected_components
import time,numpy as np
X0,Z0,W,H,RES,BASE_H,STEP,NODEBLOCK=-736,-672,5888,5760,4,512,25,64

def grid(x,z):return int((x-X0)*RES),int((z-Z0)*RES)
def labels_for_graph(field):
 # Retain precise physics heights in fields. Two non-zero cells sharing an
 # edge may be merged exactly when they also have the same surface and no
 # forbidden step occurs inside their rectangle. Encoded cliffs keep bit 16.
 # Every forbidden edge is bracketed on BOTH sides. All other heights can
 # vary along a single rectangle, e.g. on a meadow or a ramp.
 m=field.astype(np.int32)
 lab=m&0xf000
 heights=m&4095
 for a,b in [((slice(0,-1),slice(None)),(slice(1,None),slice(None))),
             ((slice(None),slice(0,-1)),(slice(None),slice(1,None)))]:
  steep=(np.abs(heights[a]-heights[b])>STEP)&(m[a]!=0)&(m[b]!=0)
  for s in (a,b):
   v=lab[s];v[steep]=m[s][steep]|65536
 return lab
def usable(a,b):
 return (a&b&65536)==0 or abs((a&4095)-(b&4095))<=STEP
def graph(fields,garden):
 rects=[];arcs=[];t=time.time()
 bybin=defaultdict(list)
 nx=W//NODEBLOCK
 for level,field in enumerate(fields):
  previous={};bands=[]
  startlevel=len(rects)
  compressed=labels_for_graph(field)
  for z,row in enumerate(compressed):
   if level and not row.any():previous={};bands=[];continue
   cuts=np.nonzero(row[1:]!=row[:-1])[0]+1
   # Spans cross the bin boundary only along edges; a fast spatial lookup uses a 16 m hash
   xb=np.unique(np.concatenate((cuts,np.arange(0,W+NODEBLOCK,NODEBLOCK))))
   flags=row[xb[:-1]].tolist()
   xx=xb.tolist()
   curr={};used=[]
   k=0;left=-1;carry=(z%NODEBLOCK)!=0
   for j,v in enumerate(flags):
    if not v:left=-1;continue
    x=xx[j];x2=xx[j+1];key=(x,x2,v)
    if carry and key in previous:
     idx=previous[key]
     rects[idx][3]=z+1
    else:
     idx=len(rects)
     rects.append([x,z,x2,z+1,v,level])
     bybin[level,x//NODEBLOCK,z//NODEBLOCK].append(idx)
     # Vertical adjacencies against the previous scan line.
     while k<len(bands) and bands[k][1]<=x:k+=1
     j2=k
     while j2<len(bands) and bands[j2][0]<x2:
      oldleft,oldright,oid,oval=bands[j2]
      if usable(v,oval):arcs.append((oid,idx))
      j2+=1
    if left>=0 and usable(v,last):
     # Add this link once (when the newer span starts).
     if rects[idx][1]==z or rects[left][1]==z:arcs.append((left,idx))
    curr[key]=idx;used.append((x,x2,idx,v))
    left=idx;last=v
   previous=curr;bands=used
  print('Level',level,'areas',len(rects)-startlevel,'total edges',len(arcs),flush=True)
 def locate(ix,iz,lv=0):
  for n in bybin.get((lv,ix//NODEBLOCK,iz//NODEBLOCK),()):
   a,b,c,d,_,_=rects[n]
   if a<=ix<c and b<=iz<d:return n
  return -1
 misses=[]
 for gate in garden['gates']:
  ix,iz=grid(gate['x'],gate['z'])
  common=[]
  for j in range(iz-2,iz+3):
   for i in range(ix-2,ix+3):
    a=locate(i,j,0);b=locate(i,j,1)
    if min(a,b)>=0 and abs(int(fields[0][j,i]&4095)-int(fields[1][j,i]&4095))<=STEP:
     common.append((a,b))
  if not common:
   misses.append(gate['name'])
  else:arcs+=list(set(common))
 if misses:raise ValueError(('missing transitions',misses))
 print('rectangles %.2fs'%(time.time()-t),flush=True)
 rc=np.asarray(rects,dtype='<i4')
 for lv in range(2):
  sel=rc[:,5]==lv
  rc[sel,4]=fields[lv][rc[sel,1],rc[sel,0]]
 edges=np.asarray(arcs,dtype='<i4')
 conn=coo_matrix((np.ones(len(arcs),dtype='B'),(edges[:,0],edges[:,1])),shape=(len(rc),len(rc))).tocsr()
 ncomp,comp=connected_components(conn,directed=False,return_labels=True)
 sizes=np.bincount(comp,weights=(rc[:,2]-rc[:,0])*(rc[:,3]-rc[:,1]))
 main=int(sizes.argmax())
 print('Islands',ncomp,'largest areas m²',[int(t/RES**2)for t in sorted(sizes,reverse=True)[:11]],flush=True)
 garden['grid']=[X0,Z0,W,H,RES,BASE_H,STEP,NODEBLOCK]
 return rc,edges,locate,comp,main
