"""Font masks for raised/inlaid type on the animated stone and folios. Traditional columns."""
from continuity import *
import numpy as np
from PIL import ImageFont,ImageDraw,Image
from fontTools.ttLib import TTFont
from functools import lru_cache
fon=CONTENT/'Honglou/Fonts'
families=['MasaFont-Medium','PlumGateBrush-Medium','GardenRubricBrush-Regular','LXGWWenKaiTC-Medium','NotoSerifTC','RedChamberRare-Regular']
@lru_cache(None)
def stock(i):
 return TTFont(fon/(families[i]+'.ttf'),lazy=True).getBestCmap()
@lru_cache(None)
def fnt(i,dim):return ImageFont.truetype(str(fon/(families[i]+'.ttf')),dim)
def print_glyph(pen,x,y,text,size,ink=255,prefer=0):
 spec=[prefer]+[i for i in range(len(families))if i!=prefer]
 i=next(j for j in spec if ord(text)in stock(j))
 face=fnt(i,int(size))
 a,b,c,d=pen.textbbox((0,0),text,font=face)
 pen.text((int(x-(c+a)*.5),int(y-(d+b)*.5)),text,fill=ink,font=face)
def jade():
 a=Image.new('L',(1024,1024))
 pen=ImageDraw.Draw(a)
 for k,c in enumerate('通靈寳玉'):print_glyph(pen,744-(k//2)*464,274+(k%2)*474,c,464)
 return a
def masks(ctx,index):
 a=jade()
 p=ctx.texture(a.size,1,data=a.tobytes(),dtype='f1')
 p.build_mipmaps();p.repeat_x=p.repeat_y=False;p.use(index)
 return p

def paper_masks(ctx,index):
 # Bleed margins preserve every brush stroke in the unpunctuated, right-to-left stanzas.
 atlas=Image.new('L',(2048,2048))
 pen=ImageDraw.Draw(atlas)
 words=[('無材可去補蒼天','枉入紅塵若許年','此係身前身後事','倩誰記去作竒傳'),('石頭記',),('滿紙荒唐言','一把辛酸淚','都云作者痴','誰解其中味'),('紅樓','入夢')]
 manuscript=json.loads((SRC/'literature.json').read_text(encoding='utf8'))['chapters'][0]['body']
 for k,lines in enumerate(words):
  for col,verse in enumerate(lines):
   if k!=3:assert verse in manuscript
   for line,c in enumerate(verse):
    x=(k%2)*1024+1024*(1.-(col+.5)/len(lines))
    y=(k//2)*1024+1024*(line+.5)/len(verse)
    if k==0:x=512+(1.5-col)*188
    size=[133,321,193,454][k]
    print_glyph(pen,x,y,c,size)
 # The title strip is a tall narrow block. Retain exact, unstretched proportions per glyph by
 # sampling only the central third of that quadrant at render time.
 p=ctx.texture(atlas.size,1,data=atlas.tobytes(),dtype='f1')
 p.build_mipmaps();p.repeat_x=p.repeat_y=False;p.use(index)
 return p


# The inscription faces follow original chapter text, including uncommon variant forms.
# A glyph remains square even on long paper strips. Atlas UV units = one full square.
def texts():
 return [
 (8,['不離','不棄']),(8,['芳齡','永繼']),
 (8,['通靈寶玉','莫失莫忘','仙壽恆昌']),(8,['一除邪祟','二療冤疾','三知禍福']),
 (5,['霽月難逢','彩雲易散','心比天高','身爲下賤']),
 (5,['可歎停機德','誰憐咏絮才','玉帶林中掛','金簮雪裡埋']),
 (5,['才自淸明志自高','生於末世運偏消','淸明涕送江邉望','千里東風一夢遙']),
 (5,['金陵十二釵又副册']),
 (5,['金陵十二釵正冊']),
 (34,['綵線難收面上珠','湘江舊跡已糢糊','窻前亦有千竿竹','不識香痕漬也無']),
 (34,['眼空蓄淚淚空𡸁','暗洒閒拋𨚫爲誰','尺幅鮫綃勞惠贈','呌人焉得不傷悲']),
 (45,['助秋風雨來何速','驚破秋𥦗秋夢續','抱得秋情不忍眠','自向秋屏挑泪燭','泪燭摇摇熟短檠','牽愁照眼動離情','誰家秋院無風入','何處秋𥦗無雨聲']),
 (5,['根並荷花一莖香','平生遭際實堪傷','自從兩地生孤木','致使香魂返故鄉']),(5,['金陵十二釵副冊']),
 (120,['說到辛酸處','荒唐愈可悲','由来同一夢','休笑世人痴']),
 (5,['二十年來辯是非','榴花開處照宫闈','三春怎及初春景','虎兎相逢大夢歸'])]
def tokens():
 return [
 (18,['杏帘招客飮','在望有山庄','菱荇鵝兒水','桑榆燕子梁','一畦春韭綠','十里稻花香','盛世無饑餒','何須耕織忙']),
 (18,['一畦春韭綠','十里稻花香']),
 (37,['孰謂雄才蓮社','獨許鬚眉','不教雅㑹東山','讓余𮌖粉耶']),
 (37,['半捲湘簾半掩門','碾氷爲土玉爲盆','偷來梨蕊三分白','借得梅花一縷魂']),
 (38,['毫端蘊秀臨霜冩','口角噙香對月吟','滿紙自怜題素怨','片言誰解訴秋心']),
 (63,['檻外人妙玉','恭肅遙叩芳辰']),
 (63,['檻内人寳玉','薰沐謹拜']),
 (34,['拋珠滾玉只偷潜','鎭日無心鎭日閒','枕上袖邊難拂拭','任他㸃㸃與斑斑']),
 (45,['誰家秋院無風入','何處秋𥦗無雨聲']),
 ]+texts()[9:]
def labels():
 entries=[(18,'體仁沐德'),(18,'蓼汀花溆'),(18,'花溆'),(18,'天仙寶境'),(18,'省親别墅'),(18,'苦海慈航'),(18,'顧恩思義'),(18,'大觀園'),
 (5,'太虛幻境'),(116,'真如福地'),(120,'蘭桂齊芳'),(120,'情天孽海'),(5,'金陵十二釵正冊'),(18,'瀟湘館'),(18,'怡紅院'),(17,'省親别墅')]
 for n,label in entries:
  yield n,list(label)
def sign_image(series=False):
 atlas=Image.new('L',(4096,4096))
 pen=ImageDraw.Draw(atlas)
 chapters=json.loads((SRC/'literature.json').read_text(encoding='utf8'))['chapters']
 for i,(n,lines) in enumerate(labels() if series=='arch' else tokens() if series else texts()):
  source=chapters[n-1]['body']
  if series=='arch':assert ''.join(lines) in source,(n,lines)
  side=max(max(map(len,lines)),len(lines))
  pitch=952/side
  for col,verse in enumerate(lines):
   assert verse in source,(i,n,verse)
   for j,c in enumerate(verse):
    x=(i%4)*1024+512+((len(lines)-1)*.5-col)*pitch*(1.32 if len(lines)<side-1 else 1.12 if len(lines)<side else 1.)
    y=(i//4)*1024+512+(j-(len(verse)-1)*.5)*pitch
    print_glyph(pen,x,y,c,pitch*.98)
 return atlas
def sign_masks(ctx,index,series=False):
 a=sign_image(series)
 p=ctx.texture(a.size,1,data=a.tobytes(),dtype='f1')
 p.build_mipmaps();p.repeat_x=p.repeat_y=False;p.use(index)
 return p

