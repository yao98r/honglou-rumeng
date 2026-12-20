"""Production decisions shared by caption generation, edit and validation. Time in frames or sample ticks."""
from castbook import *
from plateset import display
from prosody import alignment
from collections import Counter
import re
from functools import lru_cache
BOOK=ROOT/'speech/reading.json'
TICKS=24000//FPS
# Near-equal eye pauses belong to the spoken line. Gaps between editorial sections depend on the beat.
PLAYERS=(ROOT/'cast.lock.json')
@lru_cache(None)
def bible():return json.loads(PLAYERS.read_text(encoding='utf8'))['voices']
@lru_cache(None)
def input_words():return json.loads(BOOK.read_text(encoding='utf8'))
def key(b):return f"{b['n']:03}-{b['ordinal']:02}"
def file(k):return AUDIO/('C'+k[:3]if not k.startswith('P')else'Cast')/(k+'.wav')
def data(k):return json.loads(file(k).with_suffix('.json').read_text(encoding='utf8'))
def one(b,i=0):
 stem=key(b)
 if i:return [stem+f'-P{i:02}']
 return [stem+'-N',stem+'-Q',stem+'-F']
def take(k):return ROOT/'takes'/('C'+k[:3])/(k+'.mp4')
def has_actor(m):return m['actor']not in (0,76)
def labels(b,k):
 tail=k.split('-')[-1]
 if tail=='Q':
  n=b['speaker']
  if n=='原文':return '程甲本'
  return {'賈寶玉（鳳姐轉述）':'鳳姐轉述','真真國女子（薛寶琴誦）':'薛寶琴誦','秦可卿（鳳姐所見）':'夢中可卿','史家探病回來的人':'史家來人','平兒、周瑞家的':'平兒等'}.get(n,n)
 if tail in ('N','F'):return '說書人'
 i=player(int(tail[1:]),b)
 return display(i)+'　心語'
def divisions(s):
 # Dynamic programming over scalar (not UTF-16) indices, favouring Chinese punctuation
 # and short, whole sense-groups. Units do not cross quotation marks or ruby markers.
 n=len(s)
 last={0:(0.,-1)}
 soft='，、；：—,：:　 '
 hard='。！？!?…；\n'
 left='「『《〈【（［“‘'
 right='」』》〉】）］”’'
 starters='一二三四五六七八九十百千萬個只每更再轉的也要是說儘將且就可剛想想多待越這那你他她我似把不時被與或豈問'
 ends='裡裏間來去時得後前著着是到上過中外裡哩罷子了呀兒們呢麼麼也情聲然會多下道曰所人'
 for j in range(1,n+1):
  choices=[]
  for x in range(max(0,j-21),j):
   if x not in last:continue
   part=s[x:j];next=s[j]if j<n else''
   cost=.057*(len(part)-14.)**2+7.1
   if len(part)<5 and n>=8:cost+=(5-len(part))*6
   if j<n:
    if next in soft+hard+right:cost+=125
    if part[-1] in left:cost+=140
    if part[-1] in hard+right:cost-=5.8
    elif part[-1] in soft:cost-=4.25
    else:
     cost+=4.
     if next in starters:cost-=1.3
     if part[-1]in ends:cost-=1.3
     if part[-1]in '很在把就將正要每一二兩三四五六七八九十百個是我你他已卻且也才和從':cost+=3.2
     if (part[-1]+next) in ('黛玉','寶玉','寶釵','哥哥','姑娘','姐姐','太太','奶奶','姥姥','鳳姐','老太','大觀','湘雲','賈母','賈政','賈璉','探春','襲人','晴雯','妙玉','妹妹','兄弟','知道','心裡','這個','一個','說道','未必','如何','只得','劉老','平兒','二爺','母親','姊妹'):cost+=12
   if '\n'in part[:-1] and len(s)>21:cost+=22.
   choices.append((last[x][0]+cost,x))
  last[j]=min(choices)
 result=[]
 while n:
  x=last[n][1]
  result.insert(0,(x,n));n=x
 return result
