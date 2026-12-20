<div align="center">

# 紅樓入夢

**《紅樓夢》場景重現**  
*A Dream of Red Mansions · Recreating the world of Dream of the Red Chamber*

**CHEN YAO CHUAN　｜　星海奧拓 StarSea　｜　天河菁英超級聯盟**

一人開發　／　Unreal Engine 5.9　／　正心中學高中生的個人作品

**歡迎各大專院校及國立故宮博物院洽詢**　[stu310111@gmail.com](mailto:stu310111@gmail.com)  
最近忙著準備學測，回信會慢一些。引用可先來信，[學測結束後開始審理](#contact)，需獲事前書面同意。  
*University and museum enquiries welcome. Quotation requests will be reviewed after my entrance exam.*

[開發手記與預告](NOTES.md)　·　[多語名稱](#names)　·　[English](#english)　·　[原始碼導覽](SOURCES.md)　·　[引用與權利](LICENSE.md)　·　[聯絡我](#contact)

</div>

> 第四十五回，秋雨落在瀟湘館外。寶玉穿了蓑衣要走，黛玉從書架上取下一盞玻璃繡球燈。  
> 我想讓你在讀到這裡時，能闔上書，自己走一趟那段夜路。

這是一款從《紅樓夢》程甲本一百二十回出發的 3D 宅園漫遊與敘事遊戲。你可以沿著水面找一座橋，從橋邊轉進院子，再穿過房門，回頭看看來時的路。書裡寫得清楚的地方循著原文做，留白處參照清代建築和器物補足。園子的格局包含推想，讀者可以回到原文，看看自己心中的大觀園有何不同。

**© 2026 CHEN YAO CHUAN**　原始碼公開供閱讀。引用須另獲事前書面同意，禁止改作及另行散布。依法允許及 GitHub 平台必要權限依[完整聲明](LICENSE.md)辦理。

## 做這座園子的人

我是 **CHEN YAO CHUAN**，正心中學的高中生。《紅樓入夢》的開發團隊只有一個人，就是我。程式、美術、翻譯與聲音製作有 AI 工具協助。這是我的個人作品。

最難畫的線，是從一扇門走到另一扇門。小說寫人掀簾進去，接著就能說話。我卻得先想清楚簾子掛在哪面牆、進門能看見誰的座位，還有鏡頭跟進去時，會不會一頭撞上門框。

還有一件比穿牆更讓我緊張的事。

> 賈府的門，我一扇一扇修到能進去了。學測快到了，我連自己能進哪間大學的門都還不知道。  
> 最怕最後大觀園蓋完了，我卻沒學校念。  
> 想說先來拋磚引玉。磚我已經鋪滿大觀園了，玉也在寶玉身上。**請問哪間大學願意把我錄取，讓我有個地方寫續集？**  
> 宿舍不用太大。我試過了，蓋一座大觀園真的很累。

[讀開發手記，看看一盞燈怎麼牽動一整段戲 →](NOTES.md)

<a id="contact"></a>
## 洽詢與引用申請

**歡迎各大專院校及國立故宮博物院來信交流。** 如果您對古典文學、園林空間、文物考證或數位展示有興趣，我很想聽聽您的看法。

最近我白天要上課，還得準備學測。大觀園裡可以存檔，考場上可沒有讀檔重來，所以這陣子真的很忙，回信可能會慢一些。

**學測結束後，我會開始處理引用申請。** 現在可以先來信，請附上想引用的版本、檔名與段落、用途及刊載處。寄出申請或收到收件回覆都不代表獲准。須經授權的引用，請等我明確書面同意後，再依同意範圍使用。

**聯絡 CHEN YAO CHUAN**　[stu310111@gmail.com](mailto:stu310111@gmail.com)

## 為什麼目前只公開部分原始碼？

我還在寫學習歷程，也還沒把各階段的成果整理、測試和推送完。我想留下讓人看得懂的過程。譬如一張好看的園景圖，說不清楚玩家為什麼會卡在門口。把失敗的路線、修改的理由和再走一次的結果排在一起，才看得出來我在這裡學到了什麼。

所以我先公開自己能授權的程式碼供大家閱讀。遊戲用到的引擎、字型、聲音模型和參考資料各有使用條件，我也不能替別人授權。之後會分批補上驗證過的內容。後續公開範圍和權限以當時的版本說明為準。

## 目前可以走到哪裡

| 內容 | 目前進度 |
| --- | --- |
| 純遊園 | 繁體中文 Windows 版已在本機封裝並通過首輪實機測試。模糊人影帶路，可開輿圖、選路線、進屋、翻原著、拍照、存讀進度，沒有劇情對白。 |
| 情榜與劇情 | 已設計 17 個主視角。長輩在故事中登場。沿途指引接上寫實人物影片，從木石前盟走入一百二十回。影片仍在分批製作與校對。 |
| 雙語 | 繁體中文與 English。介面、地名、字幕、配音切換和全書逐段對讀仍在製作，完成後會分項記錄測試結果。 |
| 公開內容 | 此處收錄供閱讀的原創原始碼與製作筆記。可執行檔、場景資產、影音與模型權重沒有上傳，本庫無法單獨建置完整遊戲。 |

**下次預告　｜　瀟湘館的一場雨**  
在遊園裡認路，再看第四十五回寶玉折回來的那一刻。下一篇手記會拿同一句旁白，比較停頓、雨聲和字幕怎樣配合。另會公布雙語切換的實測畫面。進度按實際驗收更新，日期尚未定。

<a id="names"></a>
## 世界各地怎麼稱呼這座園子

以下為遊戲各語暫譯名與簡介。**目前規劃的遊戲語言為繁體中文與英語**，其他語言先提供作品介紹。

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
<summary>情榜十七人與園中地名　·　Characters and places</summary>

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

In Chapter 45, Baoyu is about to walk out into the autumn rain. Daiyu reaches for a glass lantern on a bookshelf. I wanted to be able to close the book at that moment, step outside Bamboo Lodge and find my own way home in the dark.

I’m **CHEN YAO CHUAN**, a student at Sacred Hearts High School (正心中學). This is my own one-person project. I use AI tools to help with programming, art, translation and audio. The game draws on the 120 chapters of the Chengjia edition. I use Qing architecture and everyday objects to interpret spaces the novel leaves open.

A character can step through a curtain in a few words. For me that means figuring out which wall holds the door, what the visitor can see from it and whether the camera can follow without getting stuck. Meanwhile Taiwan’s university entrance exam is coming up. I’ve got the gates of the Jia estate to open. I’m still waiting to see which university will open its gates to me.

There’s a Chinese saying about offering a brick in the hope of getting jade in return. I’ve laid enough bricks to pave Grand View Garden, and Baoyu already has the jade. **Would any university care to trade me an acceptance letter instead?** A small dorm room will do. I’ve learned how much work it takes to build a whole garden.

I’m still putting my learning portfolio together. Testing and uploads are ongoing. I want to show what went wrong, why I changed it and what happened on the next walk through the garden. I’m sharing selected source for reading while I assemble that record. Third-party assets have their own terms, and I can only grant rights I hold.

The Traditional Chinese garden build has passed an initial local Windows playtest. Story films, seventeen playable perspectives, English voices, language switching and a parallel reader are in development. The next preview returns to Bamboo Lodge in the rain.

This repository is a **source snapshot for reading**. It omits the engine, editor tools, game assets, recordings, weights and Windows build. It cannot produce the full game on its own. See [the development journal](NOTES.md) and [the source guide](SOURCES.md).

### Enquiries and quotation requests

I welcome enquiries from universities, colleges and the National Palace Museum, especially about classical literature, gardens, historical objects and digital exhibitions. I’m busy with school and preparing for Taiwan’s university entrance exam, so replies may take a little longer than usual.

You can email [stu310111@gmail.com](mailto:stu310111@gmail.com) now. I’ll begin reviewing quotation requests **after the exam**. Please identify the revision, file, passage, purpose and publication venue. A submission or acknowledgement is not authorization. Where permission is required, please wait for my express written consent.

**© 2026 CHEN YAO CHUAN. All rights reserved.** Prior written consent is required for quotations. No adaptation or redistribution. Uses permitted by applicable law and GitHub’s terms remain unaffected. Read the [full rights notice](LICENSE.md).
