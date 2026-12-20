"""Text is immutable. Note only context-dependent readings for the storyteller."""
from prosody import alignment
from collections import Counter
def read_as(s,ph):
 a=alignment(s,ph)
 notes={}
 for j,t in a.items():
  c=s[j];l=s[:j];r=s[j+1:];old=t[0];x=old
  if c=='数'and (r.startswith(('来一共','说','她联','到宝钗','了一遍','了进去','自己','起','至尽头'))or l.endswith('屈指一')):x='ㄕㄨ3'
  elif c=='尽'and old=='ㄐ阴3' and not r.startswith(('早','管','可','先','快','量','着')):x='ㄐ阴4'
  elif c=='尽'and l.endswith('陪') and r.startswith('小'):x='ㄐ阴4'
  elif c=='挨'and not r.startswith(('问的','次','着','到她身','到贾赦')):x='ㄞ2'
  elif c=='重'and (l.endswith(('一','山万'))or r.startswith(('宇','入','绢','有了','作','换','匀','认','调了','进','又','征'))):x='ㄔ中2'
  elif c=='一'and r.startswith('重') and not l.endswith('唯'):x='ㄧ4'
  elif c=='屏'and r.startswith('去'):x='ㄅ应3'
  elif c=='笼'and r.startswith(('住','上')):x='ㄌ中3'
  elif c=='间'and l.endswith('里'):x='ㄐ言1'
  if x!=old:notes[t.start()]=(t.end(),x)
 for i,(j,x)in sorted(notes.items(),reverse=True):ph=ph[:i]+x+ph[j:]
 return ph
if __name__=='__main__':
 from continuity import input_words
 cnt=Counter();q=0
 for k,(i,s,spoken,script)in input_words().items():
  if i or k[0]=='P':continue
  out=read_as(spoken,script)
  if out==script:continue
  q+=1
  before=alignment(spoken,script);after=alignment(spoken,out)
  assert before.keys()==after.keys()
  for j,t in before.items():
   if t[0]!=after[j][0]:cnt[spoken[j]+t[0]+'>'+after[j][0]]+=1
 print(q,cnt)
