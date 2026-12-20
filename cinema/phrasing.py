"""Mandarin storyteller. Stage directions live outside the immutable text and the master voice identity.
Each score is specified in syllables of the checked reading. The time map keeps endpoints and speech onsets locked.
"""
from prosody import alignment
import numpy as np,re
from scipy.ndimage import gaussian_filter1d
LEVEL=1.0
LEADS={
'001-01-N': [('大荒山',.78),('无稽崖',.37),('女娲',.7),('补天',1.),('数来',.29),('六千',.24),('一块',1.26)],
'001-01-F': [('偏偏',1.05),('一块',1.13),('这块',1.)],
'045-07-N': [('戌末',.24),('告辞',.53),('折回来',1.04),('什么',.67),('越急',1.16),('一盏',.43),('绣球灯',.97)],
'045-07-F': [('接过',.46),('肩',.87),('送来',.84)],
'098-08-N': [('凉了',.84),('忙',.82),('不及',.83),('忽听',1.04),('直声',1.)],
'098-08-F': [('好字',1.16),('断了',.51),('泪',.65),('还尽',.64),('仍',.7),('气绝',.38),('正是',1.13),('娶',.79)],
'098-09-Q': [('惟有',.726),('月影',.63),('凄凉',.61)],
'040-08-F': [('天青',.35),('秋香',.47),('松绿',.68),('银红',1.08),('如烟',.65),('霞影纱',1.03)],
'040-11-N':[('象牙',.49),('不伏手',.83),('偏挑',.87),('鸽子蛋',.71),('刘姥姥',.58),('请',.81)],
 '045-08-F':[('一个',.63),('姐姐',.57),('知己',.68),('冷雨',.73),('四更',1.01)],
 '003-11-N': [('却',.73),('来',.3)],
}
LAMENT='哭|泪|丧|哀|咽|咳|心痛|心酸|辛酸|寂寞|叹|噩|伤心|垂危|断了|孤苦|伤感|再也|凄|失声|气绝|垂泪|身后|服毒|咽气|最后一|死|无声|空荡|淋漓|伤恸|悲|长眠|病危|灵柩|棺材|送葬|断气|死去|离世|睡熟|遗物'
WEATHER='雪|月|春|细雨|花|竹|灯|池|风|香|雾|秋|叶|晚|酒|云|清|暖|诗|冷雨|风筝|影|园里|禽|琴|曲|悄悄|轻轻|渐渐'
TURN='哪知|没想到|岂料|不料|偏偏|谁知|反倒|倒是|却|才知道|仍旧|原来|忽然|恰巧|这时|话音未落|刚说|正说|说着|只是|好在|这才|方知|不过|竟然|偏又|便又|赶巧|转眼|到头来|惟有|忽听|正是|又是|只剩|再也|从此|好容易|只见'
HEAT='传来|快|赶|急|折回|急忙|连忙|喝道|大惊|失手|断喝|风声|追|命令|着火|吓|忽|慌|众人|猛|惊|大怒|发作|跳|飞奔|叫喊|冲出|一声|猝不及防|砸|火起|一时'
HUMOUR='大笑|笑|打趣|笑骂|顽|趣|高兴|热闹|喜|偏偏|促狭|抢|闹|俏|斗嘴|乐得|逗|认错|快活|贺|好笑|凑巧|鼓掌'
ASK='怎么|难道|为什|凭什|到底|如何|究竟|可知|谁知|什么|哪里|哪有|怎能|哪个|是谁|怎会|还要|几时|哪儿|何处|何时|岂不|哪一个|为何|是不是|有什么|岂不是|能不能|才好'
LINK='一面|等到|当下|随即|接着|如今|原是|看见|到了|从|已经|这是|再说|待|于是|便|然后|回头|方才|只得|正要|此时|这里|这才|一时|那边|这边|把|这日|这天|说起|又|还'
SUSPEND='还有|只见|不等|一句|说了|要问|才知道|原来|忽听|正要|这句话|此话|究竟|有人|这时|究竟|忽然|一声|没想到|开口|只听'
PROMISE='前盟|石头|一块|顽石|草木|归来|补天|梦中|还泪|尘缘|情债|大荒山|绛珠|幽魂|梦醒|一梦|灵石|仙草|太虚幻境|赤瑕宫|天上|神瑛|下世|仙界|天地|轮回'
SPECIAL={
 '040-11-N':['tell','carry','light','light','swift'],
 '045-08-F':['soft','soft','grief','quiet'],
 '001-01-N':['legend','legend','count','count','count'],
 '045-07-N':['quiet','soft','ask','swift','quiet'],
 '098-08-N':['grief','swift','swift','swift','swift','alarm'],
 '098-08-F':['loss','grief','quiet','loss','grief'],
 '098-09-Q':['grief','grief','quiet','loss'],
 '040-08-F':['list','list','list','list','soft','light','soft','soft']
}
def mood(k,part,txt,j,sep):
 marks=SPECIAL.get(k,[])
 if j<len(marks):return marks[j]
 if '?'in sep or '？'in sep:return 'ask'
 if re.search(LAMENT,part):return 'loss' if re.search('死|咽气|绝|断了|身后|空荡|没了|灵柩|不在|冷清|只剩',part)else 'grief'
 if re.search('突然|忽听|失声|怒|喝道|火起|惊叫|一声|大惊|慌|猛',part) or '！'in sep:return 'alarm'
 if re.search(PROMISE,part):return 'legend'
 if re.search(HUMOUR,part):return 'light'
 if re.search(HEAT,part):return 'swift'
 if re.search(ASK,part):return 'ask'
 if re.search(TURN,part):return 'turn'
 if re.search(LAMENT,txt):return 'quiet'
 if re.search(WEATHER,part):return 'soft'
 if re.search(LINK,part[:3]):return 'carry'
 return 'tell'
