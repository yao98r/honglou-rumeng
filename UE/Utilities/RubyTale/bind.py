"""Compile human-written narrative beats and attest each quotation to a chapter + span.
No LLM required at runtime. Numeric offsets in the source are Unicode scalar indices.
"""
from pathlib import Path
from collections import Counter,defaultdict
import json,sys,hashlib,csv,shutil,re,argparse
from players import PROFILES,ROSTER
here=Path(__file__).resolve().parent
game=here.parents[1]
data=game/'Content/Honglou/Data'
work=game.parent
def read(path):return json.loads(path.read_text(encoding='utf-8-sig'))
def pack(x):return json.dumps(x,ensure_ascii=False,separators=(',',':'))
def u16(s):return len(s.encode('utf-16-le'))//2
def wt(path,obj,pretty=False):
 path.parent.mkdir(exist_ok=True,parents=True)
 path.write_text(json.dumps(obj,ensure_ascii=False,indent=2) if pretty else pack(obj),encoding='utf-8')
def table(path,rows):
 path.parent.mkdir(exist_ok=True,parents=True)
 with path.open('w',newline='',encoding='utf-8-sig')as file:csv.writer(file).writerows(rows)
def compile_tales(folder,partial=False,emit=False,report=None):
 import unicodedata
 book=read(data/'literature.json')['chapters']
 garden=read(data/'garden.json')
 places=garden['places']+garden['rooms']
 keys=list(read(data/'Concordance.json')['places'])
 assert len(places)==len(keys)==3348 and keys[0]=='地/大觀園' and keys[len(garden['places'])].startswith('房/')
 assert len(ROSTER)==len(set(ROSTER))==17 and not set(ROSTER)&{'賈母','賈政','劉姥姥'}
 tracks=[[]for _ in range(18)]
 scenes=[];parts=[];chosen=[];errors=[];maxfield=Counter();seen=set();quotes=set()
 stats=Counter();appears=defaultdict(set);shared=Counter();byline=[]
 allfiles=sorted(folder.glob('part?/[0-9][0-9][0-9].json'))
 if not allfiles:allfiles=sorted(folder.glob('[0-9][0-9][0-9].json'))
 def demand(cond,msg):
  if not cond:raise ValueError(msg)
 def field(o,k,n,empty=False):
  v=o[k]
  demand(isinstance(v,str) and (v.strip() or empty),f'{k}: empty')
  demand(not any(ord(ch)<32 and ch not in '\n\r' for ch in v),f'{k}: control characters')
  maxfield[k]=max(maxfield[k],u16(v))
  demand(len(v)<=n,f'{k}: exceeds {n} ({len(v)})')
  return v
 stagepaths=sorted(folder.glob('part?/Stage.json')) or list(folder.glob('Stage.json'))
 stage={};portfolio=[]
 names=['']+ROSTER+['賈母','賈政','劉姥姥','王夫人','薛姨媽','賈璉','甄士隱','賈雨村','癩頭和尚','跛足道人','紫鵑','鴛鴦','警幻仙姑','英蓮（幼時）']
 for file in stagepaths:
  for ch,entries in read(file).items():
   demand(ch not in stage,'duplicate stage '+ch);stage[ch]=entries
 if not partial:demand(sorted(stage)==[f'{i:03d}'for i in range(1,121)],'Stage coverage')
 for file in allfiles:
  n=int(file.stem);j=0
  try:
   d=read(file)
   demand(n==d['n'] and 1<=n<=120 and n not in chosen,'wrong chapter')
   raw=book[n-1];body=raw['body'];last=-1;first=len(scenes)
   chosen.append(n)
   lead=field(d,'lead',115)
   demand(len(d['beats'])>=3,'chapter should have at least three beats')
   staging=stage.get(file.stem,[])
   demand((partial and not staging) or len(staging)==len(d['beats']),'Stage count mismatch')
   for j,b in enumerate(d['beats'],1):
    s=b['site']
    demand(type(s)==int and 0<=s<len(places),'bad site')
    q=field(b,'quote',96)
    demand('□' not in q,'quote contains placeholder')
    a=b.get('start',body.find(q))
    demand(type(a)==int and a>=0 and body[a:a+len(q)]==q,'quote fails exact match')
    demand(body.count(q)==1 or 'start' in b,'repeated quote needs start index')
    demand(a>last,'narrative out of sequence')
    last=a;end=a+len(q)
    k=f'回/{n:03d}/{a:05d}'
    demand(k not in seen,'scene key repeats')
    seen.add(k);quotes.add((n,a,end))
    roles=[];slot=len(scenes);tracks[0].append(slot)
    for rr in b['roles']:
     who=rr['who']
     demand(who in ROSTER, 'role disallowed '+who)
     id=ROSTER.index(who)+1
     demand(all(e['id']!=id for e in roles),'duplicate role')
     appears[who].add(n)
     tracks[id].append(slot)
     roles.append(dict(id=id,want=field(rr,'want',100),act=field(rr,'act',24),voice=field(rr,'voice',120)))
    cue=field(b,'cue',24,bool(roles))
    limits=field(b,'limit',170,True)if 'limit'in b else ''
    if not roles:stats['narration']+=1
    if limits:stats['borrowed']+=1
    if len(roles)>1:stats['multiple']+=1
    stats['viewpoints']+=len(roles);stats['quoted_scalars']+=len(q)
    shared[len(roles)]+=1
    mark=dict(key=k,n=n,ordinal=j,site=s,location=keys[s],title=field(b,'title',18),
        setup=field(b,'setup',135),quote=q,speaker=field(b,'speaker',32),after=field(b,'after',135),
        cue=cue,roles=roles,limit=limits,begin=a,end=end,offset=u16(body[:a]),units=u16(q))
    if staging:
     t=staging[j-1];demand(t['title']==mark['title'],'Stage title')
     for item,hi in dict(hour=3,climate=4,light=3,mood=7,feature=10).items():
      v=t[item];demand(type(v)==int and 0<=v<=hi,item);mark[item]=v
     cast=t['present']
     demand(type(cast)==list and len(cast)==len(set(cast))<=4 and all(type(w)==int and 1<=w<=31 for w in cast),'Stage faces')
     mark['present']=cast;mark['note']=field(t,'note',46,True)
     if not cast:stats['landscape']+=1
     stats['stage']+=1;stats['playersOnCamera']+=len(cast)
     portfolio.append([n,j,k,mark['title'],places[s]['name'],'、'.join(names[w]for w in cast),
       ['清晨','晴晝','斜陽','月夜'][t['hour']],['春和','荷夏','秋色','冬雪','聽雨'][t['climate']],
       ['時令皆推定','時辰有據','時令或天候有據','時辰與天候有據'][t['light']],
       ['平和','喜悅','含愁','警醒','沉思','禮敬','別離','夢幻'][t['mood']],
       ['','詩書信札','花木','信物','杯盞','燈月','水畔','雪','藥','衣線','琴樂'][t['feature']],t['note']])
    scenes.append(mark)
    byline.append([n,j,k,b['title'],keys[s],places[s]['name'],a,end,q,b['speaker'],limits,'、'.join(r['who'] for r in b['roles']),cue or roles[0]['act']])
   parts.append(dict(n=n,first=first,count=len(scenes)-first,title=raw['title'],lead=lead))
  except Exception as e:
   errors.append(f'{n:03d} scene {j}: {e}')
 counts={name:len(tracks[i])for i,name in enumerate(['章回']+ROSTER)}
 if not partial:
  if chosen!=list(range(1,121)):errors.append('Missing chapters '+repr(sorted(set(range(1,121))-set(chosen))))
  if min(counts.values())<=0:errors.append('No scenes for at least one player')
 art=[dict(id=i,name=v[1],byname=v[2],ink=v[3],token=v[4],invitation=v[5],key='人物/'+v[1])for i,v in enumerate(PROFILES,1)]
 if len(set(s['key']for s in art))!=17:raise ValueError('Cast indexing failure')
 out=dict(version=1,full=(not errors and len(chosen)==120),cast=art,chapters=parts,beats=scenes,tracks=tracks)
 reportdata=dict(chapters=len(parts),scenes=len(scenes),places=len({b['site']for b in scenes}),stats=stats,roleCounts=counts,
    roleChapters={w:sorted(appears[w]) for w in ROSTER},sceneSize=shared,maxUTF16=maxfield,
    sha256=hashlib.sha256(pack(out).encode()).hexdigest(),errors=errors)
 if report:
  wt(report/'verification.json',reportdata,True)
  table(report/'逐場書證.csv',[['回','場','識別碼','小題','場址識別碼','名稱','起點','結尾不含','程甲本原句','引文歸屬','借景說明','可選角色','章回動作']]+byline)
  table(report/'逐場調度.csv',[['回','場','識別碼','小題','場址','在場人物','時辰','時令天候','光景推定','情緒','意象','場記']]+portfolio)
  table(report/'情榜.csv',[['人物','雅號或身分','信物','可扮演場數','回次']]+[[w,k,o,len(tracks[i]),'、'.join(map(str,sorted(appears[w])))] for i,w,k,c,o,s in PROFILES for i in [int(i)]])
 print(len(parts),'chapters',len(scenes),'beats',len(appears),'players',stats['viewpoints'],'perspective scripts',reportdata['places'],'locations')
 if errors:
  print(*errors[:30],sep='\n')
  raise SystemExit(2)
 if emit:
  wt(data/'RedThreads.json',out)
  if out['full'] and folder!=here/'Source':
   for file in allfiles:
    (here/'Source').mkdir(exist_ok=True)
    shutil.copyfile(file,here/'Source'/file.name)
   wt(here/'Source'/'Stage.json',stage,True)
 return out,reportdata
if __name__=='__main__':
 parser=argparse.ArgumentParser()
 parser.add_argument('--partial',action='store_true',help='For editor runs only. Shipping builds reject an incomplete script.')
 parser.add_argument('--write',action='store_true')
 parser.add_argument('--src',type=Path,default=here/'Source')
 parser.add_argument('--qa',type=Path,default=game/'Saved/RubyTale')
 a=parser.parse_args()
 compile_tales(a.src,a.partial,a.write,a.qa)

