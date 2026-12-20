"""Align every displayed Mandarin syllable with the sound actually fed to synthesis."""
import re,collections
def alignment(norm,ph):
 chars=[(c,i)for i,c in enumerate(norm)if '\u3400'<=c<='\u9fff']
 syll=list(re.finditer(r'[^0-5/ .,;:!?…—]+[1-5]',ph))
 if len(syll)!=len(chars):
  # Explicit er-hua fuses a suffix with the previous rhyme. Distinguish standalone 兒.
  if len(chars)>len(syll):
   src=chars;chars=[];q=0
   for c,i in src:
    if c=='儿'and q and ('R'in syll[q-1][0]or 'ㄦ'in syll[q-1][0][1:]):continue
    if q>=len(syll):return {}
    chars.append((c,i));q+=1
  if len(syll)!=len(chars):return {}
 return {i:m for ((c,i),m) in zip(chars,syll)}
def survey():
 from castbook import KOKORO,ROOT,json,save
 db=json.loads((KOKORO/'reading.json').read_text(encoding='utf8'));ex=[];by=collections.defaultdict(collections.Counter);counters=collections.defaultdict(collections.Counter)
 for k,(i,t,n,p)in db.items():
  m=alignment(n,p)
  if not m:ex.append([k,n,p]);continue
  for j,a in m.items():
   by[n[j]][a[0]]+=1
   counters[n[j]+' '+a[0]][n[max(0,j-1):j+2]]+=1
 print('unmatched',len(ex),ex[0][1:2]if ex else '')
 save(ROOT/'qa/syllable-issues.json',ex)
 save(ROOT/'qa/polyphonic.json',by)
 save(ROOT/'qa/polyphonic-examples.json',counters,indent=None)
 for c in '贾黛钗湘史处将得背兴系还为应醒见咽觉重行说薄空教着调弹会香姐姑娘太玉簪袭藕蓉长差难好':
  print(c,','.join(s+':'+str(count)for s,count in by[c].most_common(5)))
if __name__=='__main__':survey()


