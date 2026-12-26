# 紅樓入夢　更新紀錄

**陳耀川（CHEN YAO CHUAN）　｜　星海奧拓 StarSea　｜　天河菁英超級聯盟**  
[遊戲企劃](ROADMAP.md)　·　[開發手記](NOTES.md)　·　[現行引用規則](LICENSE.md)　·　[English](#english)

<a id="v8-zh"></a>
## 2026 年 12 月 27 日　純遊園版 v8，從沁芳亭走進一場雨

**[下載 Windows 64 位元純遊園版 v8](https://github.com/yao98r/honglou-rumeng/releases/tag/free-roam-v8)**　·　繁體中文與 English 共用一份離線遊戲

站在沁芳亭邊，按 **Y** 選 **5 細雨**，再按 **Y** 收起選單。想換個地方聽雨，按 **M** 搜尋「瀟湘館」，選好後按 **T**。如果想知道兩地中間隔了幾道門，選 **Enter** 看步行指引，或用 **F** 慢慢走過去。

### 這一版的改動

- **四時風物**　按 **Y** 後用 **1–8** 選隨景、晴朗、陰天、薄霧、細雨、大雨、飛雪或自然變化。自然變化每隔 90 秒遊園時間推進一次。選單、輿圖、書冊與留景會暫停計時。雨停後地面逐漸乾，雪停後積霜逐漸退。
- **輿圖直達**　1,292 個場址加上 2,056 筆房間索引，共 3,348 個去處，初訪就可傳送。按 **Tab** 換層，點選地名或房間。按住 **Shift** 點圖可自選安全落腳處。點「直接傳送」或按 **T**，到訪紀錄會保留，步行里程維持原值。輸入搜尋詞時，字母 **T** 可以照常打。離開輿圖，行走時的 **T** 仍是設定。
- **第一人稱遊園**　行走時按 **V** 切換視角。按 **Esc** 也能選「第一人稱遊園」或「切回第三人稱」。暫停時按 **V** 會切換並直接回園。正常啟動沿用上次視角，執行 `Honglou.exe -FirstPerson` 可直接以第一人稱入園。
- **語言與閱讀**　**L** 切換繁中、英文介面。**J** 翻書，閱讀原著時按 **B** 輪換中文、英文和逐段對讀。英文試譯仍在校讀。

### v8 實測

- 把 11 個分卷解到空資料夾，逐一比對 59 個檔案的 SHA-256。解壓結果和 Windows 實測包一致。
- 遊戲實測走完 70 個步驟，包含第一人稱、室內轉彎、輿圖、存讀與雙語對讀。進門與貼牆路線另錄第一人稱 609 幀和第三人稱 630 幀，這條路線的檢查沒有發現鏡頭被牆擋住。
- 遊戲內實測第一次進房、去樓上、自由選點與傳送後繼續走。另以程式跑過 3,348 個目的地的 140,616 次落腳測試。
- 同一處固定視角下比較六種天氣，測了雨雪進屋、離開選單後時間接續與舊存檔。地面和牆面的石紋、木紋、積水與霜色也做了調整。

這些紀錄只涵蓋測過的路線、場景和電腦。若還有穿牆或卡住的地方，請附上地名、樓層、視角和走法，方便重走一次。

### 另行製作的劇情版

人物和故事影片仍在本機製作，尚未發布。旁白與對白採中文原聲，影片中按 **U** 切換繁中與英文字幕。英文配音計畫已取消。純遊園下載不含劇情影片、旁白或人物對白。

下方保留各次更新當時的原文。舊紀錄中的雙語配音試驗、開放範圍與下一步計畫，請按當時的日期閱讀。今天的授權範圍見 [MIT 原文](LICENSE.md)和[其他作品的使用方式](RIGHTS.md)。

---

## 2026 年 12 月 24 日　遊園 v7，走過門檻時看得見前路

進園按 **V**，就能用自己的眼睛看那塊「大觀園」的匾。再按一次，朦朧背影會回來。過門時，第三人稱鏡頭會避開門扇和門框。想看清房裡的陳設，按 **C** 回正。按 **X** 可以關閉或恢復自動跟隨。

- Windows 離線遊園版通過 68 步測試，含進房、切視角、拍照後返回、存讀、設定、地圖及中英對讀。按 **L** 換語言，**J** 開書，**B** 看中英對照。英文仍是校讀中的試譯。
- 九條導覽共 64 站。兩種視角各測步行和快跑，36 趟都抵達。另以尋路資料檢查 3,348 個地點。部分房間仍需實際走訪，遇到卡牆請告訴我地點、面向和當時的視角。
- 劇情另行製作。第一回的實播已測過四種字幕與配音搭配、暫停、續播和回園後的視角。這次遊園包沒有劇情影片或配音。

## 2026 年 12 月 24 日　原創程式碼改採 MIT

現在可以使用、修改、散布或商用已公開的原創程式碼，不用申請。請保留 [MIT 全文](LICENSE.md)，版權行包含陳耀川、作品名及來源網址。[非程式內容](RIGHTS.md)的規則另列。下方舊紀錄保留當時的決定。

## 2026 年 12 月 20 日　從一段英文找回原文

我在第四十一回碰到妙玉說「𤣥墓蟠香寺」，到第一百一十二回，她說的卻是「元墓」。最後決定讓英譯保留 Xuanmu 和 Yuanmu 兩種寫法，在譯註裡把兩回接起來。讀者可以自己回頭看這兩句。

- **讀本**　程甲本 120 回的 3,304 組段落已放進離線對讀冊，附 157 則譯註，1,215 幕都能回查原句。我把網頁、純文字和遊戲的段落起點與長度一一對過，另外試了 320 至 1,536 像素的五種視窗。這是 AI 協助的英文試譯，還需要人逐句校讀。
- **怎麼讀**　按 B 換原文、英文或對讀，按 L 換介面。遊戲開發版試過中文和英文字幕搭配兩種語音，也試過播到中途再切換。輿圖已有 3,856 筆英譯，正在查長地名如何換行。英語錄音仍在補。
- **花為什麼發白**　原先把網格上存的色值當成光照計算用的數值。修正換算後，荷花才顯出粉色。我又調整了屋簷下的反光和室內亮度，在 17 個機位重拍。這一輪還沒收進上一版遊園包。
- **走不走得到**　以遊戲目前的尋路程式跑 1,292 個場址、2,056 間房和 9 條遊線。兩種開門狀態都通過了。另測 1,847 扇窗，有 4 扇船窗的外側無法從步行範圍檢查。測試能驗證路徑，家具和視線仍得慢慢看。

原始碼與製作紀錄維持公開。讀本、完整遊戲和媒體檔目前只在本機驗收。

## 2026 年 12 月 20 日　自動視角與中英對讀

**陳耀川（CHEN YAO CHUAN）開發，6.3 astra 助力。**

- **遊園版**　鏡頭預設跟隨。走進室內時會貼近人影。按 C、Home 或滑鼠中鍵回正，按 X 切換自動視角，T 進入設定。循路時可用滑鼠環顧，停手約 2.25 秒後再跟回路線。
- **這次怎麼驗證**　第一次測試直接執行鏡頭動作，漏查了按鍵連接。修正後，在 Windows 封裝版透過 UE5 玩家輸入系統送出按鍵事件，實走園門至吳貴住處，檢查轉向、進屋縮近、手動環顧和偏好讀回。重新解讀 ZIP 內 58 個檔案，逐檔比對成功。這次檢查只涵蓋受測路線和本機環境。
- **英文與聲音**　UE5 已載入 120 回的劇本英譯、1,215 個主線段落與首批 60 回、1,602 段原著對讀。原著翻譯、地名、配音、字幕及切換功能仍在逐項測試。第一至三回的 36 段人物片段已完成新一輪合成，全書影片仍在製作。
- **公開範圍**　這次更新開發中的原始碼及製作紀錄。遊園版可在本機離線執行，GitHub 上沒有遊戲安裝檔或角色素材。

## 2026 年 12 月 20 日　聯絡信箱勘誤

我第一次寫錯網域，改的時候又漏了開頭的 `stu`。兩個誤植都留在 [首頁勘誤](README.md#紅樓入夢)，提醒自己下回也要測試聯絡資訊。正確信箱是 [stu310111@shsh.tw](mailto:stu310111@shsh.tw)。若曾寄到誤植的地址，還請重寄一次。謝謝你願意來信。

## 2026 年 12 月 20 日　第一次公開開發進度

本頁記錄本機測試和公開儲存庫的變更。GitHub 目前提供原創程式碼與說明，完整遊戲尚未公開發行。

| 工作 | 已經確認 | 接下來還要做 |
| --- | --- | --- |
| 純遊園 | 繁體中文 Windows 獨立版通過 23 步測試。包含入園、輿圖、翻書、九條路線入口、步行約 17 公尺、存讀、設定和拍照。 | 逐條實走，檢查門檻、碰撞、遮擋、長時間效能和意外重複開啟。 |
| 引導與存檔 | 程式檢查 2,784 個劇情路線目標，未發現斷路。76 組存讀測試完成個別重開。 | 在遊戲裡走完整段路。能算出路徑和人真的走得過去，是兩項不同的檢查。 |
| 章回與情榜 | 整理一百二十回、十七個視角，另有全書主線。第六十四回提示已依原文改為寶玉題《五美吟》。 | 持續核對前後文，逐場檢查到場、播放、離開與下一步指引。 |
| 影片與聲音 | 1,334 段第一輪場景取景素材完成。配音索引有 5,214 段，含 2,826 段旁白或作者讀句、2,388 段人物對話與心語。 | 重拍不合適的鏡位，完成對白鏡頭、字幕、聲畫同步及實際播放測試。 |
| 旁白 | 第二輪說書人音檔已產出 2,825 段。另測情緒指令，雨夜試句有 10.71 秒與 13.44 秒兩種讀法。 | 有一種顯示卡加速版本出現明顯雜音，暫不採用。逐句檢查字音與停連，保留可回復的版本。 |
| 英文 | 一百二十回劇情稿都已翻譯，5,214 段口白和欄位完成初步核對，英文試音已開始。 | 校譯、實際錄製和驗聽。原著全文另在逐段翻譯，尚未完成。 |
| 公開原始碼 | 第一批 143 份程式與說明經遠端逐檔比對，另補多語名稱、開發手記和聯絡方式。 | 按可公開範圍補上後續版本與測試結果。 |

### 引用規則的變更

經過一番天人交戰，我把原本要等我書面回覆的引用流程拿掉了。舊版可以在[歷史版本](https://github.com/yao98r/honglou-rumeng/blob/82d21a23ddb1a3c0944a1e04e645961aec54b878/LICENSE.md)查到。

當時開放署名節錄，尚未開放改作與散布。[歷史版本](https://github.com/yao98r/honglou-rumeng/blob/48cab65b6371828c70e63800b4c6c7782982d42c/LICENSE.md)保留了這段決定。現行程式碼採 [MIT](LICENSE.md)。

### 下一次更新會交代什麼

1. 站在瀟湘館門前，鏡頭能不能看見那盞燈。旁白、雨和人的聲音能不能各自聽清楚。
2. 用繁中和英文找同一條路。換過語言、存檔、重開之後，玩家是不是還在原處。
3. 同一段話在原著、劇本、字幕和配音裡怎麼對齊。遇到不能直譯的稱呼，會記錄取捨。

<a id="english"></a>
<a id="v8-en"></a>
## 27 December 2026 · Free Roam v8 · Rain by the pavilion

**[Download Free Roam v8 for 64-bit Windows](https://github.com/yao98r/honglou-rumeng/releases/tag/free-roam-v8)** · One offline game in Traditional Chinese and English

Stand by Fragrant Infusion Pavilion, press **Y**, choose **5** for drizzle, then press **Y** again to return. To hear the rain at Bamboo Lodge, press **M**, search for the lodge, select it and press **T**. To find out how many gates lie between the two, press **Enter** for directions or **F** to follow the route.

### What changed

- **Weather** opens with **Y**. Keys **1–8** select Seasonal, Clear, Overcast, Mist, Drizzle, Rain, Snow and Dynamic. The dynamic forecast advances every 90 seconds of exploration. Menus, the map, the book and photo mode pause the clock. The paths gradually dry after rain and frost recedes after snow.
- **Map travel** works on a first visit to any of the 1,292 places and 2,056 room entries, a total of 3,348 destinations. Use **Tab** to change floors. Select a place or room, or **Shift-click** a safe spot. Click **Travel** or press **T**. Your visit is recorded and your walking distance stays the same. You can type the letter **T** in a search without leaving the map. While walking, **T** still opens settings.
- **First person** is available from the pause menu. Press **Esc** and choose **First person** or **Third person**. **V** switches views while walking or paused and returns you to the garden. A normal launch restores your last view. Run `Honglou.exe -FirstPerson` to start in first person.
- **Language and reading** use **L** to change the interface language and **J** to open the book. In the novel, **B** cycles through Chinese, English and parallel text. The English draft is still under review.

### v8 test results

- I extracted all 11 volumes into an empty folder. The SHA-256 hashes of all 59 files matched the tested Windows build.
- A 70-step in-game run covered first person, indoor turns, the atlas, saved games and parallel reading. A separate doorway and wall route recorded 609 frames in first person and 630 in third person. No camera obstruction was detected on that route.
- In-game checks covered first visits to rooms, an upstairs arrival, free placement and walking after travel. A separate test exercised 140,616 landing cases across all 3,348 destinations.
- I compared six weather presets from one position, tested shelter from rain and snow, resumed time after menus and loaded older saves. Stone, wood, wet surfaces and frost also received a visual pass.

Coverage is limited to the routes, scenes and hardware tested. If you get stuck, please include the location, floor, camera mode and steps so I can retrace your path.

### Story production

The character films and story are in production locally and remain unreleased. Narration and dialogue stay in Mandarin. During playback, **U** switches between Traditional Chinese and English subtitles. I’ve cancelled the English dub. The Free Roam download includes no story films, narration or character dialogue.

The original entries below record earlier tests, including bilingual dubbing experiments, and the plans and permissions at the time. The [MIT License](LICENSE.md) and [terms for other works](RIGHTS.md#english) explain the current scope.

---

## 24 December 2026 · Free Roam v7

Press **V** for an eye-level view. Press it again to bring back the faint silhouette. The third-person camera looks through doorways and adjusts to moving doors. **C** recenters the view and **X** toggles automatic following. **L** switches languages. In the reader (**J**), press **B** for parallel text. The English translation is still under review.

The offline Windows build passed a 68-step check. All 36 combinations of nine routes, two views and two walking speeds reached their destinations. A separate pathfinding check covered 3,348 locations. If a wall blocks your view, please include the place, direction and camera mode in your report.

Story mode remains a separate build. An in-game test in chapter one covered four voice and subtitle combinations, pause and resume, and both camera modes on return. The Free Roam download has no story films or dialogue.

## 24 December 2026 · Open-source code

Use, modify, redistribute and sell the original code under [MIT](LICENSE.md). Retain the copyright and permission notice. See [other works](RIGHTS.md#english) for the separate quotation terms. Earlier entries describe earlier decisions.

## 20 December 2026 · Reading a scene in context

The local parallel reader now covers all 120 chapters. I checked the same 3,304 pairs against the plain text and the game's Chinese character offsets. The reader links 1,215 scenes back to their original passages and has 157 notes. Try B to change the reading layout and L to switch the interface. I tested five window widths offline. The AI-assisted translation still needs line editing.

A UE5 test played four combinations of Chinese and English subtitles and voices, including a mid-scene switch. The map has 3,856 translated entries. Recording and on-screen layout checks continue. I also fixed a colour conversion that washed out the lotus petals and reshot 17 views. The navigation tests reached all 1,292 locations and 2,056 rooms in both door configurations. I could check the inside of all 1,847 windows, but four cabin windows were out of reach from the outside.

The public repository contains development notes and selected source code. The game builds and reader are local.

## 20 December 2026 · Camera controls and the parallel reader

Developed by **陳耀川（CHEN YAO CHUAN）** with support from **6.3 astra**.

The first camera check called the actions directly and missed three unbound inputs. After fixing the bindings, I tested presses and releases through the UE5 player controller in a packaged Windows build. The route led through the gate to Wu Gui’s quarters. I checked manual look, automatic turns, indoor distance and saved preferences. All 58 files in the local ZIP matched the build and its accompanying documents.

UE5 loaded English story data for 120 chapters and a first batch of 1,602 aligned paragraphs from 60 chapters of the novel. Work on the full translation, voices, map labels and playback tests continues. A new editing pass covered 36 character clips from Chapters 1–3. The public repository contains a development snapshot for reading. The game and films remain local.

## 20 December 2026 · Email correction

I got the domain wrong, then left off `stu`. I’ve kept both mistakes crossed out on the home page. If you tried either address, please resend your message to [stu310111@shsh.tw](mailto:stu310111@shsh.tw).

## 20 December 2026 · First public development report

The Traditional Chinese garden build passed a 23-step local Windows check, including a short walk, the map, book, nine route entries, settings, photo mode and save restoration. Route computation reached all 2,784 story targets. Seventy-six save tests reopened separately. Full walking tests and long-session performance checks are separate tasks.

There are 1,334 initial location shots and 5,214 speech entries. The second storytelling pass produced 2,825 recordings for review. An accelerated voice test introduced noise and has been held back. The English story scripts span all 120 chapters and have passed initial structural checks. Dubbing and the separate translation of the full novel are still in progress. The finished game is not publicly released.

The original notice asked readers to apply before quoting. The second version allowed credited excerpts. The original code is now under [MIT](LICENSE.md).

Next I will report on the lantern scene, language settings after restart and the differences between book passages, adapted dialogue and spoken subtitles.
