"""Original supporting-role plates. No plates for a historical author, who is heard offscreen."""
from castbook import *
import sys
def prompt(k,rows):
 ref=W/'anti/players'
 subjects='\n'.join((f'上排自左起' if j==0 else f'下排自左起' if j==4 else '')+f'第{j%4+1}格：'+r+'。'for j,r in enumerate(rows))
 p=ref/f'group{k:02}.md'
 p.write_text(f"""現在請用已登入的 Antigravity 內建一般方案圖像生成工具完成一張原創寫實定妝合照，供《紅樓夢》遊戲劇情影片用。若可選用 Nano Banana 3 就用它，無法選擇用預設並回報實際顯示版本，無顯示就說不明。不購點，不動用額外付費，不改帳號或設定，不安裝，不讀其他目錄的私人檔案，不聯絡他人。不外傳到第三方，僅使用這個帳號內建圖像工具。只呼叫一次生圖，不用程式拼合或繪畫。傳入本目錄 lighting.png 作為攝影、妝髮、構圖參考，不要照抄任何一張臉。
Create ONE 3:2 landscape (if possible 3072x2048) cinematic photoreal casting contact sheet consisting of exactly EIGHT individual 3:4 passport-style perfectly frontal portraits, equally sized, cropped and aligned precisely in TWO ROWS and FOUR COLUMNS, edge to edge. NO lettering, no spacing or borders, no numbers. Same muted pale gray backdrop as reference, all eyes gazing straight at camera and level, soft big-window light from camera left, true lens detail, natural skin pores, individual strands, good-looking but eight completely different original fictional Chinese people. Neutral relaxed closed lips. Center the face at x=50% of EACH cell, both ears visible, face occupies 78 percent of its cell width. Frame from slightly above the hairline to just below the entire fully closed high collar, chin at 76 percent downward. All in refined and believable mid-Qing China costume, dark hair combed back, natural brows, subtle period makeup where appropriate, period updos, no hats, no obstructions. Fully clothed to neck. No resemblance to any actual person, celebrity, adaptation or previous cast. Each must have unique features, avoid repetitions. No animation, no illustration, no digital painting or 3D rendering.
{subjects}
將原始生成結果直接複製或保存到這一個工作夾 group{k:02}.jpg，若副檔名應為 png 或 webp 則用正確名稱。只需簡短回報實際路徑、參考圖是否成功傳入、模型版本是否可見。不要修改本資料夾下的任何其他檔案。
""",encoding='utf8')
 print(k,p.name)
groups=[
['仙女，成年女子，清麗沉靜的杏眼，淺青素絲衣','何三的同夥，三十餘歲男子，小臉高顴骨，舊褐色短衣','侍女，成年女子，柔和細眉，藕粉色素領','侍書，成年女子，眼神聰慧，小圓臉，湖綠色細布衣','倪二，三十四歲壯漢，濃眉且有淺絡腮鬍，靛青衣','傳話丫頭，成年女子，細長眼，嫩橘衣','傻大姐，年輕成年女子，圓潤秀氣，單純溫暖，淡黃色衣','入畫，年輕成年女子，鳳眼鵝蛋臉，微翹鼻尖，霜青布衣'],
]
if __name__=='__main__':
 for k,row in enumerate(groups,1):
  assert len(row)==8
  prompt(k,row)

