"""The production voice roster. Values are cast decisions. Changing the book cannot reorder existing individual voices silently."""
from castbook import *
import sys
def code(n):return f"z{'m' if n<0 else 'f'}_{abs(n):03}"
# base, blend, basis points out of a hundred, pitch in cents, tempo, human direction.
roles=[
 (-14,-82,25,-20,1.055,'溫厚清朗，敘事沉著，收尾稍停'),
 (21,27,30,-28,.975,'輕柔清透，尾音留白，說到詩句更輕'),
 (2,7,22,-10,1.00,'溫潤端方，聲音靠前，起落從容'),
 (51,78,30,-35,1.025,'低穩雍容，字句舒展'),
 (28,59,30,-54,1.085,'落字明快，句尾乾淨，帶決斷'),
 (67,90,32,-12,1.115,'笑音爽朗，連句輕快，抑揚鮮明'),
 (3,46,37,-52,.993,'冷靜清亮，咬字乾淨，語尾淡'),
 (23,75,30,-4,.963,'輕緩內向，柔聲斷句'),
 (1,32,23,-44,.994,'清秀略冷，短句分明'),
 (39,28,29,-16,1.115,'明豔有鋒芒，收音俐落，笑裡藏話'),
 (93,72,15,64,1.015,'年幼、好奇，輕聲問話'),
 (22,51,22,-82,.998,'低柔持重，語氣平和，有分寸'),
 (27,3,27,-35,.975,'柔婉含蓄，氣息細，話有餘韻'),
 (-95,-45,31,45,1.02,'少年清朗，說話親切，情急時有起伏'),
 (90,74,31,0,1.09,'明亮微脆，直率，不拖尾'),
 (8,2,33,-5,1.015,'和軟細密，說話穩而貼近'),
 (43,70,28,-30,1.03,'清甜明淨，讀詩時輕快'),
 (7,36,26,25,1.065,'溫和爽利，節奏輕盈，語氣有分寸'),
 (19,40,25,-62,.99,'蒼潤慈和，停頓安穩，有長輩的威儀'),
 (-64,-15,29,-28,1.045,'低沉有力，斷句嚴謹'),
 (40,71,33,-70,1.08,'有年歲的爽快笑音，句尾略揚'),
 (99,6,31,-29,.994,'沉靜復有距離，句子壓得穩'),
 (6,94,33,-60,.993,'溫和寬厚，字音圓熟'),
 (-12,-68,35,5,1.09,'利落圓滑，語句轉折快'),
 (-31,-35,27,6,1.012,'溫雅中年，遲疑處略長'),
 (-15,-56,28,-17,1.085,'清楚沉著，略帶官腔'),
 (-52,-31,22,-34,.999,'蒼勁渾厚，遙遠而篤定'),
 (-20,-37,27,-138,1.04,'略帶沙礫，悠然戲謔'),
 (32,21,21,27,1.071,'清亮親近，話趕得緊'),
 (24,44,35,-9,1.063,'伶俐乾脆，話裡有韌性'),
 (46,79,25,24,.964,'低迴透亮，安靜，帶一點氣聲'),
 (38,93,17,68,1.028,'輕而短的童音，與成年香菱分開'),
 (-53,-33,25,35,.997,'澄澈從容，聲量收斂')
]
# The last appearance of the historical author is a disembodied line. No portrait is assigned.
support=[
 [48,-29,18,59,-9,5,77,88],
 [-96,-98,-66,-58,-45,-82,94,-34],
 [49,-91,17,-50,-41,86,-30,19],
 [-55,83,76,-54,-63,60,72,87],
 [70,78,-33,-35,47,42,-16,-62],
 [-50,36,-65,-80,-89,-25,51,-98],
 [-68,75,22,-10,84,-61,-63,-100],
 [-37,-29,-31,78,-95,94,-14,-34],
 [40,-56,18,-96,60,73,17,46],
 [85,-89,-81,-20,-9,-54,-45,-65],
 [-41,-64,-66,19,6,-80,99,47],
 [49,-58,-55,-57,84,76,5,21]]
old={42,47,56,68,71,78,79,80,88,89,91,95,97,104,108,114,115,116,117,119}
youth={38,39,40,51,52,59,60,61,63,73,75,87,93,102,103,110,113,125,126,128}
for j,z in enumerate(sum(support,[]),33):
 assert (z<0)==(category(j)=='m'),(j,z,ALL[j])
 group=([19,46,40,51,22]if j in old else [23,1,27,78,32,24,5,71,60,93]if j in youth else [28,39,5,46,3,17,94,22,26,48,2,84,36,67,4,49])if z>0 else ([-64,-20,-31,-52,-35]if j in old else [-13,-63,-41,-10,-61,-45]if j in youth else [-11,-12,-31,-57,-14,-58,-68,-35,-37,-29,-55,-100,-62])
 group=[n for n in group if n!=z]
 other=group[(j*37+abs(z))%len(group)]
 pct=22+(j*31)%21;shift=(j*43)%90-45+(-66 if j in old else 49 if j in youth else 0)
 tempo=round(1.+((j*29)%97)*.001,3)
 note=('年長，收聲穩重'if j in old else '年輕，聲音輕快'if j in youth else '字音圓潤，語氣自然' if z>0 else '敘話清晰，斷句俐落')
 if j==76:note='卷末書外的一聲，僅以聲音出現'
 roles.append((z,other,pct,shift,tempo,note))
def pack():
 out=[]
 for i,(base,mix,percent,cents,rate,note)in enumerate(roles):
  assert category(i)==code(base)[1]==code(mix)[1]
  t={code(base):(100-percent)/100,code(mix):percent/100}
  unique=sorted((k,w,sha(KOKORO/'voices'/(k+'.pt')))for k,w in t.items())
  key=hashlib.sha256(json.dumps(unique).encode()).hexdigest()
  out.append(dict(id=i,name=ALL[i],weights=t,cents=cents,rate=rate,hash=key,direction=note))
 assert len({x['hash']for x in out})==len(out)==len(ALL)
 return out
if __name__=='__main__':
 out=pack()
 save(ROOT/'identity.json',out);print('voices',len(out))

