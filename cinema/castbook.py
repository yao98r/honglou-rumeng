"""One immutable source and one reproducible voice per dramatic identity."""
from pathlib import Path
from functools import lru_cache
import os,math,json,hashlib,time,unicodedata
ROOT=Path(__file__).resolve().parent
W=ROOT.parent
OUT=W.parent/'outputs'
UE=W/'UE'
CONTENT=UE/'Content'
MOV=CONTENT/'Movies'
SRC=CONTENT/'Honglou/Data'
STORY=json.loads((SRC/'RedThreads.json').read_text(encoding='utf8'))
ACTORS=json.loads((SRC/'Costume.json').read_text(encoding='utf8'))['actors'][:31]
BEATS=STORY['beats']
NAMES=['說書人']+[p['name']for p in ACTORS]+['神瑛侍者']
AUDIO=ROOT/'audio'
ART=OUT/'人物設計'
KOKORO=ROOT/'speech'
FF=os.environ.get('HL_FFMPEG','ffmpeg')
FPS=24
SHOTS=UE/'Saved/RubyTests/scenery-002'
def scenery(b):return f"s{b['site']:04d}-h{b['hour']}-w{b['climate']}"
def reel(b,i=0):return f"C{b['n']:03d}/{b['ordinal']:02d}"+(f'-P{i:02d}' if i else '')+'.mp4'
def save(p,doc,indent=1):
 p.parent.mkdir(exist_ok=True,parents=True)
 t=p.with_suffix(p.suffix+'.partial');t.write_text(json.dumps(doc,ensure_ascii=False,indent=indent),encoding='utf8');os.replace(t,p)
def sha(p):
 with p.open('rb') as f:return hashlib.file_digest(f,'sha256').hexdigest()
SHEETS={'寶黛釵鳳':[1,13,9,2],'元迎探惜':[3,7,4,8],'湘雲妙玉李紈可卿':[5,6,11,12],
 '晴雯襲人香菱平兒':[14,15,16,17],'巧姐英蓮紫鵑鴛鴦':[10,31,28,29],'賈母劉姥姥王夫人薛姨媽':[18,20,21,22],
 '賈政賈璉甄士隱賈雨村':[19,23,24,25],'僧道警幻神瑛':[26,27,30,32]}
SIDES={i:(k,n)for k,row in SHEETS.items()for n,i in enumerate(row)}
def photos(i):
 k,n=SIDES[i]
 f=next(ART.glob(k+'-*參考.png'))
 return f,n
def scene_by_key(key):
 return next(b for b in BEATS if b['key']==key)
# All original strings used for source reading and display remain intact. Only the spoken text
# is normalised in the audio synthesis layer. The identity table includes the narrating voice.
ALIASES={'和尚':'僧人','瘸腿道士':'道人','襲人':'花襲人','原文':'說書人','絳珠仙草':'林黛玉','頑石':'神瑛侍者','賈寶玉（鳳姐轉述）':'王熙鳳',
 '秦可卿（鳳姐所見）':'秦可卿','薛寶釵來信':'薛寶釵','夢中賈芸':'賈芸','柳家的':'柳家嫂子','薛蟠來信':'薛蟠','北靜王傳旨':'北靜王',
 '北靜王與西平王':'北靜王','一僧一道':'僧人','平兒、周瑞家的':'平兒','眾人':'說書人','眾姊妹':'說書人','眾仙子':'說書人',
 '門上眾人':'說書人','匿名揭帖':'說書人','拐仙乩語':'說書人','三個媳婦':'說書人','聽戲人':'說書人','外間看戲人':'說書人','泉路中人':'說書人',
 '史家來人':'說書人','史家探病回來的人':'說書人','夢中人':'說書人','真真國女子（薛寶琴誦）':'薛寶琴'}
EXTRAS=sorted({ALIASES.get(b['speaker'],b['speaker'])for b in BEATS}-set(NAMES))
ALL=NAMES+EXTRAS
GIRLS=set('尤氏 尤三姐 傻大姐 仙女 舞女 小紅 齡官 宋嬤嬤 芳官 鶯兒 麝月 彩雲 司棋 璜大奶奶 梨香院演戲女子 墜兒 金釧兒 鸚哥 小丫頭 賴嬤嬤 薛寶琴 甄府管家娘子 邢岫煙 蕊官 柳家嫂子 柳五兒 尤二姐 南安太妃 小鵲 入畫 收拾杯盤的媳婦 夏金桂 迎春奶娘 薛家婆子 翠墨 張王氏 侍書 寶蟾 林之孝家的 傳話丫頭 看門婆子 侍女 邢夫人'.split())
def category(i):
 return ('m' if i in (0,13,19,23,24,25,26,27,32) else 'f') if i<len(NAMES) else 'f' if ALL[i]in GIRLS else 'm'
def player(i,b):
 return 31 if i==16 and b['n']==1 else i
def speaker(b):
 who=b['speaker']
 return player(ALL.index(ALIASES.get(who,who)),b)
def title(i):
 if i==0:return '開卷'
 if i<=17:return STORY['cast'][i-1]['byname']
 return {18:'榮府老祖宗',19:'榮府二老爺',20:'遠親來客',21:'榮府二太太',22:'薛家太太',23:'璉二爺',24:'姑蘇鄉宦',25:'葫蘆廟故人',26:'茫茫大士',27:'渺渺真人',28:'瀟湘舊侍',29:'賈母身邊人',30:'太虛引路人',31:'幼年香菱',32:'赤霞宮舊事'}.get(i,'書中人')
SPECIAL={
 0:'列位看官，你道此書從何而來？且隨我到青埂峰下，看看那塊石頭。',
 18:'好孩子，快過來，讓外祖母好好看看。',
 19:'且慢。你說這上頭，題哪幾個字才妥當？',
 20:'頭一回進這麼大的園子，我這雙眼睛可忙不過來了。',
 21:'你到我身邊坐坐，我有幾句話要囑咐你。',
 22:'都說是一家子，不必這樣客氣了。',
 23:'我還要出去一趟，回來再跟你細說。',
 24:'那夢中之事，如今想來，竟像是親眼見過的一般。',
 25:'中秋的月色正好，先生何不與我共飲一杯？',
 26:'這一段風流公案，正該了結。',
 27:'你我何不同去，送他往那紅塵裡走一遭？',
 28:'姑娘，夜裡風涼，先把窗子關了吧。',
 29:'老太太說，今兒晚上的席就擺在園子裡。',
 30:'你既到了此處，便隨我來，看看那幾本冊子。',
 31:'爹爹抱著我，咱們回家去。',
 32:'靈河岸上，那株草又生了新葉。'}
def invitation(i):
 if i in SPECIAL:return SPECIAL[i]
 return STORY['cast'][i-1]['invitation']
def lock_photos():
 import struct
 rows=[]
 for i in range(1,33):
  f,n=photos(i)
  with f.open('rb')as src:w,h=struct.unpack('>II',src.read(24)[16:24])
  assert abs(w/h-3.)<.011
  rows.append(dict(id=i,name=NAMES[i],sheet=f.name,slot=n+1,w=w,h=h,sha256=sha(f)))
 assert len(set((r['sha256'],r['slot'])for r in rows))==32
 save(ROOT/'portraits.json',rows)
 print(len(rows),'faces',len(set(p['sheet'] for p in rows)),'sheets',len(ALL),'identities',len(EXTRAS),'supporting roles')
if __name__=='__main__':lock_photos()
