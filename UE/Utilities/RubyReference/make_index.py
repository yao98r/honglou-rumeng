"""Build the optional future story references. No plot, trigger logic or NPCs.
Run 'python Utilities/RubyReference/make_index.py --tables <new table directory>'.
IDs and offsets use the Chengjia text as stored in literature.json. UTF-8 on disk.
"""
from pathlib import Path
from collections import Counter
import argparse, csv, json, math, re

project=Path(__file__).resolve().parents[2]
root=project/'Content'/'Honglou'/'Data'
roster={
 '賈寶玉':r'(?<!甄)(?<!通靈)[寳寶]玉|怡紅公子|怡紅少爺|[寳寶]二爺',
 '林黛玉':r'黛玉|林妹妹|林姑娘|瀟湘妃子|顰兒|顰顰',
 '薛寶釵':r'[寶寳]釵|[寶寳]姐姐|蘅蕪君',
 '賈母':r'賈母|老祖宗|老太太(?!們)',
 '王熙鳳':r'王熙[鳳鳯]|[鳳鳯]姐|[鳳鳯]丫頭|璉二奶奶',
 '史湘雲':r'湘雲|枕霞舊友|史大姑娘',
 '賈元春':r'元春|元妃|賈妃',
 '賈迎春':r'迎春|菱洲',
 '賈探春':r'探春|蕉下客|玫瑰花兒似的三姑娘',
 '賈惜春':r'惜春|藕榭',
 '妙玉':r'妙玉|檻外人',
 '賈巧姐':r'巧姐|巧兒',
 '李紈':r'李紈|稻香老農|李宮裁|珠大奶奶',
 '秦可卿':r'可卿|蓉大奶奶|秦氏',
 '花襲人':r'襲人|花珍珠',
 '晴雯':r'晴雯',
 '紫鵑':r'紫鵑|紫䳌',
 '平兒':r'平兒',
 '鴛鴦':r'鴛鴦',
 '香菱':r'香菱|英蓮|秋菱',
 '薛寶琴':r'[寳寶]琴|琴姑娘',
 '劉姥姥':r'劉老老|劉姥姥',
 '王夫人':r'王夫人',
 '薛姨媽':r'薛姨媽',
 '賈政':r'賈政|政老爺',
 '賈璉':r'賈璉|璉二爺',
 '賈珍':r'賈珍|珍大爺',
 '賈蓉':r'賈蓉|蓉大爺',
 '甄士隱':r'甄士[隱隠]|甄費',
 '賈雨村':r'雨村|賈化',
 '警幻仙姑':r'警幻',
 '甄寶玉':r'甄[寳寶]玉'
}
def one(p):return json.loads((root/(p+'.json')).read_bytes())
def away(x):return int(math.copysign(math.floor(abs(x)+.5),x))
def person(k):return '人物/'+k
def ids(rows):return '、'.join(str(i) for i in rows)
def table(p,heading,rows):
 with p.open('w',encoding='utf-8-sig',newline='')as f:
  w=csv.writer(f);w.writerow(heading)
  for row in rows:
   assert len(row)==len(heading)
   w.writerow([("'"+x if x.lstrip().startswith(('=','+','-','@'))else x)if isinstance(x,str)else x for x in row])
