"""The spoken track may use modern readings. The book and displayed quotes keep the witnesses."""
from castbook import *
import re,collections,os
os.environ['HF_HUB_OFFLINE']='1'
os.environ['TOKENIZERS_PARALLELISM']='false'
import opencc
cc=opencc.OpenCC('t2s')
pairs="""㑹會 㓜幼 㕔廳 㣲微 㨂揀 㨿據 㫁斷 㫖旨 㮣概 㵼瀉 㸃點 㾗痕 䕶護 䧟陷 𠋣倚 𠻳嗽 𡍼塗 𡚁弊 𡚱妃 𡨚冤 𡬶尋 𡶶峰 𡸁垂 𢊊庵 𢌞回 𢍉畀 𢡖慘 𣩵殯 𣰇絨 𣲖派 𤓰瓜 𤕤爽 𤣥玄 𤨔環 𤲅庵 𤼵發 𥂀盟 𥂁鹽 𥙊祭 𥦗窗 𥪡豎 𦂳緊 𦂶綺 𦗟聽 𦘏聽 𦥝舀 𦵏葬 𧄇蘅 𧇊虧 𨂍跨 𨉁晃 𨒖迎 𨔛遞 𨚫卻 𨯳鑿 𪾶睡 𫎇蒙 𫎣贏 𫝑勢 𫝗厚 𬋩管 𬒽裙 𭔃寄 𭙌餘 𭟼戲 𭣣收 𭧂暴 𭭎款 𭮀死 𭺾畢 𮅕算 𮌖脂 𮗜覺 𮟃還 𮪍騎 媧媧 晩晚 厺去 嚈咽 聼聽 聦聰 甞嘗 糢模 佀似 㠯以 徧遍 𤇄閃 䌷綢 㴋瀟 囬回 竒奇 呌叫 壊壞
囘回 麽麼 衆眾 傢家 喫吃 妳你 况況 叚段 才才 寳寶 鳯鳳 纔才 輙輒 徃往 眞真 卽即 牀床 靑青 諠喧 閙鬧 菴庵 蒙蒙 盃杯 尙尚 淸清 氣氣 黙默 隠隱 窻窗 衞衛 兎兔 歩步 埀垂 汚污 裡裏 丢丟 叧另 斷斷 却卻 説說 砲炮 捲卷 婬淫 男男 嵗歲 縂總 厠廁 畵畫 嫰嫩 朶朵 醫醫 念念 賖賒 喒咱 頥頤 牋箋 眞真 節節 譲讓 敎教 比比 笑笑 梳梳 匳奩 槅隔 録錄 糓穀 絲絲 銱吊 稁稿 鎻鎖 嘆嘆 綉繡 㝷尋 汝汝 諠喧 後後 廵巡 托託 鰥鰥 浄淨 鬪鬥 奩奩 搃總 蟬蟬 帋紙 圎圓 白白 窓窗 甯寧 别別 萬萬 復復 覧覽 幾幾 賔賓 呉吳 黄黃 説說"""
table={k[0]:k[1]for k in pairs.split()}
table.update({'…':'，','—':'，','\n':'，','\r':'','　':'','「':'','」':'','『':'','』':'','《':'','》':'','、':'，','；':'，','：':'，'})
def normalize(s):
 a=unicodedata.normalize('NFKC',s)
 a=''.join(table.get(c,c) for c in a)
 a=cc.convert(a).replace('𤇄','闪').replace('䌷','绸').replace('㴋','潇')
 a=re.sub(r'\s+','',a)
 a=re.sub(r'\.{2,}','，',a)
 a=a.replace('著','着').replace('着作','著作').replace('显着','显著').replace('着名','著名')
 a=re.sub(r'[,，:：;；]{1,}','，',a)
 a=re.sub('([。？！!?])[，。]+',r'\1',a)
 return a.strip('，')
@lru_cache(None)
def converter():
 from misaki.zh import ZHG2P
 from pypinyin import load_phrases_dict
 g=ZHG2P(version='1.1',en_callable=lambda s:'')
 hints={'宝钗':'bǎo chāi','薛宝钗':'xuē bǎo chāi','林黛玉':'lín dài yù','贾宝玉':'jiǎ bǎo yù','贾母':'jiǎ mǔ','贾政':'jiǎ zhèng','贾府':'jiǎ fǔ','贾家':'jiǎ jiā','宝二爷':'bǎo èr yé','大观园':'dà guān yuán','太虚幻境':'tài xū huàn jìng','王熙凤':'wáng xī fèng','贾琏':'jiǎ liǎn','贾雨村':'jiǎ yǔ cūn','贾元春':'jiǎ yuán chūn','贾探春':'jiǎ tàn chūn','贾迎春':'jiǎ yíng chūn','贾惜春':'jiǎ xī chūn','薛蟠':'xuē pán','李纨':'lǐ wán','紫鹃':'zǐ juān','绛珠':'jiàng zhū','绛珠仙草':'jiàng zhū xiān cǎo','神瑛':'shén yīng','宁国府':'níng guó fǔ','无稽崖':'wú jī yá','甄士隐':'zhēn shì yǐn','香菱':'xiāng líng','青埂峰':'qīng gěng fēng','薄命':'bó mìng','还泪':'huán lèi','偿还':'cháng huán','还他':'huán tā','还你':'huán nǐ','还债':'huán zhài','还清':'huán qīng','薛姨妈':'xuē yí mā','大夫':'dài fu','夫人':'fū rén','奶奶':'nǎi nai','丫鬟':'yā huan','姥姥':'lǎo lao','小厮':'xiǎo sī','长辈':'zhǎng bèi','林姑娘':'lín gū niang','阿弥陀佛':'ē mí tuó fó','咱们':'zán men','怡红院':'yí hóng yuàn'}
 load_phrases_dict({k:[[p]for p in v.split()]for k,v in hints.items()})
 return g
def phrase(text):
 norm=normalize(text)
 norm=norm.replace('刘老老','刘姥姥')
 from prosody import diction
 ph=diction(norm,converter()(norm)[0])
 return norm,ph
def lines():
 for i in range(len(NAMES)):yield f'P{i:02}',i,invitation(i)
 for b in BEATS:
  stem=f"{b['n']:03}-{b['ordinal']:02}"
  yield stem+'-N',0,b['setup']
  yield stem+'-Q',speaker(b),b['quote']
  yield stem+'-F',0,b['after']
  for v in b['roles']:yield stem+f"-P{v['id']:02}",player(v['id'],b),v['voice']
def preprocess():
 db={};vocab=json.loads((KOKORO/'config.json').read_text(encoding='utf8'))['vocab']
 issues=[];counter=collections.Counter();deviations=set()
 for k,i,s in lines():
  try:
   text,ph=phrase(s);extras=set(ph)-vocab.keys()
   db[k]=[i,s,text,ph]
   if extras or len(ph)>503 or len(ph)<2:
    issues.append([k,text,ph,''.join(sorted(extras))])
    counter.update(c for c in ph if c not in vocab)
  except Exception as ex:
   issues.append([k,s,'error',repr(ex)])
  if len(db)%750==0:print('PROCESSED',len(db),len(issues),flush=True)
 save(ROOT/'speech/reading.json',db,indent=None)
 save(ROOT/'qa/reading_issues.json',issues)
 print('TOTAL',len(db),len(issues),max(len(x[-1])for x in db.values()),counter.most_common(22))
if __name__=='__main__':preprocess()