def diction(norm,ph):
 m=alignment(norm,ph)
 changes={}
 for i,t in m.items():
  c=norm[i];a,b=norm[max(i-1,0):i],norm[i+1:i+2];left=norm[:i];right=norm[i+1:]
  key=a+c+b
  new=t[0];alt=None
  if c=='处'and ((a and a in '处何难无用好苦原几到益此四远住哪各深各该去去')or b=='处'):alt='ㄔㄨ4'
  if c=='背'and right.startswith(('着我','着他','着她','着人','着咱','着手')):alt='ㄅㄟ4'
  if c=='得':
   if a and a in '须还总非先也我可必便' and b and b not in '罪意手信利空势宜陇着知益个相巧病了闲救子宠到道散':alt='ㄉㄟ3'
   if a=='只'and b!='了':alt='ㄉㄜ2'
   if right.startswith(('罪','知','宠','手','意','势','信','赏','利','救','病','了这','到','中','了个','了病','失','陇')):alt='ㄉㄜ2'
   if a and a in '数赶过'and b and b in '上去':alt='ㄉㄜ5'
  if c=='兴'and ((a and a in '随趁扫高尽即助有乘雅了酒诗败余')or right.startswith(('兴','冲冲','头','致','味','趣','高采烈'))):alt='ㄒ应4'
  if c=='弹'and b!='子':alt='ㄊㄢ2'if a!='动'else 'ㄊㄢ5'
  if c=='重':
   if b and b in '逢归孙开聚提来修合回拂游演见阳叠':alt='ㄔ中2'
   if a=='多'and b in ('。','，','?'):alt='ㄓ中4'
  if c=='应'and b and b in '了着下声承付道答允对验景和酬变':alt='应4'
  if c=='长'and ((a and a in '昼夜多深久常远悠细修太最延很')or b and b in '夜久远短亭路叹安廊期袖'):alt='ㄔㄤ2'
  if c=='行'and (b and b in '字列诗泪业家' or a and a in '两几三多十' and b=='书'):alt='ㄏㄤ2'
  if c=='更' and a and a in '一二三四五半打':alt='ㄍㄥ1'
  if c=='曲':
   if b and b in '稿调子终文中牌儿' or a and a in '听奏歌曲一支声吹演小弹唱' and b!='折':alt='ㄑㄩ3'
   if b and b in '径迳栏折沼水廊':alt='ㄑㄩ1'
  if c=='乐'and ((a and a in '鼓奏音细弦器')or b and b in '器队声曲起师工谱'):alt='月4'
  if c=='种'and b and b in '松竹藕下花植树上些地':alt='ㄓ中4'
  if c=='少'and right.startswith(('不得','不了','管','许','说','顷','想','不得')):alt='ㄕㄠ3'
  if c=='观'and left.endswith(('清虚','玄墓','道')):alt='ㄍ万4'
  if c=='还'and right.startswith(('泪','愿','债','了钱','他这','清','给他','给她','给我','给你','我眼泪','一世的眼泪','乡','礼','魂','俗','到手','上钱')):alt='ㄏ万2'
  if c=='还':
   if right.startswith(('尽','他。','他，','你，','了他的恩','玉。','不还我','我有','得过了','不得灌溉','了篙','了呢。')) or left.endswith(('送','奉','归','有此水可','无此水可','眼泪','恩已','也该')):alt='ㄏ万2'
   if right.startswith(('清楚','给剪')):alt='ㄏㄞ2'
  if c=='得' and left.endswith('也还')and right.startswith('过了'):alt='ㄉㄜ5'
  if c=='得' and (left.endswith(('始','方','才','能')) and right.startswith(('久','见','一','信','好','他','她','其','平','个'))):alt='ㄉㄜ2'
  if c=='过' and left.endswith('也还得'):alt='ㄍ我4'
  if c=='为'and (left.endswith(('下世','名他','题','称','名','化','变','取名','命名','定','收','认','改名','号','被封'))or right.startswith(('人','官','僧','王','首','兄','主','妻','夫','生','妾','证'))):alt='为2'
  if c=='为'and right.startswith(('我','着','什么','官司')):alt='为4'
  if c=='干'and a=='一' and b in ('风','众','人','亲','歹'):alt='ㄍㄢ1'
  if c=='说'and right.startswith('锦'):alt='ㄕ我1'
  if c=='角'and (b and b in '色儿' or a=='主'):alt='ㄐ月2'
  if c=='贾'and right.startswith('母'):alt='ㄐ压2'
  if c=='琏'and a=='贾' and new[-1] not in '23':alt='ㄌ言3'
  if c=='好'and right.startswith(('孩子','容易','姐姐','妹妹','好','朋友')):alt='ㄏㄠ3'
  if c=='好'and right.startswith(('好看','好说','好儿')):alt='ㄏㄠ2'
  if c=='答'and b=='应':alt='ㄉㄚ1'
  if alt:
   if 'R'in new and 'R'not in alt:alt=alt[:-1]+'R'+alt[-1]
   if alt!=new:changes[t.start()]=(t.end(),alt)
 for x,(end,v) in sorted(changes.items(),reverse=True):ph=ph[:x]+v+ph[end:]
 return ph
def update():
 from castbook import ROOT,KOKORO,json,save
 db=json.loads((KOKORO/'reading.json').read_text(encoding='utf8'))
 vocab=json.loads((KOKORO/'config.json').read_text(encoding='utf8'))['vocab']
 n=0
 for k,e in db.items():
  p=diction(e[2],e[3])
  if p!=e[3]:n+=1
  assert set(p)<=vocab.keys(),(k,set(p)-vocab.keys())
  e[3]=p
 save(KOKORO/'reading.json',db,None)
 print('Diction corrected',n,len(db))

