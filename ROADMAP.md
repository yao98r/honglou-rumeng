# 紅樓入夢　全案企劃與更新承諾

**陳耀川（CHEN YAO CHUAN）　｜　星海奧拓 StarSea　｜　天河菁英超級聯盟**  
**6.3 astra 助力**<br>
[首頁](README.md)　·　[版本與實測](UPDATES.md)　·　[開發手記](NOTES.md)　·　[English](#english)

我想做的事，是讓人讀到一段小說時，能走到事情發生的地方。比如你在瀟湘館聽見雨，想知道寶玉怎麼回怡紅院，可以自己走。想看他為什麼折回來，就接上那一回的戲。想知道黛玉原先那句話怎麼說，可以當場翻書。

**[純遊園版 v8](https://github.com/yao98r/honglou-rumeng/releases/tag/free-roam-v8)** 提供 Windows 64 位元離線遊園、繁中與英文介面、地圖和原著對讀。**情榜、人物與劇情影片仍在本機製作，尚未發布。** 下文把可以操作的功能和接下來要驗收的工作分開列出。各版實測範圍見[更新紀錄](UPDATES.md#v8-zh)。

## 一　先從書裡找路

以《紅樓夢》程甲本一百二十回為底本，整理地名、別名、出入口、相鄰關係、室內陳設、所在章回與時間先後。遇到同一名稱指不同空間，保留前後文。遇到不同說法，記下採用的解釋和依據。

- **園中**　從大觀園正門、曲徑、水榭與橋亭，走進瀟湘館、怡紅院、蘅蕪苑、稻香村、秋爽齋、綴錦樓、藕香榭、櫳翠庵等處。
- **兩府與街巷**　榮國府、寧國府、內外院、房間、夾道、廚房及門房之間，要能辨別前後、進退與出入限制。
- **園外與途中**　京城、京郊、江南、寺觀、驛路、水巷和行船。長距離轉場會交代從哪裡出發、在哪裡抵達。
- **夢境與傳說**　從大荒山、青埂峰、靈河畔、三生石到太虛幻境。進出夢境後，要找得回現實裡的位置。

目前資料有 1,292 個地點索引和 2,056 個室內索引。一個索引可以指房中一處、一條路或一個場景。它們不能換算成同等數量的精修建築。目標是逐處核對能否抵達、空間是否合理、能否按原路返回，以及近看時的質感。

## 二　門內也要經得起看

按原文追到房間裡。格局、臺基、屋頂、梁架、廊柱、門窗、簾帳、榻、桌案、屏風、燈、杯盞與書房器物，都要考慮誰在使用、放在哪裡、從哪裡看得見。原文沒有交代的部分，參照清代建築、古籍及藏品資料，分清楚文本、史料和設計推想。

寫實感要經過近景和行走檢查。木石紋理、磚縫、瓦當、織物、竹葉、水面、光影、雨雪、晨昏與四季變化，會選相同位置重新拍攝，對照更新前後。這是文學場景復原，沒有宣稱存在一套唯一正確的歷史平面圖。

## 三　純遊園版 v8

**入園與視角**　遊園有環境聲，沒有劇情影片、旁白或人物對白。按 **V** 切換第一、第三人稱，或按 **Esc** 選「第一人稱遊園」或「切回第三人稱」。暫停時按 **V** 會直接切換並回園。一般啟動沿用上次視角，`Honglou.exe -FirstPerson` 直接以第一人稱啟動。

第一人稱用滑鼠或方向鍵轉頭，**A、D** 左右平移。第三人稱跟著淡淡的背影，鏡頭進屋時會收近。按 **C**、**Home** 或滑鼠中鍵回正，**X** 開關自動跟隨。用 **WASD** 行走、按住 **Shift** 快走，靠近門窗或坐具時按 **E** 互動。

**找路與直達**　按 **M** 展開輿圖，查地名、別名或回次，按 **Tab** 換樓層。選好地點後，按 **Enter** 看步行指引、**F** 循路，或按 **T** 直接傳送。初次到訪也能直達，包括室內與樓上。按住 **Shift** 點圖可以自選安全落腳處。傳送會留下到訪紀錄，步行里程維持原值。收起輿圖，行走時按 **T** 開啟設定。

九條主題路線為曲徑通幽、群芳庭院、水榭月臺、兩府門庭、省親園路、姑蘇水巷、出城訪寺、度石入夢及江南驛路。可以隨時按 **F** 停步、改道、拍照或收起介面。

**四時風物**　按 **Y** 後用 **1–8** 選隨景、晴朗、陰天、薄霧、細雨、大雨、飛雪或自然變化。自然變化每 90 秒遊園時間推進一次。選單、輿圖、書冊與留景會暫停計時。天氣轉晴時，地面的水光與積霜逐漸退去。

**下一步驗收**　從同一個門檻分別用兩種視角走進屋，查門框、樓梯、窗邊與窄廊的遮擋。沿九條遊線核對實際通行與指引。再從同一個機位看晴、陰、霧、雨、雪，查雨雪是否落進室內、雨停後地面如何乾，以及讀檔後天氣是否接得上。

## 四　情榜與劇情模式

這是另行製作的劇情版規劃。玩家將能循全書主線，也能在情榜選擇焦點人物。十七個視角為金陵十二釵正冊，加上賈寶玉、晴雯、花襲人、香菱、平兒。完整名單見[首頁](README.md#names)。賈母與其他長輩仍然影響故事，只在劇情中出現。情榜是為本作設計的入口。

從女媧補天、木石前盟、甘露灌溉與絳珠還淚，歷經下世、黛玉進府、夢遊太虛、元妃省親、結社吟詩、劉姥姥遊園、風雨夕、抄檢、焚稿，到第一百二十回的收束。視角補足人物各自知道的事，不隨意替原著改結局。原文引句、敘事改寫和為角色補寫的心語分開標示。

劇情指引會說明這一回要去哪裡、到場後看什麼、如何接下一段。可步行抵達，也可先開輿圖辨路或直接傳送。到場後由玩家決定何時入戲。影片要能暫停、繼續、跳過與重看。切回遊園不強制推進故事，重新載入時要保住角色、章回、目標和所在位置。

## 五　人物、服飾與影片

- 人物只在情榜與故事影像中清楚出現。以寫實定妝為準，逐角色核對臉部比例、髮式、服飾、首飾、身分、年齡及前後鏡頭的一致性。早期動漫建模留作設計歷程，現階段不再建人物模型。
- 衣料、顏色、紋樣與佩飾先看原著，再查清代服飾和器物。重要場面以人臉、園景、燈火、紙頁與器物特寫交錯，讓觀眾看清楚人物在說什麼、事情在哪裡發生。
- 目前劇本整理出 1,215 個主線段落與 1,569 個角色視角段落，共 2,784 個播放位置。每個位置要核對檔案、鏡頭、字幕、聲音、黑畫面和播放後的下一步。這是目標清單，完成數另記。

## 六　人物聲線與旁白

每位出場人物各有固定的聲線設定。旁白講述、人物對話、環境音與畫面分開保存。會檢查多音字、姓名、斷句、氣口、停頓、口型、重音、音量和長句的收尾，保留可比較的版本。

先用三種場面測試。第四十回看笑話的節奏，第四十五回聽雨聲中說話的輕重，第九十七至九十八回聽悲傷時說不下去的停頓。配音出現雜音、漏字或搶下一句，會退回重錄。切換繁中與英文字幕時，會檢查中文語音與場景聲音是否連續。

## 七　繁中、英文與原著對讀

遊園時或暫停選單裡按 **L** 切換繁體中文與 English 介面。輿圖可以用兩種語言搜尋。按 **J** 查附近的原文，讀小說時按 **B** 輪換原文、英譯和逐段對讀。

劇情版保留中文旁白和人物對白。影片播放時按 **U** 單獨切換繁中與英文字幕。英文配音計畫已取消。早期雙語試音與播放測試仍保留在[當時的紀錄](UPDATES.md)。下一步會逐場核對字幕長度、斷行、出現時機和故事出處。

離線對讀本已有 120 回、3,304 組中英段落和 157 則譯註，提供中文、English 和逐段對讀。英文初稿還在校讀。全書逐回核對章名、小段、詩句、對話和人名。場景中的劇情英譯與全本小說英譯各自驗收。其他語言目前只提供多語作品介紹。匾額與標題保留書法風格，長英文能換行，繁體異體字、罕字、標點、縮放與小視窗都要實看。

## 八　存檔、發行與測試

遊園設三個手動存檔、獨立自動存檔和備援。要檢查重開後的位置、樓層、視角偏好、門窗、到訪紀錄、里程、標記和天氣進度。劇情版另驗角色、章回與下一步目標。兩版分開測試舊檔相容和備援復原，檢查是否互相覆寫。

主要平台為 Windows 離線遊玩。先測小體積的純遊園版，再驗完整劇情版。不同畫質、視窗、全螢幕、幀率上限、長時間行走和重複開啟都要實測。發布說明會分列內容、操作、需求、體積、已知問題和驗證結果。素材是否能隨遊戲散布會逐項確認，MIT 開源的程式碼範圍另見[來源說明](SOURCES.md)。

## 九　我對讀者的承諾

我會持續更新。接下來會記錄瀟湘館雨夜裡，旁白、對話、雨聲和字幕如何配合，也會報告原著對讀與園中實走的進度。每批交付都會在[更新紀錄](UPDATES.md)列出測過的範圍、沒通過的地方和下一步。學測、硬體限制或素材權利若影響時程，我會寫清楚。劇情版的發布日期還沒定。

<a id="english"></a>
## Development plan and update commitment

**陳耀川（CHEN YAO CHUAN） · 星海奧拓 StarSea · 天河菁英超級聯盟 · With support from 6.3 astra**

[Free Roam v8 for 64-bit Windows](https://github.com/yao98r/honglou-rumeng/releases/tag/free-roam-v8) is an offline garden in Traditional Chinese and English. The character films and story remain in local production and have no public release yet. See the [v8 test log](UPDATES.md#v8-en) for the scope of the checks.

### 1. Finding places in the book

The 120 chapters of the Chengjia edition provide a starting point for the Jia mansions, Grand View Garden, streets, temples, waterways and landscapes of myth. I keep the context for names that refer to several places. The map has 1,292 place entries and 2,056 room entries. Several rooms can belong to the same building. Each location needs a check for access, scale, sightlines and the way back.

### 2. Looking inside

I use the text first, then Qing buildings and museum objects to interpret the details it leaves open. I want visitors to see how a room is used, from the placement of a screen to the light on a writing desk. I’ll compare timber, masonry, textiles, roofs and reflections at walking distance and from fixed viewpoints.

### 3. Free Roam v8

- **View and movement.** Press **V** to switch between first and third person. Press **Esc** and choose **First person** or **Third person**, or press **V** while paused to switch and return. A normal launch restores the previous view. Run `Honglou.exe -FirstPerson` to start at eye level. Use the mouse or arrows to look around. In first person, **A** and **D** move sideways. The faint silhouette appears in third person. **C**, **Home** or middle-click recenters the camera and **X** toggles tracking. Use **WASD** to walk, hold **Shift** to hurry and press **E** to interact.
- **Map and travel.** Press **M** to search for names, aliases or chapters. **Tab** changes floors. Select a place or room, or **Shift-click** a safe spot. Press **Enter** for directions, **F** to follow the route or **T** to travel straight there, even on a first visit. Travel records your visit without adding walking distance. While walking, **T** opens settings.
- **Weather.** Press **Y** and use **1–8** for Seasonal, Clear, Overcast, Mist, Drizzle, Rain, Snow or Dynamic. The dynamic forecast advances every 90 seconds of exploration. Menus, the map, reading and photo mode pause the clock. Wet paths and frost gradually clear.
- **Next checks.** Walk the nine tours, look at doorways, stairs and narrow corridors in both views, compare the same scene in different weather and check how roofs shelter rooms. Free Roam has ambient sound, with no character dialogue, narration or story films.

### 4. Story mode in production

The plan follows the pledge of Wood and Stone through Chapter 120, with a full story route and 17 perspectives. The Twelve Beauties are joined by Baoyu, Qingwen, Xiren, Xiangling and Ping’er. Elders appear only in the story. Directions should lead players to each scene by walking or direct travel. Players choose when to begin the scene. Pause, resume, skip, replay and return to exploration all need testing.

### 5. Faces, costumes and films

Each character should keep the same face, costume details and voice across shots. Earlier anime trials remain part of the design history. The script has 1,215 main passages and 1,569 character passages. These 2,784 positions describe the work to check. Film production continues locally.

### 6. Narration and dialogue

I’ll listen for timing at Granny Liu’s banquet, the voices against the rain at Bamboo Lodge and the pauses as Daiyu burns her manuscripts. I’ll check names, breathing, volume and synchronization between the picture, narration, dialogue and background sound.

### 7. The novel and the subtitles

Press **L** while walking or paused to change the interface language. Search the map in either language. Press **J** to open the book and **B** in the novel to cycle through Chinese, English and parallel text. The AI-assisted English draft pairs 3,304 passages across all 120 chapters and includes 157 notes. Names, verse, line breaks and rare characters still need review.

The story films keep Mandarin narration and dialogue. **U** changes only the subtitles between Traditional Chinese and English during playback. I’ve cancelled English dubbing. The [earlier tests](UPDATES.md#english) remain in the log.

### 8. Saves and releases

Check the three manual slots, autosave and backup restoration. Verify locations, floors, camera preferences, doors, visits, walking distance, markers and weather after loading. Story saves also need character, chapter and objective checks. I’ll test old saves, offline startup, performance and asset permissions separately for each edition. [The source guide](SOURCES.md#english) describes what the repository contains.

### 9. My commitment

I’ll keep reporting what worked, what failed and what I’ll check next in the [update log](UPDATES.md#english). School, preparation for the General Scholastic Ability Test (學測), hardware and rights clearance can affect the schedule. The story release date remains open.
