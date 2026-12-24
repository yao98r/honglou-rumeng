# 從一扇門讀起 · A guide to the source

**陳耀川（CHEN YAO CHUAN）　｜　星海奧拓 StarSea　｜　天河菁英超級聯盟**  
[首頁](README.md)　·　[開發手記](NOTES.md)　·　[權利聲明](RIGHTS.md)

這裡收錄《紅樓入夢》的遊戲執行程式原始碼、部分資料整理及影音製作程式。下列路線可以順著一次遊戲操作讀下去。

| 想知道的事 | 先讀 | 接著讀 |
| --- | --- | --- |
| 玩家如何沿宅園走動 | [RubyWalk](UE/Source/Honglou/Private/RubyWalk.cpp) | [RubyDoors](UE/Source/Honglou/Private/RubyDoors.cpp) |
| 哪些按鍵控制鏡頭 | [玩家輸入](UE/Source/Honglou/Private/HonglouGameMode.cpp) | [視角及步行](UE/Source/Honglou/Private/RubyWalk.cpp) |
| 中英文怎麼接上書頁 | [介面用語](UE/Source/Honglou/Private/RubyLanguage.cpp) | [段落對讀](UE/Source/Honglou/Private/RubyParallel.inl) |
| 何處能通往下一站 | [RubyAtlas](UE/Source/Honglou/Private/RubyAtlas.cpp) | [RubyJourney](UE/Source/Honglou/Private/RubyJourney.cpp) |
| 季節與身影怎麼呈現 | [RubySeason](UE/Source/Honglou/Private/RubySeason.cpp) | [背影著色器](UE/Utilities/RubySeason/silhouette.hlsl) |
| 如何讀情榜和原著 | [十七個視角](UE/Utilities/RubyTale/players.py) | [RubyReader](UE/Source/Honglou/Private/RubyReader.cpp) |
| 字體與介面如何排版 | [RubyTypography](UE/Source/Honglou/Private/RubyTypography.cpp) | [RubyFolio](UE/Source/Honglou/Private/RubyFolio.cpp) |
| 從劇情走進影片 | [RubyTale](UE/Source/Honglou/Private/RubyTale.cpp) | [RubyCompany](UE/Source/Honglou/Private/RubyCompany.cpp) |
| 角色聲音何時進場 | [剪接時間](cinema/continuity.py) | [旁白與對白分軌](cinema/voicebank.py) |
| 如何回到上次的位置 | [RubyCabinet](UE/Source/Honglou/Private/RubyCabinet.cpp) | [存檔格式](UE/Source/Honglou/Private/RubyCabinetCodec.cpp) |

## 來源與範圍

- 文學底本為《紅樓夢》程甲本。原著、後來的校訂、數位轉錄及本作改編各自有不同的權利範圍。情榜是遊戲選角設計。地圖呈現根據文本、建築與器物參照做出的空間推想。
- 以 [Unreal Engine](https://www.unrealengine.com/eula/unreal) 製作。此處只有專案端程式，排除 Epic 引擎本體、引擎原始碼、編輯器工具、二進位及素材庫。配置節錄已移除本機設定與識別資訊。
- 部分製作腳本以 [Kokoro](https://huggingface.co/hexgrad/Kokoro-82M-v1.1-zh)、[LivePortrait](https://github.com/KlingAIResearch/LivePortrait)、[PyTorch](https://pytorch.org/) 或 [FFmpeg](https://ffmpeg.org/) 等外部元件為前提。這些專案各有授權，本儲存庫不包含其程式、權重或訓練資料。
- 公開版省略人物參考、附件、字型、模型、音訊、影片、關卡、小說全文、建置產品、私有素材與各類憑證。部分手工整理的資料和腳本尚未推送。公開原創程式碼採 MIT，單獨取得本庫無法重建可玩版本。
- 首頁「通靈寶玉」四格表情包由 ChatGPT 的圖像生成工具為本企劃繪製，供開發手記使用。它不代表實機中的人物或遊園畫面。
- 使用 AI 輔助製作與校對。權利聲明只涵蓋依法受保護且權利人有權授權的部分。讀者使用平台之權利見 [GitHub 條款](https://docs.github.com/en/site-policy/github-terms/github-terms-of-service#5-license-grant-to-other-users)。

## Reading the code

Follow a walk through `RubyWalk`, `RubyDoors` and `RubyAtlas`. For the story, follow `RubyTale` into `RubyCompany` and compare the cut timings with the two speech buses in `voicebank.py`. The guide links to project code only.

The Chengjia edition is the literary basis for this interpretation. Its text, later transcriptions, original game adaptations and third-party components have distinct rights. The character selection and spatial reconstruction are creative interpretations. The project uses AI-assisted workflows.

The public snapshot excludes engine and editor code, external packages, weights, fonts, reference images, manuscript files, archive data, media, levels, private settings and packaged builds. Some scripts depend on those inputs. You may adapt and redistribute the original code under MIT. A complete build requires additional assets. [Read the full terms](LICENSE.md).

## v7　從遊園測試看鏡頭 · Camera checks

在 [RubyWalk.cpp](UE/Source/Honglou/Private/RubyWalk.cpp) 看視線、距離與轉彎如何計算，在 [RubyDoorsCore.h](UE/Source/Honglou/Private/RubyDoorsCore.h) 看門扇移動時的碰撞判斷。[RambleCheck.inl](tools/RambleCheck.inl) 是純遊園封裝的實機測試，使用獨立存檔。[RubyBilingualTests.inl](UE/Source/Honglou/Private/RubyBilingualTests.inl) 另測劇情播放、兩種語言和返回園林。

The Free Roam test exercises the packaged game with separate saves. The story checks cover playback, voice and subtitle changes and the camera on return. These tests depend on assets outside the public source tree.
