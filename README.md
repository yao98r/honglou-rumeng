<div align="center">

# 紅樓入夢

**《紅樓夢》場景重現**  
*A Dream of Red Mansions · Recreating the world of Dream of the Red Chamber*

**陳耀川（CHEN YAO CHUAN）　｜　星海奧拓 StarSea　｜　天河菁英超級聯盟**

一人開發　／　Unreal Engine 5.9　／　正心中學數理實驗班高二  
**6.3 astra 助力**

**[下載純遊園版 v8 · Windows 64 位元 · 繁體中文與 English](https://github.com/yao98r/honglou-rumeng/releases/tag/free-roam-v8)**<br>
離線遊玩，下載共 2.73 GB。園裡有腳步、風聲和雨聲。人物影片、對白與旁白由劇情版另行製作。<br>
[English download and controls](#english)　·　[v8 更新與測試](UPDATES.md#v8-zh)

在下載頁的 **Assets** 下載 **.001 至 .011 全部 11 個分卷**，放進同一資料夾，保留檔名。可用 SHA256SUMS.txt 核對下載。用 [7-Zip](https://www.7-zip.org/) 只解壓 .001，其餘 10 卷會自動讀取。<br>
閱讀隨附的授權說明，保留解壓後的資料夾結構，開啟 `Honglou.exe`。<br>

**想用第一人稱遊園？** 入園按 **V**，或按 **Esc** 選「第一人稱遊園」。視線裡的背影會消失，用滑鼠或方向鍵轉頭，**A、D** 左右平移。想找回背影，按 **Esc** 選「切回第三人稱」。在暫停選單按 **V** 也會切換視角並直接回園。一般啟動會沿用上次視角。想直接以第一人稱啟動，可執行 `Honglou.exe -FirstPerson`。

第一次入園，按 **Esc → 遊園路線 → 曲徑通幽 → 開始循路**。按 **F** 就能停下來。想先看瀟湘館，按 **M** 選地名，再按 **T**。

**歡迎各大專院校及國立故宮博物院洽詢**　[stu310111@shsh.tw](mailto:stu310111@shsh.tw)  
**信箱勘誤**　我把大觀園的路標做進了遊戲，結果先把自己的信送錯了門。🥲  
~~`stu310111@gmail.com`~~　→　~~`310111@shsh.tw`~~　→　**[stu310111@shsh.tw](mailto:stu310111@shsh.tw)**  
如果你已經寄過信，麻煩再寄到最後這個地址。要是因此錯過了你的來信，真的很抱歉。  
**原創程式碼採 [MIT 開源授權](LICENSE.md)，可修改、散布、商用，免申請。** 請保留含作者、作品及來源的版權行與授權全文。[其他內容可署名引用，免申請](RIGHTS.md)。  
備考期間回信較慢。[學測結束後開始處理額外授權洽詢](#contact)。  
*Original code is open source under [MIT](LICENSE.md). Keep the copyright and license notice. [Other works](RIGHTS.md#english) have separate terms.*

[完整企劃與更新承諾](ROADMAP.md)　·　[更新紀錄](UPDATES.md)　·　[開發手記](NOTES.md)　·　[多語名稱](#names)　·　[English](#english)　·　[原始碼導覽](SOURCES.md)　·　[引用與權利](RIGHTS.md)　·　[聯絡我](#contact)

</div>

> 第四十五回，秋雨落在瀟湘館外。寶玉穿了蓑衣要走，黛玉從書架上取下一盞玻璃繡球燈。  
> 我想讓你在讀到這裡時，能闔上書，自己走一趟那段夜路。

這是一款從《紅樓夢》程甲本一百二十回出發的 3D 宅園漫遊與敘事遊戲。你可以沿著水面找一座橋，從橋邊轉進院子，再穿過房門，回頭看看來時的路。書裡寫得清楚的地方循著原文做，留白處參照清代建築和器物補足。園子的格局包含推想，讀者可以回到原文，看看自己心中的大觀園有何不同。

**© 2026 陳耀川（CHEN YAO CHUAN）**　[程式碼 MIT 授權](LICENSE.md)　·　[素材與引用規則](RIGHTS.md)

## 做這座園子的人

我是 **陳耀川（CHEN YAO CHUAN）**，正心中學的高中生。《紅樓入夢》的開發團隊只有一個人，就是我。程式、美術、翻譯與聲音製作有 AI 工具協助。這是我的個人作品。

最難畫的線，是從一扇門走到另一扇門。小說寫人掀簾進去，接著就能說話。我卻得先想清楚簾子掛在哪面牆、進門能看見誰的座位，還有鏡頭跟進去時，會不會一頭撞上門框。

還有一件比穿牆更讓我緊張的事。

> 賈府的門，我一扇一扇修到能進去了。學測快到了，我連自己能進哪間大學的門都還不知道。  
> 最怕最後大觀園蓋完了，我卻沒學校念。  
> 想說先來拋磚引玉。磚我已經鋪滿大觀園了，玉也在寶玉身上。**請問哪間大學願意把我錄取，讓我有個地方寫續集？**  
> 宿舍不用太大。我試過了，蓋一座大觀園真的很累。

<div align="center">

<img src="media/jade.png" width="760" alt="通靈寶玉讀書讀到暈、扛磚蓋園子、等錄取通知、終於蓋好一座亭子">

**學測範圍也太大了吧 😵‍💫　｜　先搬磚　｜　拜託錄取我 🥹　｜　蓋好了！一座亭子。**

</div>

[讀開發手記，看看一盞燈怎麼牽動一整段戲 →](NOTES.md)

<a id="contact"></a>
## 引用方式與洽詢

**歡迎各大專院校及國立故宮博物院來信交流。** 如果您對古典文學、園林空間、文物考證或數位展示有興趣，我很想聽聽您的看法。

最近我白天要上課，還得準備學測。大觀園裡可以存檔，考場上可沒有讀檔重來，所以這陣子真的很忙，回信可能會慢一些。

**想拿園子的尋路程式做自己的遊戲？歡迎。** 可以修改、整合、重新發布或商用。複製程式或使用實質部分時，請附上完整 [LICENSE.md](LICENSE.md)，裡面已經寫好我的名字、作品名與網址。不用等我考完學測，也不用公開你的程式。以下是報告或文章的署名範例。

> 陳耀川（CHEN YAO CHUAN），《紅樓入夢》，星海奧拓 StarSea、天河菁英超級聯盟，來源 [github.com/yao98r/honglou-rumeng](https://github.com/yao98r/honglou-rumeng)。

要引用手記、企劃或美術等非程式內容，請依[其他內容的使用方式](RIGHTS.md)註明出處。這些素材有各自的權利範圍。

**學測結束後，我會開始處理超出上述範圍的授權洽詢。** 可以先來信寫明用途、檔案、版本和預計刊載處。額外授權須另獲書面同意。

**聯絡陳耀川（CHEN YAO CHUAN）**　[stu310111@shsh.tw](mailto:stu310111@shsh.tw)

### 條款是誰寫的？

我在正心中學念**數理實驗班高二**。我這學年的課表沒排社會課，法律條文我真的不熟。讀到「第幾條第幾項」，我的第一個反應還是找已知條件，看看能不能列方程式。🫠

我決定開放範圍，再請 **ChatGPT（Codex）代筆撰寫**使用說明與引用規則。程式碼採用 MIT 標準授權原文。說明未經律師審閱。

## 經過一番天人交戰，我改了兩件事

第一件，是到底要把門開多大。

一開始，想到自己一邊準備學測、一邊把大觀園蓋出來，我很怕哪天打開別人的學習歷程，發現我也在裡面。準確一點說，是園子在裡面，我的名字不見了。🥲

可是換個角度想，如果有同學只想在報告裡放幾行程式碼，還得寄信等另一個高中生考完學測，搞不好他先畢業了。

**經過一番天人交戰，我把程式碼開源了。** 當初要先來信，後來開放署名節錄。現在連尋路程式也可以帶走，記得把附有出處的授權檔一起帶上。至於我能不能找到大學的門，還得看學測。

| | [原版本，僅供回顧](https://github.com/yao98r/honglou-rumeng/blob/82d21a23ddb1a3c0944a1e04e645961aec54b878/LICENSE.md) | [現版本，以這份為準](LICENSE.md) |
| --- | --- | --- |
| 引用與使用程式碼 | 原先要求事前取得書面同意 | **MIT 開源，保留版權行與授權全文即可** |
| 學測前 | 引用申請先收件，等學測後處理 | 一般署名引用現在就可以，只有額外授權洽詢需等學測後處理 |
| 修改、散布、商用 | 未開放 | 程式碼均可，非程式素材見[範圍說明](RIGHTS.md) |

第二件，是玩家該用誰的眼睛看園子。

| 企劃 | 最初的原型與中途試作 | 現在採用的方向 |
| --- | --- | --- |
| 園子 | Godot 第一人稱步行原型 | UE5.9 按 V 切換第一、第三人稱，第三人稱保留朦朧背影 |
| 人物 | 試過寫實及動漫角色模型，也試過光點 | 遊園留模糊人形，故事人物用固定的寫實定妝與影片呈現 |
| 故事 | 先做純遊園 | 保留獨立純遊園版，另做可選情榜視角、依章回指引前進的故事版 |
| 語言 | 繁體中文 | 遊園可切換中英介面、地圖與原著對讀。製作中的劇情採中文原聲與中英字幕 |

想知道哪些已做、哪些還在工地，請看[完整企劃](ROADMAP.md)和[更新紀錄](UPDATES.md)。

## 為什麼目前只公開部分原始碼？

我還在寫學習歷程，也還沒把各階段的成果整理、測試和推送完。我想留下讓人看得懂的過程。譬如一張好看的園景圖，說不清楚玩家為什麼會卡在門口。把失敗的路線、修改的理由和再走一次的結果排在一起，才看得出來我在這裡學到了什麼。

我把目前能公開的原創程式碼以 MIT 授權釋出。遊戲用到的引擎、字型、聲音模型和參考資料各有使用條件，我不能替別人授權。後續會分批補上驗證過的內容。

## v8　今天想走到瀟湘館，還是先去聽雨？

我很喜歡從沁芳亭一路走到瀟湘館。不過，假如你剛讀到第四十五回，想知道黛玉房裡的書架擺在哪裡，總不能要你先替我走完一趟園子。

按 **M** 打開輿圖，搜尋「黛玉臥房」或 **Daiyu's Bedroom**，點選結果，再按 **T**。初次也能直接進房。按 **Y** 選 **5 細雨**，再按 **Y** 回園，接著按 **J** 翻原著。想比對英文，閱讀時按 **B**。至於書架究竟該擺在哪面牆，歡迎拿原文來和我討論。

| 想做的事 | 操作 |
| --- | --- |
| 找路、選樓層 | **M** 打開輿圖，拖曳移圖，滾輪縮放，**Tab** 換層。可查地名、別名或回次。 |
| 直接到場 | 選景點或房間，也可按住 **Shift** 點選安全落腳處。點「直接傳送」或按 **T** 即可。傳送會記錄到訪，步行里程維持原值。 |
| 沿途慢慢走 | 圖上選好去處，按 **Enter** 看指引或按 **F** 自動循路。途中再按 **F** 停步。**WASD** 行走，按住 **Shift** 快走，**E** 開門窗或坐下。 |
| 看園子，也看屋裡 | **V** 切換第一、第三人稱。第一人稱看不到背影。第三人稱開啟自動視角時，輕按 **A、D** 側移，按住轉向。**C**、**Home** 或滑鼠中鍵回正，**X** 切換跟隨。 |
| 換天氣 | **Y** 開啟「四時風物」。**1** 隨景、**2** 晴朗、**3** 陰天、**4** 薄霧、**5** 細雨、**6** 大雨、**7** 飛雪、**8** 自然變化。再按 **Y** 返回。 |
| 切換語言、翻書 | 行走或暫停時按 **L** 切換繁中與英文介面。**J** 查附近原文，讀小說時按 **B** 輪換中文、英文和中英對讀。 |
| 調整設定、留景與存檔 | 離開輿圖，行走時按 **T** 開啟設定。**P** 留景，**F12** 拍無字畫面。**F5** 更新自動記錄，**F6** 手動存檔，**F9** 讀取。 |

「自然變化」每隔 90 秒遊園時間換一次天氣。打開選單、輿圖、書冊或留景時，計時暫停。雨停後可以低頭看看石板，它會慢慢乾。

## 目前可以走到哪裡

| 內容 | 目前進度 |
| --- | --- |
| [純遊園版 v8](https://github.com/yao98r/honglou-rumeng/releases/tag/free-roam-v8) | Windows 離線遊園，繁中與英文共用同一份下載。九條遊線、兩種視角、地圖選點、天氣、閱讀、留景和存讀檔都在這一版。 |
| 景點與室內 | 輿圖有 1,292 個場址和 2,056 筆房間索引，共 3,348 個去處。數字包含同一宅院裡的不同房間和樓層。 |
| 原著對讀 | 程甲本 120 回，3,304 組中英段落、157 則譯註。英文為 AI 協助試譯，仍在逐句校讀。 |
| 情榜與劇情 | **仍在本機製片，尚未發布。** 企劃有全書主線與 17 個人物視角。長輩只在故事裡登場。旁白、對白保留中文原聲，影片中按 **U** 切換繁中、英文字幕。英文配音計畫已取消。 |
| 公開原始碼 | [原始碼導覽](SOURCES.md)收錄部分專案程式與製作筆記。要遊玩請從上方下載頁取得 Windows 版。僅有本庫的檔案無法建置完整遊戲。 |

## 我會繼續更新這座園子

學測前進度可能有快有慢。我會把每一批改動、實測範圍和沒做成的事都寫進[更新紀錄](UPDATES.md)。先前有幾個按鍵漏測了，[開發手記](NOTES.md)留下了這段經過。

- **園子**　沿九條遊線重看窄門、樓梯、窗邊陳設和視線遮擋。換個季節與時辰，再看雨雪、草木和水面。
- **原著**　繼續校讀英譯，核對地名、人物稱謂、詩句和章回出處。
- **故事**　從瀟湘館雨夜送燈、劉姥姥赴宴和黛玉焚稿，逐場核對定妝、中文聲線、環境音、字幕時機與下一步指引。
- **交付**　遊園與劇情分開驗收，檢查 Windows 離線啟動、存檔相容和效能。劇情版的發布日期還沒定。

**[查看完整企劃與驗收方式 →](ROADMAP.md)**　·　[本次實測](UPDATES.md#v8-zh)　·　[程式與其他內容的使用方式](RIGHTS.md)

<a id="names"></a>
## 世界各地怎麼稱呼這座園子

以下為遊戲各語暫譯名與簡介。**遊園版支援繁體中文與英語**，其他語言先提供作品介紹。

| 語言 | 作品名稱 | 內容 |
| --- | --- | --- |
| 繁體中文 | 紅樓入夢 | 走進《紅樓夢》裡的宅院與園林。 |
| 简体中文 | 红楼入梦 | 自由漫游《红楼梦》中的宅院与园林。 |
| English | A Dream of Red Mansions | Walk the gardens and courtyards of *Dream of the Red Chamber*. |
| 日本語 | 紅楼の夢へ | 『紅楼夢』の屋敷や庭園を自分の足で巡る旅。 |
| 한국어 | 홍루의 꿈속으로 | 《홍루몽》 속 저택과 정원을 자유롭게 거닐어 보세요. |
| Français | Dans le rêve des pavillons rouges | Parcourez les jardins et les demeures du *Rêve dans le pavillon rouge*. |
| Español | Un sueño entre pabellones rojos | Recorre las mansiones y los jardines de *Sueño en el pabellón rojo*. |
| Deutsch | Ein Traum in roten Gemächern | Entdecke die Höfe und Gärten aus dem Roman *Der Traum der roten Kammer*. |

<details>
<summary>製作中的情榜十七人與園中地名　·　Planned story perspectives and garden locations</summary>

| 情榜 | English | 情榜 | English |
| --- | --- | --- | --- |
| 林黛玉 | Lin Daiyu | 薛寶釵 | Xue Baochai |
| 賈元春 | Jia Yuanchun | 賈探春 | Jia Tanchun |
| 史湘雲 | Shi Xiangyun | 妙玉 | Miaoyu |
| 賈迎春 | Jia Yingchun | 賈惜春 | Jia Xichun |
| 王熙鳳 | Wang Xifeng | 賈巧姐 | Jia Qiaojie |
| 李紈 | Li Wan | 秦可卿 | Qin Keqing |
| 賈寶玉 | Jia Baoyu | 晴雯 | Qingwen |
| 花襲人 | Hua Xiren | 香菱 | Xiangling |
| 平兒 | Ping'er | | |

| 園中地名 | English | 園中地名 | English |
| --- | --- | --- | --- |
| 大觀園 | Grand View Garden | 瀟湘館 | Bamboo Lodge |
| 怡紅院 | Red Delight Court | 蘅蕪苑 | Fragrant Herb Court |
| 稻香村 | Paddy-Sweet Village | 秋爽齋 | Autumn Studio |
| 綴錦樓 | Brocade Tower | 藕香榭 | Lotus Pavilion |
| 櫳翠庵 | Green Lattice Hermitage | 蘆雪庭 | Reed Snow Court |

</details>

<a id="english"></a>
## A Dream of Red Mansions

**A solo project by 陳耀川（CHEN YAO CHUAN） · 星海奧拓 StarSea · 天河菁英超級聯盟**<br>
Unreal Engine 5.9 · With support from **6.3 astra**

**[Download Free Roam v8 for 64-bit Windows](https://github.com/yao98r/honglou-rumeng/releases/tag/free-roam-v8)** · 2.73 GB · Offline · Traditional Chinese and English in one download

Under **Assets**, download **all 11 volumes (.001 through .011)** and keep their original names in the same folder. You can check the hashes against SHA256SUMS.txt. Open only .001 with [7-Zip](https://www.7-zip.org/) to read all volumes in order. Read the included license terms, leave the folders in place and run `Honglou.exe`. Press **L** once the garden appears to switch to English.

**Prefer first person?** Press **V** in the garden, or press **Esc** and choose **First person**. The silhouette disappears. Look around with the mouse or arrow keys and use **A** and **D** to sidestep. Choose **Third person** from the pause menu to bring the silhouette back. Pressing **V** while paused also switches views and takes you straight back to the garden. A normal launch restores your last view. Run `Honglou.exe -FirstPerson` to start in first person.

For a first walk, press **Esc**, open **Garden Tours**, pick the first tour and choose **Follow route**. Press **F** to stop. [See the v8 changes and test results](UPDATES.md#v8-en).

In Chapter 45, Baoyu is about to walk out into the autumn rain. Daiyu reaches for a glass lantern on a bookshelf. I wanted to be able to close the book at that moment, step outside Bamboo Lodge and find my own way home in the dark.

I’m **陳耀川（CHEN YAO CHUAN）**, a student at Sacred Hearts High School (正心中學). This is my own one-person project. I use AI tools to help with programming, art, translation and audio. The game draws on the 120 chapters of the Chengjia edition. I use Qing architecture and everyday objects to interpret spaces the novel leaves open.

A character can step through a curtain in a few words. For me that means figuring out which wall holds the door, what the visitor can see from it and whether the camera can follow without getting stuck. Meanwhile Taiwan’s university entrance exam is coming up. I’ve got the gates of the Jia estate to open. I’m still waiting to see which university will open its gates to me.

There’s a Chinese saying about offering a brick in the hope of getting jade in return. I’ve laid enough bricks to pave Grand View Garden, and Baoyu already has the jade. **Would any university care to trade me an acceptance letter instead?** A small dorm room will do. I’ve learned how much work it takes to build a whole garden.

I’m still putting my learning portfolio together. I want to show what went wrong, why I changed it and what happened on the next walk through the garden. I’m releasing the original code here under MIT as I go.

### A first visit to Bamboo Lodge

Press **M**, search for **Daiyu's Bedroom** or **黛玉臥房**, select the result and press **T**. You can go straight inside on your first visit. Press **Y**, choose **5** for drizzle and press **Y** again. Open the novel with **J** and use **B** to compare the Chinese and English passages.

| What you want to do | Controls |
| --- | --- |
| Find a place | **M** opens the map. Drag to pan, scroll to zoom and press **Tab** to change floors. Search by name, alias or chapter. |
| Travel directly | Select a place or room, or **Shift-click** a safe spot. Click **Travel** or press **T**. The visit is recorded and your walking distance stays the same. |
| Walk there | On the map, **Enter** shows directions and **F** follows the route. Press **F** again to stop. Use **WASD** to walk, hold **Shift** to hurry and press **E** to open doors and windows or take a seat. |
| Change the view | **V** switches between first person and a third-person view with a faint silhouette. With automatic tracking on in third person, tap **A** or **D** to sidestep or hold to turn. **C**, **Home** or middle-click recenters the camera. **X** toggles tracking. |
| Change the weather | **Y** opens Weather. Choose **1** Seasonal, **2** Clear, **3** Overcast, **4** Mist, **5** Drizzle, **6** Rain, **7** Snow or **8** Dynamic. Press **Y** again to return. |
| Switch languages and read | **L** changes the interface while walking or in the pause menu. **J** opens the book. In the novel, **B** cycles through Chinese, English and parallel text. |
| Adjust settings, take photos and save | While walking, **T** opens settings. **P** opens photo mode. **F12** saves a clean shot. **F5** updates the autosave, **F6** opens manual saves and **F9** loads a save. |

Dynamic weather changes every 90 seconds of exploration. Menus, the map, the reader and photo mode pause the clock. After a shower, look down at the paving stones and watch them dry.

### What’s in this download

- **Free Roam v8** includes nine garden tours. The map lists 1,292 places and 2,056 room entries, including rooms on different floors of the same building. You can hear footsteps, wind and rain as you walk.
- **The offline reader** pairs 3,304 passages across all 120 chapters of the Chengjia edition, with 157 notes. The AI-assisted English draft is still under review.
- **Story mode is in production locally and has no public release yet.** The plan covers the full story and 17 character perspectives. Elders appear only in the story. The films keep Mandarin narration and dialogue. **U** switches between Traditional Chinese and English subtitles during playback. I’ve dropped the English dub. Free Roam includes no story films, narration or character dialogue.
- **The repository** contains [selected project code and notes](SOURCES.md#english). A complete build requires additional assets. Use the download above to play.

### Why I changed the rules

After a long argument with myself, I changed the quotation rules. I didn’t want to find my garden in someone else’s school portfolio with my name missing. Then I pictured another student waiting for me to finish my exams just to cite three lines of code. They might graduate first.

The [original notice](https://github.com/yao98r/honglou-rumeng/blob/82d21a23ddb1a3c0944a1e04e645961aec54b878/LICENSE.md) required written permission. I later allowed credited excerpts. Now the original code is available under [MIT](LICENSE.md), including modification, redistribution and commercial use.

### My commitment to updates

I’ll keep checking doorways, stairs, views through windows and the way the garden looks as the weather changes. The English text needs another pass for names, verse and chapter references. For the story, I’m checking the lantern scene at Bamboo Lodge, Granny Liu’s banquet and Daiyu burning her manuscripts. I’ll compare faces, Mandarin voices, background sound, subtitle timing and directions to the next scene.

I’ll test the two editions separately for offline startup, performance and save compatibility on Windows. Schoolwork can affect the pace. The story release date is still open. See the [development plan](ROADMAP.md#english) and [test and update log](UPDATES.md#english) for what worked and what still needs attention.

### Quotations and enquiries

I welcome enquiries from universities, colleges and the National Palace Museum, especially about classical literature, gardens, historical objects and digital exhibitions. I’m busy with school and preparing for Taiwan’s General Scholastic Ability Test (學測), so replies may take a little longer than usual.

Include the full copyright and permission notice in all copies or substantial portions of the code. LICENSE.md already includes the author, project and source URL. For a paper or presentation, here is a suggested citation.

> 陳耀川（CHEN YAO CHUAN）, *A Dream of Red Mansions* (紅樓入夢), 星海奧拓 StarSea and 天河菁英超級聯盟. Source [github.com/yao98r/honglou-rumeng](https://github.com/yao98r/honglou-rumeng).

**Email correction.** I mistyped my address twice. If you wrote to either of the crossed-out addresses above, please resend your message to [stu310111@shsh.tw](mailto:stu310111@shsh.tw). I’m sorry I may have missed your note.

For permissions beyond the [scope of these terms](RIGHTS.md#english), email [stu310111@shsh.tw](mailto:stu310111@shsh.tw). I’ll review those enquiries **after the exam**.

I’m in the second year of the mathematics and science experimental class at Sacred Hearts High School. There’s no social studies class on my timetable this year. I chose the standard MIT License and asked ChatGPT (Codex) to draft the explanatory notes and citation guidance. Those notes have not been reviewed by a lawyer.

**© 2026 陳耀川（CHEN YAO CHUAN）.** [MIT License for code](LICENSE.md) · [Other works and attribution](RIGHTS.md#english)