def make(folder=None):
 g=one('garden'); l=one('literature')
 places=g['places'];rooms=g['rooms'];notes=l['notes'];n=len(places)
 assert len(l['chapters'])==120 and len(l['roominfo'])==len(l['roomstudy'])==len(rooms)
 byplace={}; bynote={}; corpus=[]; locations=[]; cast=[];keys=[]
 for p in places:keys.append('地/'+p['name'])
 seen=set(keys)
 assert len(seen)==len(keys)
 for p in rooms:
  k='房/{building}/{name}/{level}'.format(**p)
  if k in seen:k+='/'+str(away(p['x']*16))+','+str(away(p['z']*16))
  assert k not in seen,k
  keys.append(k);seen.add(k)
 passage=[];counts=Counter(); tokens={who:Counter() for who in roster}
 patterns={who:re.compile(pat)for who,pat in roster.items()}
 for i,p in enumerate(notes):
  q=p['n']; a=p['start']; b=p['end']
  book=l['chapters'][q-1];body=book['body']
  quote=body[a:b]
  assert book['n']==q and quote==p.get('anchor',p.get('text')) and body.count('\n',0,a)+1==p['para']
  assert len(p['match'])==1 and i in l['refs'][p['match'][0]]
  k=f'程甲/{q:03}/{a:05}-{b:05}'
  assert k not in bynote
  para=body[body.rfind('\n',0,a)+1:(body.find('\n',b) if body.find('\n',b)>=0 else len(body))]
  near=[]
  for who,pat in patterns.items():
   matches=pat.findall(para)
   if not matches:continue
   near.append(person(who))
   counts[who]+=1
   tokens[who].update(set(matches))
  bynote[k]=[q,quote,near]
  passage.append(k)
  corpus.append([k,q,p['para'],a,b,keys[p['match'][0]],p.get('level',p.get('type')),p['certainty'],p.get('name',p.get('title')),quote,p.get('notes',''),ids(p.get('props',[])),ids(near)])
 for i,k in enumerate(keys):
  room=i>=n
  if room:
   j=i-n
   p=rooms[j]; detail=l['roominfo'][j]; data=l['roomstudy'][j]
   origin=detail[1] if detail[1]>=0 else detail[2]
   pp=places[origin]
   xx,yy,zz,node=p['target']
   yaw=p['r'];typ=detail[0]; scope=data['scope']; desc=data['limits']
   direct=data['direct']; related=data['related']
   build=p['building'];alias=''; fast=False; objects=detail[3]
  else:
   p=pp=places[i]
   origin=i;xx,yy,zz,node=(p[key]for key in ('x','h','z','node'))
   yaw=p['yaw'];typ=p['kind'];scope='地點索引' if l['refs'][i] else '補景或連接'
   desc=p['desc']; direct=l['refs'][i];related=[]
   build='';alias=ids(p['alias']);fast=p['fast'];objects=[]
  at=[passage[j]for j in direct]; around=[passage[j]for j in related if j not in direct]
  byplace[k]=[at,around]
  locations.append([i,k,p['name'],alias,pp['area'],build,typ,p['level']+1,'是'if fast else '',xx,yy,zz,round(-math.degrees(yaw),4),node,keys[origin],scope,desc,ids(objects),ids(at),ids(around)])
 for who in roster:
  cast.append([person(who),who,ids(tokens[who].keys()),counts[who]])
 result={'version':1,'places':byplace,'passages':bynote,'people':[person(w)for w in roster]}
 assert len(byplace)==len(keys) and len(bynote)==len(notes)
 target=root/'Concordance.json'
 blob=json.dumps(result,ensure_ascii=False,separators=(',',':')).encode('utf8')
 if not target.exists() or target.read_bytes()!=blob:target.write_bytes(blob)
 if folder:
  folder.mkdir(exist_ok=True,parents=True)
  table(folder/'遊園地名.csv','序號 識別碼 名稱 別名 區域 所在建築 類別 樓層 探訪後可傳送 東向公尺 足底高公尺 南向公尺 UE水平朝向度 步道節點 所屬地點 書證範圍 說明 陳設類別 直接索引 同宅參照'.split(),locations)
  table(folder/'原文定位.csv','識別碼 回次 段次 起點 終點 地點識別碼 類別 判讀 索引名 原文 註記 器物線索 同段人物字詞候選'.split(),corpus)
  table(folder/'人物稱謂.csv','識別碼 人名 同段檢得字詞 候選書證數'.split(),cast)
  print('empty candidates',[name for name in roster if counts[name]==0])
 print('sites',len(keys),'passages',len(bynote),'candidates',len(roster),'direct rooms',sum(bool(q['direct'])for q in l['roomstudy']),'bytes',len(blob))
if __name__=='__main__':
 parser=argparse.ArgumentParser()
 parser.add_argument('--tables',type=Path)
 make(parser.parse_args().tables)
