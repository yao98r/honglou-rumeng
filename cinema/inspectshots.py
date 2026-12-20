from castbook import *
import sys,cv2,numpy as np,json
cv2.setNumThreads(1)
def sheet(shots,folder=SHOTS,col=3,rows=40,frame=93,ww=288,name='flagged'):
 pages=(len(shots)+rows-1)//rows
 hh=ww*9//16
 for page in range(pages):
  sl=shots[page*rows:(page+1)*rows]
  canvas=np.zeros((((len(sl)+col-1)//col)*(hh+20),ww*col,3),'uint8')
  for j,k in enumerate(sl):
   x=(j%col)*ww;y=j//col*(hh+20)
   v=cv2.VideoCapture(str(folder/(k+'.mp4')))
   v.set(cv2.CAP_PROP_POS_FRAMES,frame)
   ok,a=v.read();v.release()
   if ok:canvas[y:y+hh,x:x+ww]=cv2.resize(a,(ww,hh),interpolation=cv2.INTER_AREA)
   cv2.putText(canvas,k,(x+8,y+hh+16),0,.48,(218,211,150),1,cv2.LINE_AA)
  cv2.imwrite(str(ROOT/'qa'/f'{name}-{page}.jpg'),canvas,[cv2.IMWRITE_JPEG_QUALITY,92])
if __name__=='__main__':
 get=lambda p:json.loads(p.read_text(encoding='utf-8'))
 shots=[]
 for fn in sys.argv[1:]:
  for v in get(ROOT/'qa'/f'footage-{fn}.json'):
   if 'problem'in v:shots.append(v['id'])
 sheet(shots)

