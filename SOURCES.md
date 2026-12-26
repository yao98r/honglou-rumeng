# 從一扇門讀起 · A guide to the source

**陳耀川（CHEN YAO CHUAN）　｜　星海奧拓 StarSea　｜　天河菁英超級聯盟**  
**6.3 astra 助力**<br>
[首頁](README.md)　·　[開發手記](NOTES.md)　·　[權利聲明](RIGHTS.md)　·　[English](#english)

這裡收錄《紅樓入夢》的部分原創程式、資料整理與影音製作腳本。想玩遊戲，請到 [Windows 純遊園版 v8 下載頁](https://github.com/yao98r/honglou-rumeng/releases/tag/free-roam-v8)。想看一個按鍵怎麼讓玩家走進房間，可以從下面這張表讀起。

純遊園版有繁中與英文介面、輿圖和原著對讀。情榜、人物與劇情影片仍在本機製作，尚未發布。表中的劇情程式可用來讀設計與播放流程，遊園下載不附人物影片或語音。

| 想知道的事 | 先讀 | 接著讀 |
| --- | --- | --- |
| 玩家如何沿宅園走動 | [RubyWalk](UE/Source/Honglou/Private/RubyWalk.cpp) | [RubyDoors](UE/Source/Honglou/Private/RubyDoors.cpp) |
| 哪些按鍵控制鏡頭 | [玩家輸入](UE/Source/Honglou/Private/HonglouGameMode.cpp) | [視角及步行](UE/Source/Honglou/Private/RubyWalk.cpp) |
| 中英文怎麼接上書頁 | [介面用語](UE/Source/Honglou/Private/RubyLanguage.cpp) | [段落對讀](UE/Source/Honglou/Private/RubyParallel.inl) |
| 何處能通往下一站 | [RubyAtlas](UE/Source/Honglou/Private/RubyAtlas.cpp) | [RubyJourney](UE/Source/Honglou/Private/RubyJourney.cpp) |
| 為什麼按 V 會出現或收起背影 | [RubyCompany](UE/Source/Honglou/Private/RubyCompany.cpp) | [背影著色器](UE/Utilities/RubySeason/silhouette.hlsl) |
| 雨雪怎麼避開屋頂 | [RubySeason](UE/Source/Honglou/Private/RubySeason.cpp) | [RubyAtmosphere](UE/Source/Honglou/Private/RubyAtmosphere.cpp) |
| 到訪紀錄從哪裡來 | [RubySites](UE/Source/Honglou/Private/RubySites.cpp) | [RubyCabinet](UE/Source/Honglou/Private/RubyCabinet.cpp) |
| 影片中如何切換字幕 | [RubyJourney](UE/Source/Honglou/Private/RubyJourney.cpp) | [RubyOverlay](UE/Source/Honglou/Private/RubyOverlay.cpp) |
| 如何讀情榜和原著 | [十七個視角](UE/Utilities/RubyTale/players.py) | [RubyReader](UE/Source/Honglou/Private/RubyReader.cpp) |
| 字體與介面如何排版 | [RubyTypography](UE/Source/Honglou/Private/RubyTypography.cpp) | [RubyFolio](UE/Source/Honglou/Private/RubyFolio.cpp) |
| 從劇情走進影片 | [RubyTale](UE/Source/Honglou/Private/RubyTale.cpp) | [RubyCompany](UE/Source/Honglou/Private/RubyCompany.cpp) |
| 角色聲音何時進場 | [剪接時間](cinema/continuity.py) | [旁白與對白分軌](cinema/voicebank.py) |
| 如何回到上次的位置 | [RubyCabinet](UE/Source/Honglou/Private/RubyCabinet.cpp) | [存檔格式](UE/Source/Honglou/Private/RubyCabinetCodec.cpp) |

## v8　從操作讀到程式

1. **第一人稱**　看 [RubyJourney](UE/Source/Honglou/Private/RubyJourney.cpp) 如何讀取 `-FirstPerson` 和處理 **V**，再看 [RubyFolio](UE/Source/Honglou/Private/RubyFolio.cpp) 裡的暫停選單。兩條路都能切換視角。正常啟動沿用上次選擇。
2. **輿圖傳送**　按 **M** 後，由 [RubyAtlas](UE/Source/Honglou/Private/RubyAtlas.cpp) 分辨搜尋輸入、地名、房間與 **Shift** 點選的落腳處。**Tab** 換樓層，**T** 直接傳送，**Enter** 看指引，**F** 循路。可接著查 `CanTravel`、`Travel`、`Navigator::Reset`，看第一次怎麼進房、落點如何檢查，以及為什麼傳送後步行里程維持原值。行走時的 **T** 則由 `FRubyJourney::Press` 開啟設定。
3. **天氣**　從 **Y** 選單與 **1–8** 快選讀起。`RubyWeather.h` 定義隨景、晴朗、陰天、薄霧、細雨、大雨、飛雪和自然變化。`FRubyJourney::Wander` 推進遊園時間。看 [RubySeason](UE/Source/Honglou/Private/RubySeason.cpp) 如何混合前後兩種天氣，再看 [RubyAtmosphere](UE/Source/Honglou/Private/RubyAtmosphere.cpp) 怎麼按遮蔽範圍安排雨雪。地面濕度與空中降雨量分開計算。
4. **語言與閱讀**　**L** 切介面，**J** 開書，閱讀時 **B** 輪換原文、英譯與對讀。可從 [RubyLanguage](UE/Source/Honglou/Private/RubyLanguage.cpp) 和 [RubyReader](UE/Source/Honglou/Private/RubyReader.cpp) 看地名與段落如何對上。
5. **製作中的劇情**　影片保留中文旁白與對白。**U** 單獨切換繁中、英文字幕，可追蹤 `bEnglishSubs` 在 [RubyJourney](UE/Source/Honglou/Private/RubyJourney.cpp) 與 [RubyOverlay](UE/Source/Honglou/Private/RubyOverlay.cpp) 之間的用途。英文配音計畫已取消。

`TravelCheck.inl` 與 `WeatherCheck.inl` 分別檢查到訪、里程、樓層、視角，和同機位天氣變化、室內遮蔽、存讀與舊格式。這些封裝測試使用獨立記錄，執行時需要遊戲資產。實際跑過的項目與結果見 [v8 更新紀錄](UPDATES.md#v8-zh)。

## 來源與範圍

- 文學底本為《紅樓夢》程甲本。原著、後來的校訂、數位轉錄及本作改編各自有不同的權利範圍。情榜是遊戲選角設計。地圖呈現根據文本、建築與器物參照做出的空間推想。
- 以 [Unreal Engine](https://www.unrealengine.com/eula/unreal) 製作。此處只有專案端程式，排除 Epic 引擎本體、引擎原始碼、編輯器工具、二進位及素材庫。配置節錄已移除本機設定與識別資訊。
- 部分製作腳本以 [Kokoro](https://huggingface.co/hexgrad/Kokoro-82M-v1.1-zh)、[LivePortrait](https://github.com/KlingAIResearch/LivePortrait)、[PyTorch](https://pytorch.org/) 或 [FFmpeg](https://ffmpeg.org/) 等外部元件為前提。這些專案各有授權，本儲存庫不包含其程式、權重或訓練資料。
- 公開原始碼目錄省略人物參考、附件、字型、模型、音訊、影片、關卡、小說全文、建置產品、私有素材與各類憑證。部分手工整理的資料和腳本尚未推送。公開原創程式碼採 MIT，單獨取得本庫無法重建可玩版本。
- 首頁「通靈寶玉」四格表情包由 ChatGPT 的圖像生成工具為本企劃繪製，供開發手記使用。它不代表實機中的人物或遊園畫面。
- 使用 AI 輔助製作與校對。權利聲明只涵蓋依法受保護且權利人有權授權的部分。讀者使用平台之權利見 [GitHub 條款](https://docs.github.com/en/site-policy/github-terms/github-terms-of-service#5-license-grant-to-other-users)。

<a id="english"></a>
## Reading the code

**陳耀川（CHEN YAO CHUAN） · 星海奧拓 StarSea · 天河菁英超級聯盟 · With support from 6.3 astra**

The [Free Roam v8 Windows download](https://github.com/yao98r/honglou-rumeng/releases/tag/free-roam-v8) contains an offline garden, map and reader in Traditional Chinese and English. The source tree is a selection of project code and production scripts. The character films and story remain in local production and have no public release yet.

### Follow a v8 action through the code

1. **First person.** [RubyJourney](UE/Source/Honglou/Private/RubyJourney.cpp) handles `-FirstPerson` and **V**. [RubyFolio](UE/Source/Honglou/Private/RubyFolio.cpp) adds the same switch to the pause menu. A normal launch restores the last view. [RubyCompany](UE/Source/Honglou/Private/RubyCompany.cpp) controls the silhouette.
2. **Map travel.** Press **M** and follow [RubyAtlas](UE/Source/Honglou/Private/RubyAtlas.cpp) through text entry, floor selection with **Tab**, named rooms and a **Shift-click** on the map. **T** travels to a safe destination, even on a first visit. **Enter** shows directions and **F** follows the route. Look for `CanTravel`, `Travel` and `Navigator::Reset` to see how the game checks landings and preserves walking distance. While walking, **T** opens settings.
3. **Weather.** Start with **Y** and keys **1–8** in the menu. `RubyWeather.h` defines Seasonal, Clear, Overcast, Mist, Drizzle, Rain, Snow and Dynamic. `FRubyJourney::Wander` advances the forecast during exploration. [RubySeason](UE/Source/Honglou/Private/RubySeason.cpp) blends conditions while [RubyAtmosphere](UE/Source/Honglou/Private/RubyAtmosphere.cpp) uses the shelter map to place rain and snow. Rainfall and surface wetness have separate values.
4. **Reading.** **L** changes the interface, **J** opens the book and **B** cycles through the original, the English draft and parallel text. Follow [RubyLanguage](UE/Source/Honglou/Private/RubyLanguage.cpp), [RubyReader](UE/Source/Honglou/Private/RubyReader.cpp) and [RubyParallel](UE/Source/Honglou/Private/RubyParallel.inl).
5. **Story production.** Follow `RubyTale` into `RubyCompany` and compare cut timings with the narration and dialogue tracks in `voicebank.py`. The films keep Mandarin audio. **U** switches between Traditional Chinese and English subtitles. Follow `bEnglishSubs` into [RubyOverlay](UE/Source/Honglou/Private/RubyOverlay.cpp). The English dub has been cancelled.

`TravelCheck.inl` and `WeatherCheck.inl` cover visits, distance, floors, camera views, changes in weather from a fixed camera, shelter and old saves. The packaged tests use isolated saves and require game assets. See the [v8 test log](UPDATES.md#v8-en) for the actual results.

### Sources and scope

The Chengjia edition is the literary basis for this interpretation. Its text, later transcriptions, original game adaptations and third-party components have distinct rights. The character selection and spatial reconstruction are creative interpretations. The project uses AI-assisted workflows.

The public snapshot excludes engine and editor code, external packages, weights, fonts, reference images, manuscript files, archive data, media, levels, private settings and packaged builds. Some scripts depend on those inputs. You may adapt and redistribute the original code under MIT. A complete build requires additional assets. [Read the full terms](LICENSE.md).

## v7　從遊園測試看鏡頭 · Camera checks

以下記錄 v7 當時的測試。當時試過的雙語語音已改為中文原聲搭配中英字幕。

The checks below describe v7. The current story uses Mandarin audio with a choice of Traditional Chinese or English subtitles.

在 [RubyWalk.cpp](UE/Source/Honglou/Private/RubyWalk.cpp) 看視線、距離與轉彎如何計算，在 [RubyDoorsCore.h](UE/Source/Honglou/Private/RubyDoorsCore.h) 看門扇移動時的碰撞判斷。[RambleCheck.inl](tools/RambleCheck.inl) 是純遊園封裝的實機測試，使用獨立存檔。[RubyBilingualTests.inl](UE/Source/Honglou/Private/RubyBilingualTests.inl) 另測劇情播放、兩種語言和返回園林。

The Free Roam test exercises the packaged game with separate saves. The story checks cover playback, voice and subtitle changes and the camera on return. These tests depend on assets outside the public source tree.