# Register, arc, residual dynamic range, projection, measured rate and following breath.
FLOW={
 'tell':(.03,.73,.086,.08,1.012,1.),'carry':(-.22,.48,.028,-.61,.921,.83),
 'legend':(-.48,1.39,.068,.44,1.067,1.11),'count':(.38,.82,.06,.16,.97,.76),
 'list':(.49,.89,.077,.58,.955,.727),'soft':(-.18,.872,.025,-.49,1.027,1.03),
 'quiet':(-.64,.67,.0,-1.11,1.02,1.02),'grief':(-.79,.79,.042,-1.25,1.059,1.14),
 'loss':(-1.17,.61,-.006,-2.05,1.123,1.38),'light':(.78,1.22,.121,.55,.969,.923),
 'swift':(.52,.74,.082,.84,.895,.72),'alarm':(1.06,1.32,.126,1.07,.946,.922),
 'ask':(.17,1.41,.093,.33,1.009,1.062),'turn':(.541,1.241,.087,.417,1.007,1.035)
}
def curve(k,m,strength=1.,steps=None,energy=None):
 s=m['spoken'];ph=m['ph'];times=np.array(m['timeline'])
 points=alignment(s,ph)
 assert points,(k,s,ph)
 base=times[0]
 span=times[-1]-base;h=steps//2 if steps else int(round(span*.5*80))
 # 80-Hz acoustic controls, unitless time before final resampling.
 axis=(np.arange(2*h)+.5)/(2*h)*span+base
 n=len(axis);ph0=np.zeros(n);amp=np.zeros(n);dynamic=np.zeros(n);scale=np.ones(n)
 syll=[(i,v,times[1+v.start()],times[1+v.end()])for i,v in points.items()]
 blocks=[];g=[]
 for j,item in enumerate(syll):
  g.append(item)
  end=j+1==len(syll);a=item[0];b=syll[j+1][0]if not end else len(s)
  mark=s[a+1:b]
  if (mark and re.search('[，、：。？！；,.…！？!?—：;:]',mark))or end:
   part=s[g[0][0]:a+1];blocks.append((g,part,mark));g=[]
 def bell(mid,width):return np.exp(-.5*((axis-mid)/max(.043,width))**2)
 def ease(t):return np.clip(t,0.,1.)**2*(3-2*np.clip(t,0.,1.))
 def ramp(a,b):return ease((axis-a)/max(.01,b-a))
 directions=[]
 for j,(cluster,part,mark)in enumerate(blocks):
  start=cluster[0][2]-.061
  end=min(cluster[-1][3]-.039,cluster[-1][2]+.153)
  if energy is not None:
   left,right=cluster[-1][2]-.019,min(cluster[-1][3]-.057,cluster[-1][2]+.315)
   active=np.flatnonzero((axis>=left)&(axis<right)&(energy>-3.7))
   if len(active)>1:end=max(start+.067,axis[active[-1]]+.012)
  # Duration tokens can include the following comma. Locate the preceding rhyme's acoustic centre.
  first=j==0;last=j==len(blocks)-1
  kind=mood(k,part,s,j,mark)
  hard=bool(re.search('[.?!。？！；;…]',mark))
  reg,arc,dyn,gain,pace,gap=FLOW[kind]
  if k.endswith('Q')and kind in ('tell','soft'):arc+=.234
  if kind=='list':reg+=((j+1)%4-.75)*.186
  if first and k.endswith('N'):reg+=.16
  if not first and re.search(TURN,part[:4]):reg+=.254
  if last and k.endswith('F'):reg-=.32;gain-=.46
  if kind in ('loss','grief')and last:reg-=.24;gain-=.61
  if k=='045-08-F'and j==1:reg-=.57;gain-=.43
  if k=='098-08-F' and j==2:reg+=.32
  if k=='098-08-F' and j==3:gap=1.51;reg-=.28
  if k=='098-08-F' and j==4:reg-=.39;gain-=.52
  if k=='045-07-N'and j==2:reg+=.23
  if k=='001-01-N'and j==2:reg-=.446
  if k=='001-01-N'and j==3:reg+=.428
  if k=='001-01-N'and j==4:gain+=.285;reg-=.326
  ts=np.clip((axis-start)/max(.1,end-start),0.,1.)
  gate=ramp(start-.122,start+.025)*(1.-ramp(end-.012,end+.114))
  rise=.14 if kind in ('carry','grief','loss')else .29
  arch=arc*(.79*np.sin(np.pi*(.156+ts*1.128))-.29)
  ph0+=gate*(reg+arch+rise*(.5-ts))
  dynamic+=gate*dyn
  amp+=gate*(gain+1.21*arch+.24-.694*ts)
  scale+=gate*(pace-1.)
  accents=[]
  for target,level in LEADS.get(k,[]):
   p=part.find(target)
   if p>=0:accents.append((p,p+len(target),level))
  for rule,w in [(TURN,1.0),(ASK,.77),(PROMISE,.8),(HEAT,.716),(HUMOUR,.683),(LAMENT,.561)]:
   x=re.search(rule,part)
   if x and not any(x.start()<b and a<x.end() for a,b,z in accents):
    accents.append((x.start(),x.end(),w))
    if len(accents)>=2:break
  if not accents:
   bare=part.rstrip('啊呀吗么了的儿呢吧罢着得过去来那时上')
   cs=len(bare)if len(bare)>=2 else len(part)
   if len(part)>8 and re.search(LINK,part[:2]):
    pos=round(.54*cs)
    accents.append((max(0,pos-1),min(cs,pos+1),.59))
   elif cs>=3:accents.append((max(0,cs-2),cs,.429 if kind=='carry' else .53))
  if len(part)>12 and accents and max(b for a,b,z in accents)<len(part)-6:accents.append((len(part)-3,len(part)-1,.47))
  for a,b,weight in accents[:4]:
   mask=[x for x in cluster if a<=x[0]-cluster[0][0]<b]
   if not mask:continue
   left=mask[0][2]-.031;right=min(mask[-1][3]-.051,mask[-1][2]+.164,end)
   bump=bell(.53*left+.47*right,.329*(right-left)+.049)
   tail=bell(right+.132,.13)
   if kind in ('grief','loss'):
    ph0+=weight*(.694*bump-.74*tail)
    amp+=weight*(.921*bump-1.01*tail)
   else:
    ph0+=weight*(1.417*bump-.489*tail)
    amp+=weight*(1.423*bump-.73*tail)
   scale+=weight*(.163*bump-.069*tail)
  tailgate=gate*ease((axis-end+.371)/.312)
  if kind=='ask':
   ph0+=tailgate*2.06;amp+=tailgate*.997
  elif not hard and not last:
   ph0+=tailgate*(1.022 if kind not in ('loss','grief','quiet') else .23)
  else:
   ph0-=tailgate*(.931 if kind not in ('loss','grief')else .817)
   amp-=tailgate*(1.26 if kind=='loss'else .702)
   scale+=.106*tailgate
  if not last:
   right=blocks[j+1][0][0][2]-.078
   if not hard and len(part)<7 and kind not in ('loss','grief'):gap*=.76
   if hard:gap=max(gap,.921)
   if k=='045-07-N':gap=[.706,.83,1.146,.63][min(3,j)]
   if k=='001-01-N':gap=[.76,1.11,.88,.944][min(3,j)]
   if re.search(TURN,blocks[j+1][1][:3]):gap*=1.106
   if right-end>.118:
    scale+=(np.clip(gap,.558,1.435)-1.)*ramp(end-.025,end+.056)*(1.-ramp(right-.057,right+.02))
  directions.append([part,kind,[(part[a:b],round(w,2)) for a,b,w in accents]])
 # Link ends inside compound names and keep a comma from appearing inside a noun.
 if energy is not None:
  by=dict((t[0],t[2])for t in syll)
  for word in re.finditer('鸽子蛋|玻璃绣球灯|老太太|老祖宗|太虚幻境|荣国府|宁国府|大观园|蘅芜苑|怡红院|潇湘馆|贾宝玉|林黛玉|薛宝钗|刘姥姥|王熙凤|金陵十二钗|贾母|凤姐|黛玉|宝玉|探春|迎春|惜春|元春|薛姨妈|贾琏|王夫人|李纨|晴雯|宝钗|绛珠|甄士隐|贾雨村|红楼梦|贾政|茗烟|神瑛侍者|泪已还尽|好字',s):
   for i in range(word.start()+1,word.end()):
    if i not in by or i-1 not in by:continue
    gap=(axis>by[i-1]+.083)&(axis<by[i]-.035)&(energy<-4.68)
    if gap.sum()>4:scale[gap]=np.minimum(scale[gap],.51)
 # Borrow time inside the take. Never move an endpoint or let a semantic cue drift across the following cut.
 smooth=lambda v:gaussian_filter1d(v,3.26,mode='nearest')
 gain=np.clip(smooth(amp)*strength,-4.69,3.94)
 tune=np.clip(smooth(ph0)*strength,-3.16,3.23)
 wide=smooth(dynamic)*strength
 weight=ramp(-.025,.097)*(1-ramp(m['duration']-.178,m['duration']-.062))
 delta=np.clip(gaussian_filter1d(scale-1.,1.62)*strength,-.482,.427)*weight
 delta-=weight*np.sum(delta)/max(1.,np.sum(weight))
 offset=np.r_[0.,np.cumsum(delta)]
 offset*=min(1.,(.308*80)/max(.01,np.max(abs(offset))),.55/max(.01,-np.min(delta)))
 knots=np.arange(n+1,dtype=float)+offset
 inv=np.interp(np.arange(n)+.5,knots,np.arange(n+1))-.5
 assert abs(knots[-1]-n)<1.e-4 and np.diff(knots).min()>.43
 return dict(axis=axis,tune=tune,gain=gain,wide=wide,warp=knots,inv=inv,directions=directions,base=base,span=span)

