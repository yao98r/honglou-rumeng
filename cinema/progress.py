"""Read only. Progress is based on published media and matching certificates, never queued work."""
from castbook import *
from continuity import *
from collections import Counter
get=lambda p:json.loads(p.read_text(encoding='utf8'))
clips=[];done=Counter();known=Counter()
def match(path,length):return path.is_file() and path.stat().st_size==length
for b,i in orders():
 name=reel(b,i)
 known[b['n']]+=1
 p=ROOT/'reports'/(name+'.json')
 if p.is_file():
  j=get(p)
  if match(MOV/name,j['bytes']):clips.append(j);done[b['n']]+=1
casts=[];takes=[]
for path in (ROOT/'certificates').glob('*/*.json'):
 r=get(path);k=r['unit']
 if k.startswith('P'):
  f=(MOV/'Cast' if int(k[1:])<18 else ROOT/'out'/'Screen')/(k+'.mp4')
  if match(f,r['bytes']):casts.append(r)
 elif match(take(k),r['bytes']):takes.append(r)
scenery=sum(f.stat().st_size>8192 and not f.stem.endswith('.tmp')for f in SHOTS.glob('*.mp4'))
print('檢視',len(casts),'／127，劇情人物鏡頭',len(takes),'／2388，共',sum(x['frames'] for x in takes),'格，外景及內景',scenery,'／1334')
print('影片',len(clips),'／2784，主線',sum('-'not in j['key'] for j in clips),'心語',sum('-'in j['key']for j in clips),'共',round(sum(j['duration']for j in clips)/60,2),'分',round(sum(j['bytes'] for j in clips)/1e9,3),'GB，集數',sum(known[k]==done[k]for k in known))
print('抽檢程序已完整解碼',len(list((ROOT/'inspection').glob('*/*.json'))),'段次，含定妝試鏡。')