def captions(m,shift,until,speaker):
 raw=m['line']
 spoken=m['spoken'];ph=m['ph']
 timeline=m['timeline']
 align=alignment(spoken,ph)
 assert align
 groups=divisions(raw)
 def fmt(v):return round(v,3)
 marks=[max(0,shift/24.-.12)]
 order=[(pos,timeline[1+match.start()])for pos,match in sorted(align.items())]
 def isHan(c):return c.isalpha()or ord(c)>0xffff
 cnt=sum(isHan(c)for c in raw)
 for x,y in groups[1:]:
  k=sum(isHan(c)for c in raw[:x])
  if abs(cnt-len(order))<=raw.count('兒')+1:
   k-=sum(raw[:x].count(a+'兒') for a in ('這','那','自個','一會','一點'))if len(order)<cnt else 0
   at=min(len(order)-1,k)
   # Some Mandarin 儿 endings take two characters but only one syllable.
   bias=sum(1 for (j,t),(r,u)in zip(order,order[1:])if r<=x and r-j>1 and spoken[j+1]=='儿')
   if bias:at=max(0,min(len(order)-1,sum(isHan(c)for c in raw[:x])-bias))
  else:at=round(k*(len(order)-1)/max(1,cnt-1))
  onset=order[min(at,len(order)-1)][1]-.06
  marks.append(shift/24.+onset)
 marks.append(min(until/24.-.03,shift/24.+m['duration']+.14))
 # Constrain pathological micro-slices to a readable duration without losing syllable alignment.
 pad=min(1.16,(marks[-1]-marks[0])/len(groups)*.88)
 for i in range(1,len(marks)-1):marks[i]=min(max(marks[i],marks[i-1]+pad),marks[-1]-pad*(len(groups)-i))
 rows=[]
 for j,(x,y)in enumerate(groups):
  line=raw[x:y].replace('\r','').replace('\n','　').strip()
  if not line:continue
  rows.append([fmt(marks[j]),fmt(marks[j+1]),speaker,line])
 return rows
def edit(b,i,strict=True):
 C=[];slices=[];elapsed=0;vf=0
 for k in one(b,i):
  m=data(k)
  v=bible()[m['actor']]
  entry=input_words()[k]
  assert v['hash']==m['voice'] and v['name']==m['name']and entry[0]==m['actor'] and m['line']==entry[1],k
  if strict:assert entry[3]==m['ph'],k+' pronunciation needs fresh take'
  opening=7 if i else 9 if k.endswith('N')else 5
  closing=9 if i or k.endswith('F')else 5
  pad=math.ceil(m['duration']*FPS)
  span=opening+pad+closing
  start=elapsed+opening
  if has_actor(m):vf+=1
  words=captions(m,start,elapsed+span,labels(b,k))
  assert not C or C[-1][1]<=words[0][0],(k,'caption overlap')
  C+=words
  slices.append(dict(k=k,s=start,m=m,span=span,open=opening,close=closing))
  elapsed+=span
 assert vf<=1
 return C,slices,elapsed
def orders():
 for b in BEATS:
  yield b,0
  for a in b['roles']:yield b,a['id']
def table(partial=False):
 j={};info={};reports=Counter();duration=0.;smallest=999.;biggest=0;bad=[]
 for b,i in orders():
  if partial and not all(file(k).with_suffix('.json').exists()for k in one(b,i)):continue
  cues,cuts,frames=edit(b,i,not partial)
  name=reel(b,i);j[name]=cues
  info[name]=dict(frames=frames,keys=[c['k']for c in cuts],actors=[c['m']['actor']for c in cuts],start=[c['s']for c in cuts])
  duration+=frames/FPS
  smallest=min(smallest,min(u-l for l,u,n,c in cues))
  biggest=max(biggest,max(len(c)for l,u,n,c in cues))
  for l,u,n,c in cues:
   if any(c.startswith(k) for k in '。！？！，」』，、；：…') or u-l<.68:bad.append([name,l,u,n,c])
  reports.update(slices=len(cues),lines=len(cuts),quotes=int(i==0),replies=int(i>0),actor_frames=sum(v['span']for v in cuts if has_actor(v['m'])))
 if not partial:
  assert len(j)==2784 and reports['quotes']==1215 and reports['replies']==1569
 assert biggest<=21
 save(ROOT/'qa/subtitles.json',bad)
 save(ROOT/'edits.json',info,None)
 save(SRC/'Reels.json',j,None)
 print('EDIT',len(j),round(duration/3600,3),'hours',round(smallest,3),biggest,len(bad),reports)
if __name__=='__main__':
 import sys
 table('--partial'in sys.argv)

