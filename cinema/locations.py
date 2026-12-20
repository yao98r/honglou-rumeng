"""Choose lenses and rooms using the registered building, floor and lines in the novel."""
from castbook import *
import numpy as np,collections,re
g=json.loads((SRC/'garden.json').read_text(encoding='utf8'))
info=json.loads((SRC/'literature.json').read_text(encoding='utf8'))['roominfo']
p=g['places'];rooms=g['rooms'];places=p+rooms
assert len(p)==1292
indoor={'居','室','浴','廳','堂','書房','宮','殿','齋','樓','亭','榭','庵','寺觀','房','院','衙','舖','酒樓','司','店','鋪','堂屋','軒','館','閣'}
def rank(b):
 sid=b['site'];a=places[sid]
 if sid>=len(p):return [sid]
 ks=[(j,rm)for j,rm in enumerate(rooms)if rm['building']==a['name']or info[j][1]==sid or rm['name']==a['name']]
 if not ks:return []
 content=' '.join([b[x]for x in ('title','setup','quote','after','note')])
 room=[]
 for j,r in ks:
  score=0;tag=info[j]
  if tag[1]==sid:score+=3
  if r['building']==a['name']:score+=5
  if r['name']==a['name']:score+=21
  if r['name'] in content:score+=41
  if r['level']!=a['level']:score-=6
  if any(t in r['name']for t in ['廳','堂屋','明間','軒','堂','正房','外間']):score+=4.3
  if any(t in r['name']for t in ['臥房','內間','暖閣','裡間','臥','寢','床','病榻','西梢間']):score+= 9.4 if re.search('夜|病|妝|枕|睡|寢|醒|夢|床|衣|帳|臥|被|裡間',content) else -1.41
  if any(t in r['name']for t in ['書','筆','閱','稿','字','讀','畫']):score+=9.3 if re.search('讀|筆|詩|書|看|畫|寫|紙|字|稿|學|賦|題',content)else -.12
  if any(t in r['name']for t in ['席','飯','宴','食']):score+=9.2 if re.search('席|吃|飯|膳|吃酒|喝|碗|盞|筷|酒|飲',content) else -.87
  if any(t in r['name']for t in ['廚','灶','茶房','小廝','庫','倉','雜物','下人']):score-=10.
  if r['style']=='ruin':score-=6
  if r['style']=='屋頂':score-=14
  if score>0:room.append((-score,j+len(p)))
 return [id for s,id in sorted(room)]
shots={}
sets={}
seen=collections.Counter()
for b in BEATS:
 sid=b['site'];place=places[sid]
 q=scenery(b)
 count=seen[q];seen[q]+=1
 code=(sid*1777+b['hour']*173+b['climate']*211)
 locs=rank(b)
 full=b['setup']+b['quote']
 outdoors=(re.search('外頭|走出|跨出|門外|門前|走在|窗外|簷下|廊下|出門|庭前|院外|門口|街上|牆外|院中|路上|院裡|下車',full) or place.get('kind')in {'門','坊','園','林','橋','巷','路','街','徑','岸','湖','山','崖','峰','石'})
 lens=55.+((code%7)-3)
 shots[q]=[q,sid,b['hour'],b['climate'],(code%3-1)*8.5,lens,0,sid]
 options=[]
 if locs and not outdoors:
  for n,r in enumerate(locs[:(2 if count>1 else 1)]):
   room=places[r]
   indoor_cam=(code+count*13+n*29)%2
   tag=f"i{r:04d}-h{b['hour']}-w{b['climate']}-p{indoor_cam}"
   yaw=(21.2 if indoor_cam else -25.6)+((r*5)%11-6)
   if tag not in shots:shots[tag]=[tag,r,b['hour'],b['climate'],yaw,62.+r%5,1,sid]
   options.append(tag)
 sets[b['key']]=dict(cover=q,inside=options,site=sid,room=locs[:3])
def sort(k):
 _,idx,h,w,*_=k
 pos=places[idx]
 return (int(pos['x']//80),int(pos['z']//80),idx,h,w)
first=[b['key'] for b in BEATS[:14]]
priority=list(dict.fromkeys(s for k in first for s in [sets[k]['cover'],*sets[k]['inside']]))
order=[shots[t]for t in priority]+sorted([s for k,s in shots.items() if k not in priority],key=sort)
save(UE/'Utilities/RubyFilm/Lenses.json',dict(shots=order))
save(ROOT/'locations.json',sets)
print(len(sets),len(order),sum(len(q['inside'])>0 for q in sets.values()),len(priority),flush=True)

