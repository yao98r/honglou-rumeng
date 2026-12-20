from acting import *
import cv2,sys
def review(key):
 w,m=rec(key)
 c=get(ROOT/'certificates'/key[:3]/(key+'.json'))
 ref=ROOT/'takes'/('C'+key[:3])/(key+'.mp4')
 if key[0]=='P':
  ref=(MOV/'Cast'if c['character']<=17 else ROOT/'out/Screen')/(key+'.mp4')
 video=cv2.VideoCapture(str(ref));rate=c['rate']
 a=animate(m,w,c['frames'],c['rate'],0,0,c['head'],key[0]=='P')
 g=a[:,3]
 frames=[0]
 for j in range(1,5):
  k=int((j-1)*len(g)/4)
  frames+=[int(np.argmax(g[k:k+len(g)//4]))+k]
 print(key,'open',round(g.mean(),5),round(g.max(),5),frames,flush=True)
 samples=[]
 for j in frames:
  video.set(cv2.CAP_PROP_POS_FRAMES,j);ok,x=video.read();assert ok
  x=cv2.resize(x,(384,512),interpolation=cv2.INTER_AREA)
  samples.append(x[255:393,91:293])
 video.release()
 return np.concatenate(samples,axis=1)
if __name__=='__main__':
 cv2.imwrite(str(ROOT/'qa/lip.jpg'),np.concatenate([review(k)for k in sys.argv[1:]],axis=0))

