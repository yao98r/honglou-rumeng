# 園子蓋到哪裡了

**陳耀川（CHEN YAO CHUAN）　｜　星海奧拓 StarSea　｜　天河菁英超級聯盟**  
[回到首頁](README.md)　·　[原始碼導覽](SOURCES.md)　·　[English](#journal)

## 開發手記 01　學測前，給自己出了一道跨科題

我在正心中學念高中。別人的國文題可能是「請根據本文，說明人物心情」。我給自己出的題是「請根據本文，從這裡走到瀟湘館」。而且不能穿牆。

做著做著，國文考到了空間，空間又考到了程式。光是要讓人跟著主角跨過門檻，鏡頭擺在哪裡就得試好幾次。好不容易進了門，還要回頭確認出去的路沒被自己堵死。這是一個人做遊戲特別麻煩的地方。昨天負責蓋牆的我，今天得向負責找路的我解釋，為什麼這裡多了一堵牆。

### 我想放進學習歷程的三件事

**一、小說裡只寫了「走進去」，我要把中間那段路找出來。**  
我先找出人物從哪裡來、經過什麼、在哪裡停下。這些關係能約束路線，卻不能直接給出院落尺寸。於是我把原文能確認的線索、清代建築與器物參考、為了讓人走得通所做的推想分開記。新版驗收除了看畫面，還要開地圖、選路、走動、存檔，重讀後看自己站在哪裡。

**二、玩的人想看園子，鏡頭卻一直在拍後腦勺。**  
曾經試過細做人臉和頭髮，也試過讓人跟著光點走。最後遊園留下輪廓很淡的背影，讓人知道自己正往哪裡走。人物的眼神、衣飾和表情留到劇情影片裡看。這個取捨得用行走畫面驗證，光看一張人物定妝照，很難知道走路時能不能看清前方。

**三、旁白多停一口氣，下一句話就可能來不及了。**  
第四十五回，雨越下越急，黛玉取了一盞燈。拿同一段文字試製，兩次朗讀分別長 10.71 秒和 13.44 秒。單聽後者，換氣更清楚。放回原有鏡頭，卻多出了 2.73 秒。我要找出哪些地方值得停、哪裡可以把時間還給人物。把旁白、角色對話和畫面各自保存，才能在更換聲音時保住上一版。

### 有時候，翻譯還會把中文的錯抓出來

第六十四回，誰題了《五美吟》？劇本敘事裡是寶玉，旁邊的一行提示卻寫成寶釵。做中英對讀時才發現兩處矛盾。回查程甲本，先開口提議、接著提筆寫下的都是寶玉。寶釵接下去講的是詠史詩如何翻出新意。我把提示改了，也把這次查證留下來。

### 為什麼分批推送

學習歷程還在寫。我想把當初的問題、試錯、改動和實測畫面連起來，讓人有辦法判斷每個決定到底有沒有用。部分程式仍在修改，影片和英譯逐批驗收，還有些工具與資產只有使用權。這裡會先放能公開閱讀的原創程式與說明。推送完成一批，不等於遊戲整部完成。可以引用的範圍請先看[權利聲明](LICENSE.md)。

## 開發手記 02　為什麼測試說能回正，我按了卻沒反應？

試著想像一場考試。老師要我從正門走進屋，我從屋裡開始作答，還交了一張到達終點的照片。第一次測鏡頭，就有點像這樣。

那次測試直接叫遊戲執行「回正」。鏡頭確實動了，測試也過了。可是一查輸入表才發現，X、Home 和滑鼠中鍵根本還沒接到動作。這下連考卷哪裡出錯，都得自己改。

補上按鍵後，測試改從 UE5 的玩家輸入系統送出按下和放開事件。從園門走到吳貴住處，途中轉頭看景，進屋看鏡頭能不能縮近，再試中鍵和 Home。最後重讀一次偏好，才知道 X 的選擇有沒有留下來。

這次有 **6.3 astra 助力**。這段過程我會留在學習歷程裡。下次寫「測試通過」之前，我要先多問一句，玩家是怎麼走到這一步的？

## 接下來，去瀟湘館避一場雨

| 準備中的更新 | 預告要看的地方 | 公開前怎麼查 |
| --- | --- | --- |
| 雨夜送燈 | 雨聲裡，寶玉為何又折了回來 | 比對鏡頭、口白、換氣和燈亮起的時間，單獨調低旁白再聽一次 |
| 繁中與英文 | 同一條路、同一個人，換一種語言 | 在地圖、情榜和字幕中切換語言，重開遊戲核對偏好與存檔 |
| 逐段對讀 | 看看「寶玉」何時是人、何時是玉 | 比對一百二十回的章回、段落和詩行，記錄容易混淆的名字 |
| 後續遊園 | 從院子進屋再沿原路出來 | 走過門檻、轉身、靠牆、存讀，查看遮擋和可通行範圍 |

這些是接下來要交的功課。至於學測，如果大學願意給「會蓋大觀園」一點點加分，我現在就可以開始畫宿舍平面圖。

**寫在交卷以前**　最近課業、學測和園子一起趕進度，我回信可能慢一點。歡迎各大專院校及國立故宮博物院寄信到 [stu310111@shsh.tw](mailto:stu310111@shsh.tw)。依[引用規則](LICENSE.md)註明 陳耀川（CHEN YAO CHUAN）、作品名與原始來源就能引用適當片段，免申請。禁止改作、另行散布及冒名。學測結束後才會開始處理額外的授權洽詢。

<a id="journal"></a>
## Development journal · A question I set myself

I’m a high school student in Taiwan. A literature exam might ask how a character feels in this passage. My version of the question is “Can you get to Bamboo Lodge from here without walking through a wall?”

I’m documenting three decisions for my learning portfolio. First, the order in which rooms appear in a novel helps me plan a route, but it leaves many dimensions open to interpretation. Second, a detailed character can obscure the very garden you came to see. I kept a faint silhouette for walking and saved the faces for films. Third, taking a breath has a cost. Two readings of the same rain scene ran for 10.71 and 13.44 seconds. Finding room for those 2.73 seconds means listening to the rain and the next speaker as well as the narrator.

Translation also caught a mistake in a Chinese cue. In Chapter 64, Baoyu proposes and writes the title of Daiyu’s five poems. Baochai comments on the poetry. I corrected the cue after checking the passage.

The next preview follows Baoyu back to the door in the rain. I’m also testing language preferences across a restart, checking paragraph alignment and walking through the same door in both directions. The source will be posted in reviewed batches while I document the work and prepare for my exams. No release date has been set.
