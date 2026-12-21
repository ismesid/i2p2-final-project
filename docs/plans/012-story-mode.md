# 012 — 故事模式劇情：依角色與勝負變化的對話、分鏡、角色講話動畫、打字機字幕、劇情配樂

| 欄位 | 內容 |
|---|---|
| 狀態 | **第 2 輪 AI 審查通過 → 依組員 A 授權視為核准**（2026-12-21），實作中 |
| 負責組員 | 組員 A |
| 撰寫 AI | Claude（Opus）；部分程式交給 Claude Sonnet 子代理（見 §4） |
| 建立日期 | 2026-12-21 |
| 核准日期 | 2026-12-21（AI 審查通過即視為核准——組員 A 授權） |
| 對應 proposal 章節 | §6 系統功能「故事模式：三關依序 + 劇情對話（立繪、逐字顯示）+ 結局」 |

**流程授權（組員 A 2026-12-21）**：本計畫 AI 審查通過即視為核准；實作期間**不停下請組員 A 試玩或確認**，由 Claude 自己截圖驗證＋獨立子代理程式審查，沒問題就繼續做到完成（M1a → M1b → M2）。每段完成在對話框簡短回報並附試玩清單，但不等待回覆。

## 1. 目標
目前故事模式的劇情只是 `PlaceholderScene`（灰底一段字＋Continue）。做完之後：
1. 序章、第 1→2 關之間、第 2→3 關之間、結局共 **4 段劇情**，由**兩位玩家選到的角色**說話；勝方、敗方的台詞依角色不同（例如 Bob 贏了說「……答案是 B。」、Student 輸了說「等等，這題我會……」）。
2. 校長 **高維園** 是讓大家沒有宿舍的幕後黑手：序章以黑色剪影登場散播「魔幻蝸牛殼」傳說，第 2→3 關現身宣布物資不足，結局被兩人聯手揭穿。
3. **分鏡**：劇情像動畫一樣有鏡頭——全景、推近說話者、雙人鏡頭、橫移、電影黑邊、對峙切入、滿版事件插畫（CG）。
4. **講話動畫**（2D 劇情遊戲常見做法）：立繪對嘴、眨眼、呼吸、換表情彈一下、說話者往前突出、驚訝跳起、生氣抖動、頭上情緒符號。
5. 字幕像打字機一個字一個字出現，每個角色的「嗶嗶聲」音高不同。
6. 劇情時間播專屬背景音樂（4 首，依氣氛切換）。
7. 故事模式兩位玩家**選定一個角色玩完三關**，而且兩人**不能選同一個角色**。

## 2. 範圍
- **要做**：劇情系統（`StoryScene`、`StoryScript`、`StoryActor` 階層、`StoryCamera`、`src/ui/TypewriterText`、`src/ui/DialogBox`）、劇本資料檔、`StoryFlow` 改寫、選角限制、劇情 BGM 與打字音效、M2 美術（立繪、事件 CG、背景，GPT 生成，**不使用 GPT 6.3 Astra**，prompt 由 Claude 參考 011 寫法撰寫並由 Claude 驗收）。
- **不做**：
  - **不改第三關（`src/games/dandori/`）任何檔案**（組員 A 指示，隊友會改）。第三關隊長目前是藍／紅圓圈，改畫角色請隊友配合（§6-1）。
  - **不改 `src/core/AudioManager`**：打字音高用預先做好的 5 個音效檔（第 1 輪 🔴-1）。
  - 不做選項分支、存檔續玩、語音；不改自由模式、搶蝸牛殼與對打的玩法。
  - 不改 proposal：proposal 已承諾「劇情對話（立繪、逐字顯示）+ 結局」；高維園當反派屬於劇情內容。

## 3. 設計

### 3.1 故事大綱
| 角色 | 個性（台詞風格） | 打字音 |
|---|---|---|
| Student 學生 | 熬夜趕作業的認真大學生，愛吐槽，講話帶數學／證明梗 | 中音 |
| Roachy 蟑螂 | 自稱「這棟宿舍住最久的原住民」，怕光，激動時「誰開燈的！」；講話快 | 高音、快 |
| Bob | 光頭、寡言，話很短，滿口考試劃卡梗（2B、答案是 B）；講話慢 | 低音、慢 |
| Mystery 神秘人 | 問號頭西裝，講話總是問句，像助教「這題會考嗎？」 | 中高音 |
| 高維園（校長） | 笑咪咪「同學們～」，其實想把宿舍頂樓改成私人菜園（呼應搶蝸牛殼裡他待在左上農地） | 很低 |

故事因果：床位只剩一個 → 高維園散播「擁有魔幻蝸牛殼保證抽中宿舍」→ **第一關**搶殼 → 沒搶到的人不服，到頂樓決鬥 → **第二關**保衛／搶奪 → 高維園宣布兩人都有床位，但物資「剛好」只有一份 → **第三關**搶物資，勝者住豪華宿舍、敗者住破舊宿舍（平手都住普通宿舍）→ 兩人在頂樓發現高維園的菜園和藏起來的物資 → 聯手揭穿，高維園逃跑，物資回到宿舍。

**身份與敏感題材處理**（第 1 輪 🟡-6）：**組員 A 2026-12-21 決定高維園是校長**（與 proposal §3 一致；搶蝸牛殼程式內的類別名 `DormSupervisor` 與註解不在本計畫範圍，不改）。劇情維持純搞笑：動機只有「想蓋私人菜園」，**不提真實的學校政策、宿舍制度或時事**，結局他被揭穿逃跑而已；Demo 被問到時說明是虛構的搞笑角色。

### 3.2 角色代號、站位與勝負分支
| 代號 | 意思 |
|---|---|
| `P1`、`P2` | 兩位玩家選的角色 |
| `W`、`L` | **剛結束那一關**的勝方、敗方（平手時 `W`＝P1、`L`＝P2，並改播平手版） |
| `KAO` | 高維園 |

- **站位固定**（第 1 輪 🟢-11）：P1 永遠站左（x≈320）、P2 永遠站右（x≈960），和選角、小遊戲的「P1 左、P2 右」一致；`W`／`L` 只決定**誰說話、誰擺什麼姿勢**。KAO 預設站中間（x≈640），`edge` 站位＝右緣外一半（探頭）。
- 側身影格（`fight_*`）：站左邊面向右、站右邊用 `ALLEGRO_FLIP_HORIZONTAL` 面向左（都面向畫面中央）。
- **分支規則**（第 1 輪 🟡-3；只看「剛結束那一關」）：

| 步驟 | 播放的場景 |
|---|---|
| 序章 | `prologue` |
| 第 1 關後 | 有勝負 → `after1`；平手 → `after1_draw`（**保險用**：搶蝸牛殼目前不會平手，正常遊玩不會出現，用截圖目標驗證） |
| 第 2 關後 | 第 2 關平手 → `after2_draw`；第 2 關勝方＝第 1 關勝方 → `after2_defend`；否則（含第 1 關平手）→ `after2_steal`。之後都接 `after2_common` |
| 結局 | 第 3 關有勝負 → `ending_win`；平手 → `ending_draw`；之後都接 `ending_common` |

- **記錄勝負的時機**（第 1 輪 🟢-8）：在 `StoryFlow::next()` 裡、`goToStep` 之前：若 `STEPS[storyStep].isGame && lastResult.game == STEPS[storyStep].game`，則 `storyOutcomes[關卡] = lastResult.outcome`（step 1→0、3→1、5→2）。因為結算畫面按 Next Stage 才會呼叫 `next()`，Restart 重打時記到的一定是**最後一次**的結果。`storyOutcomes` 初值 `{Draw, Draw, Draw}`，`StoryFlow::start` 時重設。`StoryScene` **不寫入 `lastResult`**（對打靠 `lastResult.game == Crown` 判斷守護者）。

角色專屬台詞放 `lines.txt`，劇本寫 `@鍵名` 就從說話者的角色取。每個角色 9 句：`intro`、`taunt`、`s1_win`、`s1_lose`、`s2_win`、`s2_lose`、`s3_win`、`s3_lose`、`team_up`（共 36 句）。

### 3.3 劇本與分鏡表
> 「鏡頭」欄：`全景`＝`CAM wide`；`近 X`＝`CAM close X`（推近 X，1.6 倍）；`雙人`＝`CAM two`；`橫移`＝`CAM pan`；`黑邊`＝`LETTERBOX on`；`對峙`＝`CUTIN`；`CG`＝滿版事件插畫。表情：n＝normal、h＝happy、u＝upset。〔〕是動作。

**prologue（序章）** — 背景：宿舍公告欄夜景｜BGM：日常
| # | 鏡頭 | 內容 |
|---|---|---|
| 1 | 黑畫面 | 旁白：清大宿舍抽籤季。今年，床位只剩最後一個。 |
| 2 | 橫移（由左到右掃過公告欄） | 〔背景淡入〕旁白：公告欄上只有一行字——「剩餘床位：1」。 |
| 3 | 全景 | 〔P1 從左走進〕P1（n）：`@intro` |
| 4 | 全景 | 〔P2 從右走進〕P2（n）：`@intro` |
| 5 | 雙人 | 〔兩人對看〕P1（n）：……看來我們都是來搶最後一個床位的。 |
| 6 | 黑邊＋CG「剪影」 | 〔燈閃 `FLASH`；BGM 換反派；滿版 CG：高維園黑色剪影站在月光下〕KAO：同學們～聽說擁有「魔幻蝸牛殼」的人，保證抽中宿舍喔～ |
| 7 | 黑邊、全景 | 〔CG 淡出，中央站著 KAO 剪影 `SILHOUETTE`〕KAO：蝸牛殼就在校園草地上。先搶到的人……床位就是你的。嘿嘿嘿……〔剪影淡出，黑邊收起〕 |
| 8 | 近 P2 | 〔P2 頭上「！」〕P2（h）：`@taunt` |
| 9 | 近 P1 | P1（h）：`@taunt` |
| 10 | 標題卡 | 第一關：搶蝸牛殼！ |

**after1（第 1 關後）** — 背景：湖畔 `lakeside_bg`｜BGM：鬥志
| # | 鏡頭 | 內容 |
|---|---|---|
| 1 | 全景 | 〔W 舉著蝸牛殼 `POSE W shell`、L 挫敗 `POSE L lose`〕 |
| 2 | 近 W | W（h）：`@s1_win` |
| 3 | 近 L | 〔L 抖動〕L（u）：`@s1_lose` |
| 4 | 對峙 | 〔畫面斜切兩半，左右各一張立繪；L 那側閃紅〕L（u）：我不服！敢不敢到宿舍頂樓，堂堂正正打一場？ |
| 5 | 對峙 | W（h）：好啊。我就在頂樓守著這個殼。 |
| 6 | 全景 | 〔KAO 從右緣探出半個身子 `ENTER KAO edge`，兩人沒發現〕KAO：嘿嘿……打得越兇越好。〔KAO 縮回 `EXIT KAO right`〕 |
| 7 | 標題卡 | 第二關：蝸牛殼保衛戰！ |

**after1_draw**（保險用）— 同背景：旁白「時間到——誰都沒拿穩蝸牛殼！」→ 雙人：P1（u）「剛剛明明是我先碰到的！」→ P2（u）「才怪！那就到頂樓分個高下！」→ 同 after1 第 6 句 → 標題卡。

**after2_defend／after2_steal／after2_draw** — 背景：宿舍頂樓 `rooftop_bg`｜BGM：鬥志
- defend：全景〔W 勝利姿勢、L 挫敗〕→ 近 W：W（h）`@s2_win` → 近 L：L（u）`@s2_lose` → 雙人：W（h）「殼還是我的，回去好好睡吧。」
- steal：全景〔W 舉殼〕→ 近 W〔W 跳起〕：W（h）「這個殼，現在是我的了！」→ W（h）`@s2_win` → 近 L：L（u）`@s2_lose`
- draw：全景〔兩人挫敗〕→ 旁白「兩人打到精疲力盡，誰也贏不了誰。」→ 雙人：P1（u）「……呼、呼……算你厲害。」→ P2（u）「你也是……」

**after2_common（高維園現身）** — 同背景｜BGM：反派
| # | 鏡頭 | 內容 |
|---|---|---|
| 1 | 黑邊、全景 | 〔KAO 從右邊走進中間（真面目）〕KAO（h）：恭喜兩位同學～你們都拿到宿舍資格了！ |
| 2 | 雙人 | 〔P1、P2 頭上「！」〕P1（n）：都拿到了？那剛剛打那麼兇是為了什麼？ |
| 3 | 近 KAO | KAO（n）：不過嘛……今年宿舍的物資「剛好」不夠。床墊、吹風機、泡麵……都只有一份。 |
| 4 | 近 KAO（再推近） | KAO（h）：派出你們的小精靈搬吧！搬得多的人住好房間，輸的人嘛……祝你睡得安穩～ |
| 5 | 全景 | 〔KAO 走出右邊，黑邊收起；P2 頭上「…」〕P2（u）：這個校長……是不是怪怪的？ |
| 6 | 標題卡 | 第三關：宿舍物資爭奪戰！ |

**ending_win／ending_draw** — BGM：結局
- win：背景左右對切（**勝方那一側**是豪華宿舍、敗方那一側是破舊宿舍；P1 永遠在左，所以 P2 贏時左右圖對調）→ 近 W〔W 跳兩下〕：W（h）`@s3_win` → 近 L〔白閃 `FLASH`、L 抖動〕：L（u）`@s3_lose`
- draw：背景普通宿舍 → 全景：旁白「物資剛好平分，兩人住進一樣普通的宿舍。」→ 近 P1：P1（n）「普通……其實也不錯啦。」→ 近 P2：P2（h）「至少有床。」

**ending_common（揭穿）** — 背景：頂樓菜園夜景｜BGM：反派 → 結局
| # | 鏡頭 | 內容 |
|---|---|---|
| 1 | 黑畫面 | 旁白：那天晚上，兩人在頂樓聽見奇怪的聲音…… |
| 2 | 橫移 | 〔背景淡入；KAO 背對畫面站中間 `POSE KAO back`〕P1（u）：頂樓什麼時候多了一座菜園？ |
| 3 | 近 KAO | 〔KAO 轉身 `POSE KAO front`、抖動 `SHAKE KAO`、頭上汗滴〕KAO（u）：啊、啊這個…… |
| 4 | 近 P2 | P2（u）：蝸牛殼的傳說、物資不夠……全都是你搞的鬼？ |
| 5 | CG「菜園」 | 〔滿版 CG：KAO 站在一堆泡麵、床墊、吹風機旁邊的菜園裡得意大笑〕KAO（h）：呵呵……宿舍空出來，頂樓就能蓋我的豪華菜園啦！ |
| 6 | 全景 | 〔CG 淡出；P1、P2 往中間走一步 `MOVE P1 420`、`MOVE P2 860`〕P1（h）：`@team_up` |
| 7 | 對峙 | P2（h）：`@team_up` |
| 8 | 全景 | 〔畫面震動 `SHAKE`；KAO 頭上怒氣→汗滴〕KAO（u）：兩、兩個一起上？這不在計畫裡啊——！〔KAO 快速走出右邊 `EXIT KAO right fast`〕 |
| 9 | 全景 | 〔BGM 換結局〕旁白：被藏起來的物資，終於回到了宿舍。 |
| 10 | 黑邊 | 旁白：清大宿舍抽籤季，落幕。……明年見？ |
| 11 | 標題卡 | THE END |

**角色專屬台詞（`lines.txt` 初稿）**
| 鍵 | Student | Roachy | Bob | Mystery |
|---|---|---|---|---|
| intro | 床位只剩一個？我的作業還沒寫完欸…… | 這棟宿舍的每道牆縫，我都住過！ | ……床位。 | 宿舍抽籤……會考嗎？ |
| taunt | 讓我證明給你看，床位是我的。 | 本地人的地盤，外來的別想搶！ | ……答案只有一個。 | 你確定你準備好了嗎？ |
| s1_win | 證明從略——殼是我的。 | 嘿嘿，草地的每個角落我都熟！ | ……答案是 B。 | 這題會考嗎？會。你剛剛考完了。 |
| s1_lose | 等等，這題我會……再給我一次機會！ | 嗚……誰開燈的啦！ | ……我需要重新劃卡。 | ……這題，不在考試範圍吧？ |
| s2_win | 期末都撐過了，這點算什麼。 | 蟑螂可是打不死的！ | ……限用 2B，你用錯筆了。 | 問題解決了嗎？解決了。 |
| s2_lose | 我的原文書……還沒還圖書館…… | 翅膀……沒力了…… | ……橡皮擦呢？ | 為什麼……會這樣？ |
| s3_win | 有床、有桌子、有網路——這就是天堂！ | 好多泡麵！今晚開派對！ | ……滿分。 | 這間房間，是我的獎勵嗎？是的。 |
| s3_lose | 天花板在滴水……今晚又要熬夜了。 | 其實……破房間比較有家的感覺。 | ……我睡地板也行。 | 為什麼宿舍會漏水？ |
| team_up | 證明完畢：犯人就是你！ | 誰開燈——不對，誰藏的物資！ | ……你，劃錯卡了。 | 這題會考嗎？——會，現在就考你！ |

### 3.4 畫面、分鏡與講話動畫
**版面**（1280×720）：
```
┌──────────────────────────────────────────────┐
│ ▀▀▀▀▀▀▀▀▀▀▀▀（LETTERBOX 時上下黑邊 60 px）▀▀▀▀▀ │
│ 背景圖                                         │  ← 舞台層：背景＋角色＋情緒符號
│    〔P1 全身像〕      〔KAO〕      〔P2 全身像〕   │     （受 StoryCamera 縮放／平移）
│┌──────┐┌────────────────────────────────────┐│
││ 立繪  ││ 名牌：Student                        ││  ← UI 層：對話框（不受鏡頭影響）
││(對嘴) ││ 字幕一個字一個字出現……             ▼ ││     y 520–700
│└──────┘└────────────────────────────────────┘│
└──────────────────────────────────────────────┘
```
說話者是 P1／站左 → 立繪在對話框左邊；P2／站右 → 右邊；KAO → 右邊；旁白 → 沒有立繪、沒有名牌、文字置中斜體色（淡金色）。

**分鏡（`StoryCamera`）**：舞台層畫之前設一個 `ALLEGRO_TRANSFORM`（縮放＋平移），UI 層畫之前恢復成單位矩陣。鏡頭切換用 0.35 秒 ease-out 過渡（不是硬切；`CUT` 參數可硬切）。
| 指令 | 效果 |
|---|---|
| `CAM wide` | 1.0 倍、置中 |
| `CAM close <誰>` | 1.6 倍，對準該角色胸口（角色 x、腳底 y−220），畫面邊界不露出背景外 |
| `CAM two` | 1.25 倍，對準 P1、P2 中點 |
| `CAM pan <left\|right>` | 1.15 倍，2.5 秒從一側慢慢移到另一側 |
| `LETTERBOX on\|off` | 上下黑邊 0.3 秒滑入／滑出 |
| `CUTIN <左誰> <右誰>` | 對峙：畫面斜切成左右兩半（用 `al_draw_filled_polygon` 畫兩個平行四邊形底色＋速度線），各放一張放大的立繪（M1 用 `ui/portraits/*.png`，M2 換新立繪 normal 格），中間一道白色斜線；持續到下一個 `CAM` 指令 |
| `CG <路徑\|off>` | 滿版事件插畫，淡入 0.4 秒＋緩慢推近（1.0→1.06 倍，Ken Burns），`CG off` 淡出 |
| `FLASH` | 白閃 0.15 秒 |
| `SHAKE` | 全畫面震動 0.3 秒 |

**講話動畫**（市面 2D 劇情遊戲常見的做法）：
| 動畫 | 怎麼做 | 何時有 |
|---|---|---|
| 對嘴 | 立繪「閉嘴／張嘴」兩格：打字中每 0.08–0.12 秒切換（Roachy 快、Bob 慢），遇到標點、空白停在閉嘴，打完停在閉嘴 | M2（需新立繪；M1 用彈跳代替） |
| 眨眼 | 每 2–4 秒隨機換「閉眼」格 0.12 秒；說話、沒說話都會眨 | M2 |
| 呼吸 | 立繪與舞台角色待機時 y 方向縮放 1.00↔1.01（2.4 秒週期，sin） | M1a |
| 說話者突出 | 說話者全彩、立繪從外側滑進 12 px；舞台上說話者全彩，其他人乘 0.5 變暗、縮小 5% | M1a |
| 說話彈跳 | 舞台角色每打出一個字往上彈 3 px（`fight_idle` 2 格輪播） | M1a |
| 換表情彈一下 | 表情改變時立繪 1.0→1.05→1.0（0.15 秒） | M1a（M1 立繪只有一張，彈一下仍有效果） |
| 驚訝跳 | 台詞以「！」結尾時說話者自動跳一下（0.25 秒、12 px） | M1b |
| 抖動 | `SHAKE <誰>`：該角色左右抖 0.4 秒（±4 px） | M1b |
| 情緒符號 | `EMOTE <誰> <! ? sweat anger note dots>`：頭上跳出符號（程式畫：黃底黑字方塊「！」「？」、藍色水滴、紅色十字青筋、音符、三個點），0.8 秒，出現時彈一下 | M1b |

**動作指令**（舞台角色；全部用現有影格）：
| 指令 | 畫面 | 用到的影格 |
|---|---|---|
| `ENTER <誰> left\|right\|edge` | 從畫面外走到自己的固定站位（0.8 秒）；`edge`＝只走到右緣露出一半 | `walk_right_*`／`walk_left_*` |
| `EXIT <誰> left\|right [fast]` | 走出畫面（`fast` 0.4 秒） | 同上 |
| `MOVE <誰> <x>` | 走到指定 x（0.5 秒） | 同上 |
| `POSE <誰> idle\|win\|lose\|shell\|back\|front` | idle＝待機；win＝勝利（跳兩下）；lose＝挫敗；shell＝頭上舉蝸牛殼；back／front＝KAO 背對／正面 | 玩家：`fight_idle_*`、`fight_ult_2`（win，截圖確認四人都自然，不自然改用 `fight_idle_0`＋跳）、`fight_hit_0`（lose）、`objects/snail_shell.png`。KAO：`walk_down_0`（front）、`walk_up_0`（back） |
| `SILHOUETTE <誰> on\|off` | 畫成全黑剪影（`al_draw_tinted_bitmap` 黑色） | — |
| `HIDE <誰>` | 立即移出舞台 | — |
| `WAIT <秒>` | 等動畫播完 | — |

**背景與 BGM**（M1 用暫代圖，M2 換新圖）：
| 場景 | 背景（M2 新圖／M1 暫代） | BGM |
|---|---|---|
| prologue | `images/story/bg_bulletin.png`／暫代 `ui/mainmenu_background.png` 壓暗 | 日常 → 反派 |
| after1* | `maps/fighting/lakeside_bg.png`（沿用） | 鬥志 |
| after2_* | `maps/fighting/rooftop_bg.png`（沿用） | 鬥志 → 反派 |
| ending_win | `story/bg_room_luxury.png`＋`story/bg_room_shabby.png` 左右對切／暫代：`character_select_background` 左右兩半各加暖色／冷色濾鏡 | 結局 |
| ending_draw | `story/bg_room_normal.png`（豪華圖降彩度後處理產生）／暫代 `character_select_background` | 結局 |
| ending_common | `story/bg_rooftop_garden.png`／暫代 `rooftop_bg` 壓暗偏藍 | 反派 → 結局 |

`BG`、`BGM`、`CG` 指令都直接寫相對 `assets/` 的路徑（第 1 輪 🟢-13），改劇本不用重新編譯。BGM（已轉檔，下載區 HoliznaCC0，CC0）：
| 用途 | 檔案 | 來源曲 |
|---|---|---|
| 日常 | `audio/bgm/story_daily.ogg` | April Showers |
| 鬥志 | `audio/bgm/story_rival.ogg` | Walking Away（原 Sense Of Purpose，組員 A 試玩回饋太悲傷，2026-12-21 換成大調曲） |
| 反派 | `audio/bgm/story_villain.ogg` | Winter Blues（降調 0.84 倍＋低通，較陰暗） |
| 結局 | `audio/bgm/story_ending.ogg` | Spring At Last |

**打字機**：每秒 30 字（Roachy 36、Bob 22）；遇到「，、。！？…」多停 0.12 秒；每打 2 個字播一次說話者的打字音 `sfx/story_blip_<key>.wav`（5 個預先做好的音高版本：student／roachy／bob／mystery／kao；旁白不出聲）。
**操作**：F／,／Enter／Space：字還在打 → 立刻顯示整句；打完 → 下一句。ESC → 跳過整段劇情。右下角小字「F / , 繼續　ESC 跳過」。▼ 用 `al_draw_filled_triangle` 畫（不靠字型）。

### 3.5 程式設計
| 檔案 | 類別 | 職責 |
|---|---|---|
| `src/ui/TypewriterText.h/.cpp` | `TypewriterText` | 給 UTF-8 字串、字型、寬度：**先斷好行**再逐字顯示（避免顯示中途換行跳動）。斷行：逐 code point（`al_ustr_next`）走訪，量「這一行開頭到目前字元」的累積寬度（`al_ref_ustr` 子字串＋`al_get_ustr_width`），超過寬度就換行；`\n` 強制換行；標點（，。！？、…」）不放行首（往上一行擠）。斷好的每行存成 `std::string`、畫時用 `al_ref_cstr`（不留 `ALLEGRO_USTR*`，避免洩漏）。`update(dt)` 回傳這一幀新出現幾個字（給音效／對嘴用）、`showAll()`、`isDone()`、`currentCharIsPause()`、`draw(x, y, color)` |
| `src/ui/DialogBox.h/.cpp` | `DialogBox` | 畫對話框底板、名牌、立繪框位置（左／右／無）、閃爍 ▼（三角形）；內含一個 `TypewriterText` |
| `src/scenes/StoryScript.h/.cpp` | `StoryScript`、`StoryCommand` | 讀 `assets/data/story/scenes.txt`、`lines.txt`；`commands(sceneId)`；`characterLine(key, 鍵名)`（找不到回傳 `[缺台詞:student.s1_win]`，不當機）；`checkGlyphs(font)`：所有台詞每個 code point 用 `al_get_glyph_dimensions` 檢查，缺字 `fprintf(stderr, "缺字 U+%04X")`（第 1 輪 🟡-5） |
| `src/scenes/StoryActor.h/.cpp` | `StoryActor`（抽象）、`PlayerActor`、`KaoActor` | 舞台角色：固定站位、走進／走出／移動、姿勢、變暗、說話彈跳、驚訝跳、抖動、情緒符號、呼吸。基底處理共用動畫；子類別覆寫 `frameFor(pose)`（玩家用 `CharacterInfo` 的 `fight_*`／`walk_*`；KAO 只有 `walk_*`，多剪影模式）、`portrait()`（M1：玩家 `ui/portraits/<key>.png`、KAO 無；M2：新立繪 strip 的某格）、`blipSound()`、`textSpeed()`、`displayName()` |
| `src/scenes/StoryCamera.h/.cpp` | `StoryCamera` | 目前／目標的縮放與中心點，ease-out 過渡、橫移、震動；`apply()` 設 transform、`reset()` 還原；黑邊、白閃、CG 淡入淡出狀態 |
| `src/scenes/StoryScene.h/.cpp` | `StoryScene : Scene` | 依序執行一串場景的指令；`SAY`／`NARRATE`／`TITLE` 停下等按鍵，其餘立即執行，`WAIT` 等動畫；全部播完 → `StoryFlow::next(game)`。`applyDebugOption`（截圖模式在 `onEnter()` **之後**才套用 `--set`）：收到 `scene=`／`outcome1..3=` 後重建指令清單、重設播放位置並重播 BGM；`skipto=<n>` 快轉到第 n 句（截圖用） |
| `src/scenes/StoryFlow.h/.cpp`（修改） | `StoryFlow` | 劇情步驟改建立 `StoryScene`；依 §3.2 記錄勝負、挑場景；更新 `.h` 註解（劇情改由組員 A 實作） |
| `src/core/GameSession.h`（修改 ★） | `GameSession` | 新增 `Outcome storyOutcomes[3] = {Draw, Draw, Draw}`（只加不改） |
| `src/scenes/CharacterSelectScene.cpp/.h`（修改） | `CharacterSelectScene` | 故事模式：對方已確認的角色不能確認（播 `SFX_CLICK` 低音量當錯誤音、卡片顯示「已被選走」）；故事模式 `p2Cursor` 預設 1（第 1 輪 🟢-12）；自由模式不變 |
| `src/scenes/SceneFactory.cpp`、`src/core/DebugOptions.cpp`（修改） | — | `createByName("story")` 建立 `StoryScene`（預設 prologue）；`printUsage()` 補說明。`Game.cpp` 不改 |
| `src/core/AssetPaths.h`（修改 ★） | — | 新增劇本檔路徑（只加不改）。BGM／打字音／背景路徑寫在劇本與 `StoryActor` |

劇本格式（一行一個指令，`#` 註解，最後一欄之後整段是文字）：
```
SCENE after1
BG images/maps/fighting/lakeside_bg.png
BGM audio/bgm/story_rival.ogg
ENTER P1 left
ENTER P2 right
POSE W shell
POSE L lose
CAM close W
SAY W happy @s1_win
CAM close L
SHAKE L
SAY L upset @s1_lose
CUTIN L W
SAY L upset 我不服！敢不敢到宿舍頂樓，堂堂正正打一場？
...
TITLE 第二關：蝸牛殼保衛戰！
```
進場時 P1、P2 都在畫面上（`ENTER` 才走進來；未 `ENTER` 的角色不畫）。

**OOP 重點（Demo 可講）**：`StoryActor` 抽象基底＋`PlayerActor`／`KaoActor`（多型：同一個 `draw()`／`frameFor()`，玩家和校長取影格方式不同）；`StoryScene` 繼承 `Scene`；`StoryCamera`、`TypewriterText`、`DialogBox` 各自封裝；劇本放資料檔，C++ 只負責「播放」。

**依賴**：`StoryScene` 只用 `ResourceManager`、`AudioManager`（現有 `playBgm`／`playSfx`）、`InputManager`、`CharacterInfo`、`GameSession`；不呼叫任何小遊戲程式。

### 3.6 美術（M2，GPT 圖像模型，不用 Astra）
| 素材 | 規格 | 參考圖 |
|---|---|---|
| 立繪 ×5（Student、Roachy、Bob、Mystery、高維園） | 每人 1 張 strip，**9 格**（3×3）：列＝表情 normal／happy／upset，欄＝閉嘴／張嘴／閉眼（閉嘴＋閉眼）。一次生成在同一張圖裡，臉才一致。後處理裁成 `images/story/portrait_<key>.png`（9 格，每格 256×256） | 原作者 `walk_down_0`、`walk_right_0`、`ui/portraits/<key>.png` |
| 事件 CG ×2 | 1280×720：`cg_shadow.png`（月光下高維園黑色剪影、背後公告欄）、`cg_garden.png`（頂樓菜園裡高維園在泡麵床墊堆旁得意大笑） | 高維園 `dorm_supervisor/walk_down_0`；畫風基準 `rooftop_bg`、`ultimate_*.png` |
| 背景 ×4 | 1280×720：`bg_bulletin`、`bg_room_luxury`、`bg_room_shabby`、`bg_rooftop_garden`（`bg_room_normal` 由 luxury 後處理） | `maps/fighting/rooftop_bg.png`、`lakeside_bg.png` |

> **組員 A 美術回饋後的調整（2026-12-21，實作以此為準）**：① 背景與 CG 改成**白天為主**，時間線：序章白天 → 第 1 關後黃昏 → 第 2 關後夜晚 → 結局隔天早上 → 頂樓菜園當晚；序章公告欄不再是夜景，`cg_shadow` 改為北校門前**逆光**剪影（§3.3 的「夜景」「月光」以此為準）。② 全部**像素化**（背景 256 寬 32 色、CG 320 寬 48 色，最近鄰放大）。③ 校園以**清大實景地標**為參考（公告欄＋大草坪、成功湖涼亭、台積館、北校門；Wikimedia Commons 照片，作者登記於 CREDITS）。④ 背景增為 6 張：新增 `bg_lake_sunset`（after1）、`bg_tsmc_night`（after2），取代 §3.4 原本沿用的對打地圖；檔案缺少時程式自動退回對打地圖。⑤ 宿舍為雙人房，兩組「上面單人床、下面書桌＋衣櫃」。

- **prompt 寫法沿用 011**（`reference/011-art/*/prompt.txt`）：原作者圖是唯一權威、用 W（頭髮寬）與 P（原像素）鎖比例、列出必須一樣的特徵（Student 只穿左腳一隻鞋等）、#FF00FF 洋紅底、不准文字／邊框；第 1 格是校準用的 normal 閉嘴。
- Mystery 沒有嘴：「張嘴」格改成問號微微傾斜變亮、「閉眼」格改成問號變暗；高維園：normal＝笑咪咪、happy＝得意壞笑、upset＝慌張冒汗。
- **後處理**（Python，放 `reference/012-art/`）：切格 → 洋紅去背 → nearest 縮放 → 立繪鎖定該角色原圖色盤 → **9 格頭部位置對齊**（以 normal 閉嘴格為基準求位移）。
- **Claude 驗收清單**（不合格重生，同一張最多 3 次，仍不行就保留 M1 暫代並在回報中說明）：臉型／髮型／眼睛位置和原作者圖一致；頭身比不跑掉；像素顆粒一致、無模糊；張嘴／閉眼格與閉嘴格只差嘴或眼；背景與 CG 沒有亂碼文字、透視合理、色調和 `rooftop_bg` 同系列。驗收時做「原圖 vs 新圖」對照圖存 `docs/plans/images/012-*.png`。
- 生成圖登記 `assets/CREDITS.md`（標註 AI 生成、參考吳是悅原圖、原作者同意）。

### 3.7 第 2 輪審查後的補充規格（實作以此為準）
1. **只做到 M1a 時的退化**（🟡-1）：`EXIT` 等同 `HIDE`；`MOVE` 瞬移；`SILHOUETTE` 在 M1a 就實作；`CAM`／`CUTIN`／`CG`／`LETTERBOX`／`FLASH`／`QUAKE`／`SHAKE`／`EMOTE`／`WAIT` 略過。M1a 就把**所有**指令的分派寫好（M1b 的先呼叫 `StoryActor`／`StoryCamera` 的空方法），M1b 只填方法本體（🟡-8）。
2. **全畫面震動改名 `QUAKE`**；`SHAKE <誰>` 只抖角色（🟡-8）。
3. **`BG <路徑|black> [normal|dim|night|warm|cool]`**：一律等比例縮放「填滿」1280×720、置中裁切；`dim` 乘 0.55、`night` 乘 (0.45,0.5,0.75)、`warm`／`cool` 輕微色偏。**`BG_SPLIT <勝方圖> <敗方圖>`**：依 `W` 是 P1 還是 P2 決定左右半邊（只在 `ending_win` 用，平手走 `ending_draw` 不會遇到）（🟡-3）。
4. **分支邏輯是純函式** `StoryFlow::scenesForStep(int step, const Outcome outcomes[3])`，回傳場景 id 串列；`goToStep` 與截圖的 `applyDebugOption` 都用它。`outcomeN=` 寫進 `session().storyOutcomes`；`scene=` 接受步驟名（`prologue|after1|after2|ending`，走分支）或具體場景 id（直接播）。P1Win／P2Win 以外的結果（含第三關日後可能的 Coop*）一律當平手（🟡-4、🟢-14）。
5. **名稱覆寫**：`NAME <誰> <顯示名>`（例如序章 `NAME KAO ???`），剪影狀態下立繪也用黑色 tint 畫（🟡-5）。
6. **立繪後處理「底圖＋差異貼片」**：每個表情以「閉嘴睜眼」格為底圖，張嘴、閉眼只取嘴巴／眼睛矩形貼回底圖，保證 3 格只差嘴和眼。砍除中間層：3 表情做不出來 → 只做 normal 的 3 格（🟡-6）。
7. **AI 自驗方法**（🟡-7）：打字音用 Python 量 5 個 wav 的基頻；逐字與動畫用 `--shot-at` 連拍比較字數／立繪格；Restart 回歸用 `ResultScene::applyDebugOption` 新增 `storystep=`（`ResultScene` 屬組員 A），以 `--input` 觸發 Next Stage 後截下劇情畫面；選角限制用 `--screenshot charselect --mode story --input …`。
8. **時間盒與合併**（🟡-2）：同一個 PR `plan/012-story-mode`；M1a 完成並通過審查後 PR 即可 merge；M1b 12/22 中午前；M2 美術 12/22 17:00 凍結，未驗收素材保留 M1 暫代。
9. **README**（🟡-9）：M2 完成後更新 README 故事模式段落與截圖；README 的分工敘述是否調整列給組員 A 決定，計畫不自行改。
10. **繪圖順序**（🟢-10）：舞台層（套鏡頭，`al_copy_transform` 存舊的、`al_compose_transform` 疊上、結束換回舊的）→ CG／CUTIN（螢幕座標）→ 黑邊 → 對話框 → 白閃 → 右下提示；`draw()` 結束前一定還原 transform。`QUAKE` 時舞台多放大 1.02 倍避免露黑。
11. **舞台尺寸**（🟢-11）：角色以底部中心為錨點，腳底 y＝505，縮放以截圖決定（目標身高約 300 px），切姿勢不跳位（各影格以腳底中心對齊）。
12. **`CUTIN <強調側：P1|P2|W|L>`**：一律 P1 左、P2 右，強調側閃色（🟢-12）。
13. `skipto` 先存起來、第一次 `update()` 才套用；快轉時非阻塞動畫直接完成（🟢-13）。
14. 選角限制移到 M1a（🟢-15）；`checkGlyphs` 涵蓋名牌、標題卡、旁白，文字區預留一個全形字內距（🟢-16）；5 個打字音登記 CREDITS（🟢-17）；序章旁白改成只講劇中情境（🟢-18，已改）。

## 4. 實作步驟
每一段做完都要**能編譯、故事模式能從頭玩到尾**才 commit（直推 main；改動超過 300 行或改共用 `.h`，依 AGENTS.md 開分支 `plan/012-story-mode` 由組員 A 事後審 PR——本計畫走**分支＋PR**）。

**M1a：Demo 最低版本**（不能砍）
| # | 工作 | 誰做 |
|---|---|---|
| 1 | `TypewriterText`、`DialogBox`（`.h` 由 Claude 先寫好） | **Sonnet 子代理 A** |
| 2 | `StoryScript` 解析器（含缺台詞、缺字檢查；`.h` 由 Claude 先寫好） | **Sonnet 子代理 B**（與 A 平行） |
| 3 | 劇本 `scenes.txt`、`lines.txt` 全文；5 個打字音檔、CREDITS 登記 BGM | Claude |
| 4 | `StoryActor` 階層（固定站位、呼吸、說話者突出與彈跳、換表情彈一下）、`StoryScene`（`SAY`／`NARRATE`／`TITLE`／`BG`／`BGM`／`ENTER`／`POSE`／`HIDE`，其他指令先略過不當機）、`StoryFlow` 改寫、`storyOutcomes`、截圖目標 `story` | Claude |
| 5 | 截圖自測（§5），獨立子代理程式審查 → commit | Claude ＋ 審查子代理 |

**M1b：分鏡與動作**
| # | 工作 | 誰做 |
|---|---|---|
| 1 | `StoryCamera`（`CAM`、`LETTERBOX`、`FLASH`、`SHAKE`、`CG`）、`CUTIN` | Claude |
| 2 | `EXIT`／`MOVE`／`SILHOUETTE`／`WAIT`／`SHAKE <誰>`／`EMOTE`／驚訝跳 | Sonnet 子代理（在 Claude 寫好的 `StoryActor` 上加） |
| 3 | 選角不能選同一角色 | Sonnet 子代理 |
| 4 | 截圖自測、獨立程式審查 → commit | Claude ＋ 審查子代理 |

**M2：GPT 美術**
1. Claude 寫 prompt（`reference/012-art/<名稱>/prompt.txt`）→ GPT 生成（`codex.exe exec`，見記憶 gpt-image-via-codex）→ 後處理 → Claude 驗收、對照圖。
2. 換上新立繪（對嘴、眨眼）、CG、背景；截圖自測、獨立程式審查 → 開 PR。

**時間不夠時的砍除順序**（第 1 輪 🔴-2）：M2 背景 → M2 CG（`CG` 指令改成跳過）→ M2 立繪（保留 M1 舊頭像，無對嘴眨眼）→ M1b 的 `FLASH`／`EMOTE` → 截圖目標以外的 M1b 細節。**M1a 不能砍。**

## 5. 驗收方式
截圖指令範例：`./build/game.exe --screenshot story 300 out.png --p1 bob --p2 roachy --set scene=after1 --set outcome1=p2win --set skipto=3`。
- [ ] `mingw32-make` 編譯 0 warning；啟動時 stderr 沒有「缺字」訊息。
- [ ] （M1b）故事模式選角：P1 確認 Bob 後，P2 移到 Bob 按確認 → 不能確認、卡片顯示「已被選走」；自由模式兩人仍可選同一角色；故事模式 P2 游標一開始在 Roachy。
- [ ] 序章：旁白 → P1、P2 走進場；字一個字一個字出現、有打字音且 Bob 比 Roachy 低沉；按 F 字沒打完 → 整句出現；再按 → 下一句。
- [ ] （M1b）序章高維園黑色剪影、黑邊滑入、BGM 換反派；`CAM close` 推近說話者、`CAM pan` 慢慢橫移；對話框不跟著縮放。
- [ ] after1：`--set outcome1=p1win` 與 `p2win` 兩張截圖，說話的人與台詞對調（勝方說自己角色的 `s1_win`、舉著蝸牛殼），但 P1 仍在左、P2 仍在右；`outcome1=draw` 播 `after1_draw`。
- [ ] after2：`outcome1=p1win, outcome2=p1win` → defend；`outcome1=p1win, outcome2=p2win` → steal；`outcome2=draw` → `after2_draw`；`outcome1=draw, outcome2=p2win` → steal；之後高維園走進場（不是剪影）。
- [ ] 結局：`outcome3=p2win` → 左邊（P1）破舊、右邊（P2）豪華；`draw` → 普通宿舍；揭穿 → 震動 → THE END → 回主選單播主選單 BGM。
- [ ] 最長台詞（含平手旁白）截圖：字幕不超出對話框，標點不在行首。
- [ ] 說話者全彩且有動畫、其他人變暗；名牌顯示角色名；旁白沒有名牌。
- [ ] ESC 在任何劇情 → 直接進下一關（或回主選單），不卡住。
- [ ] **回歸**：故事模式第 2 關打完按 Restart、結果和第一次不同 → 進劇情時依最後一次結果選場景。
- [ ] **回歸**：after1 播完進對打 → 守護者仍是第 1 關勝方（`StoryScene` 不動 `lastResult`）。
- [ ] **容錯**：暫時把 `lines.txt` 某個鍵改名 → 畫面顯示 `[缺台詞:…]`，不當機（測完改回）。
- [ ] 第 3 關進場 BGM 換回第三關自己的 BGM；劇情結束進小遊戲時換回小遊戲 BGM。
- [ ] `git diff --stat <開工前 commit> -- src/games/dandori` 為空。
- [ ] （M2）5 張立繪 3 表情、打字時對嘴、會眨眼；2 張 CG、4 張背景；`assets/CREDITS.md` 已登記；對照圖已存。

## 6. 風險與待決問題
1. **第三關隊長是圓圈（請隊友配合）**：本計畫不改第三關。請組員 A 轉告隊友：`DandoriCaptain::draw()` 改畫 `game.session().p1Char／p2Char` 的 `walk_*` 影格（可參考 `CharacterInfo::framePath`）。不做的話劇情仍連貫，只是第三關看不出角色。
2. **時間**：今天 12/21，Demo 可能是明天。依 §4 砍除順序保底。
3. **BGM 曲風未試聽**：對應表依曲名暫定，組員 A 之後可直接改 `scenes.txt` 的 `BGM` 路徑。HoliznaCC0 在 Free Music Archive 的作品標示 CC0；Spring At Last 已在其頁面確認，其餘三首登記 CREDITS 時註明「依作者 HoliznaCC0 全作品 CC0」。
4. **高維園的名字與定位**：程式與 proposal 寫「高維園」（組員 A 這次寫的是「高維源」），本計畫沿用「高維園」；**組員 A 決定身份是校長**。名字諧音真實人物，所以台詞只寫搞笑動機、不碰真實政策（§3.1）。
5. **共用介面（★）**：`GameSession.h`、`AssetPaths.h` 只新增欄位；新增 `src/ui/TypewriterText`、`DialogBox` 兩個共用元件；**不改 `AudioManager`**。需告知組員 B：`GameSession` 新欄位、`StoryFlow` 改由組員 A 實作劇情。
6. 中文字型缺字：`StoryScript::checkGlyphs` 啟動時列出；已用 fontTools 預先確認「——…「」！？～」都有。

---

## 審查紀錄

### 第 1 輪審查

| 欄位 | 內容 |
|---|---|
| 審查者 | Claude 獨立子代理 |
| 日期 | 2026-12-21 |
| 判定 | 需修改 |

#### 檢查清單
- [x] 規則：只用 Allegro + C++、有 OOP、無抄襲／模板相似風險
- [x] 與 proposal 一致（高維園稱謂有出入，見意見 6）
- [ ] 時程可行、沒有過度設計（M1 太大，見意見 2）
- [x] 檔案放在正確資料夾、命名符合 `AGENTS.md`
- [ ] 不會破壞對方負責的模組；共用介面變更已說明（打字音高要改 `AudioManager`，見意見 1）
- [x] 組員能在 Demo 時解釋
- [ ] 驗收方式具體可檢查（見意見 3、7）

#### 意見
1. 🔴 打字音高需要改 `AudioManager`（共用介面），計畫沒有標註。建議改用 5 個預先做好的不同音高音檔，`blipPitch()` 改 `blipSound()`。
   - **回覆**：已修改。改成 5 個音檔、`blipSound()`，§2 明訂不改 `AudioManager`。
2. 🔴 M1 範圍太大、沒有可先合併的中間成果與砍除順序；§4「停下給組員 A」與 Plan.md 的授權不一致。建議拆 M1a／M1b、加砍除順序、依授權改成回報不等待。
   - **回覆**：已修改。§4 拆成 M1a（不能砍）／M1b／M2，加砍除順序；文首加流程授權說明。
3. 🟡 搶蝸牛殼不會平手，`after1_draw` 走不到；「第 1 或第 2 關平手 → after2_draw」邏輯有錯。建議第 2 關後只看第 2 關結果，第 1 關平手當 steal。
   - **回覆**：已修改（§3.2 分支表；`after1_draw` 標為保險用，以截圖目標驗收）。
4. 🟡 劇本畫面指示（往中間走、背對澆菜、角色震動、探頭、滴水）對不到指令表。
   - **回覆**：已修改。新增 `MOVE`、`POSE back/front`、`SHAKE <誰>`、`ENTER edge`；滴水刪除，改 `FLASH`＋抖動。
5. 🟡 字型缺字要提前檢查；▼ 不要靠字型。
   - **回覆**：已修改。`StoryScript::checkGlyphs`；▼ 用三角形畫；fontTools 已預查。
6. 🟡 高維園身份（校長／舍監）不一致與敏感題材。
   - **回覆**：已修改。組員 A 決定高維園身份為**校長**（與 proposal 一致，解決不一致問題）；§3.1 加敏感題材處理：只寫搞笑動機、不提真實政策。
7. 🟡 驗收缺回歸與容錯測試；dandori 的 diff 檢查方式無效。
   - **回覆**：已修改。§5 補 Restart、守護者、缺台詞、BGM、`<開工前 commit>` 的 diff。
8. 🟢 記錄勝負的時機寫精確。
   - **回覆**：已修改（§3.2 最後一點）。
9. 🟢 截圖目標改 `SceneFactory::createByName`；`--set` 在 `onEnter()` 之後套用，要重建。
   - **回覆**：已修改（§3.5 `StoryScene`、`SceneFactory` 列）。
10. 🟢 `TypewriterText` 實作細節（累積寬度、`\n`、`al_ustr_next`、記憶體、標點不在行首）。
    - **回覆**：已修改（§3.5）。
11. 🟢 站位：P1 永遠左、P2 永遠右；側身圖翻轉；`fight_ult_2` 當勝利姿勢要確認。
    - **回覆**：已修改（§3.2、§3.4 `POSE` 列）。
12. 🟢 故事模式 `p2Cursor` 預設 1。
    - **回覆**：已修改。
13. 🟢 `BGM` 指令也寫路徑。
    - **回覆**：已修改。

**v2 另外新增（組員 A 2026-12-21 新要求）**：分鏡（`StoryCamera`：全景／推近／雙人／橫移／黑邊／對峙切入／事件 CG，§3.3 每段附鏡位表）與 2D 劇情遊戲常見講話動畫（對嘴、眨眼、呼吸、換表情彈一下、說話者突出、驚訝跳、抖動、情緒符號，§3.4）；立繪改 9 格；新增 2 張事件 CG。

### 第 2 輪審查

| 欄位 | 內容 |
|---|---|
| 審查者 | Claude 獨立子代理 |
| 日期 | 2026-12-21 |
| 判定 | **通過** |

#### 檢查清單
- [x] 規則：只用 Allegro + C++、有 OOP、無抄襲／模板相似風險
- [x] 與 proposal 一致
- [x] 時程可行、沒有過度設計（缺時間盒與合併點，見意見 2；M2 立繪做法風險，見意見 6）
- [x] 檔案放在正確資料夾、命名符合 `AGENTS.md`
- [x] 不會破壞對方負責的模組；共用介面變更已說明
- [x] 組員能在 Demo 時解釋
- [x] 驗收方式具體可檢查（少數項目 AI 自己驗不了，見意見 7）

第 1 輪兩條 🔴 都已妥善處理；審查者對照程式碼確認：勝負記錄時機、守護者判斷相容、`--set` 在 `onEnter` 之後、淡出期間不重複 `next()`、最近鄰取樣、`sceneCanvas` 與 transform 相容、所用 Allegro API 在 5.2.11 可用。

#### 意見（摘要）與回覆
1. 🟡 M1a 遇到 M1b 指令的退化行為未定義（剪影、離場會出錯）。— **回覆**：已補 §3.7-1。
2. 🟡 缺時間盒與合併點。— **回覆**：已補 §3.7-8。
3. 🟡 `BG` 規格不足（左右對切、濾鏡、黑畫面、非 16:9 圖）。— **回覆**：已補 §3.7-3。
4. 🟡 截圖 `scene=` 語意不明，分支邏輯應為共用純函式。— **回覆**：已補 §3.7-4。
5. 🟡 序章 KAO 名牌暴雷。— **回覆**：已補 §3.7-5（`NAME` 指令）。
6. 🟡 9 格立繪難以只差嘴眼。— **回覆**：已補 §3.7-6（底圖＋差異貼片）。
7. 🟡 部分驗收 AI 驗不了。— **回覆**：已補 §3.7-7。
8. 🟡 M1b 平行改指令分派會衝突；兩個 `SHAKE`。— **回覆**：已補 §3.7-1、2。
9. 🟡 README 與分工敘述不符。— **回覆**：已補 §3.7-9；分工敘述列給組員 A 決定。
10.–18. 🟢 繪圖順序／舞台尺寸／CUTIN 左右／skipto／第三關其他結果／選角提早／字型內距／CREDITS／序章旁白。— **回覆**：已補 §3.7-10～14。

### 程式審查 第 1 輪（M1，commit `c14f9da`）

| 欄位 | 內容 |
|---|---|
| 審查者 | Claude 獨立子代理（程式審查） |
| 日期 | 2026-12-21 |
| 判定 | 需修改（2 條 🔴） |

審查者驗證：重新編譯 0 warning；各場景 × 勝負組合截圖、`skipto=99` 播到底無錯誤訊息；ESC、選角限制、打字機、dandori 未改動均確認。`finish()` 只呼叫一次、`storyOutcomes` 記錄時機、分支表、`ALLEGRO_USTR` 釋放、transform 還原、劇本指令全部有處理、36 句台詞齊全。

1. 🔴 切到 `BG black` 時上一張背景不會消失（結局「那天晚上」旁白不是黑畫面）。— **回覆**：已修改，舊背景只在淡入期間畫，新背景是黑畫面時舊背景淡出；截圖確認全黑。
2. 🔴 CUTIN 的藍／紅斜切底色沒畫出來（`al_draw_filled_polygon` 頂點順序）。— **回覆**：已修改並加註解；截圖確認左藍右紅。
3. 🟡 立繪只有一列時 happy／upset 取到圖外。— **回覆**：已修改（列數檢查）。
4. 🟡 每幀 `al_filename_exists` 查立繪。— **回覆**：已修改（建構時查一次）。
5. 🟡 after1 探頭名牌 ??? 但立繪露臉。— **回覆**：已修改劇本：探頭時 `SILHOUETTE KAO on`，after2_common／ending_common 現身時 off。
6. 🟢 `snap()` 順便設黑邊。— **回覆**：已修改（拆出 `snapEffects()`，只在快轉用）。
7. 🟢 快轉經過 TITLE 未清除。— **回覆**：已修改。
8. 🟢 沒用到的程式。— **回覆**：已刪 `fastForwarding`、`headY()`、`isSilhouette()`；`StoryScript::hasScene`、`TypewriterText::totalCount` 為公開小工具，保留。
9. 🟢 `\n` 註解。— **回覆**：已改註解。
10. 🟢 `execute()` 加分組註解。— **回覆**：已加。

### 程式審查 第 2 輪（第 1 輪修正 `2f23a54`＋M2 美術整合，`c14f9da..6d25259`）

| 欄位 | 內容 |
|---|---|
| 審查者 | Claude 獨立子代理（程式審查，新開） |
| 日期 | 2026-12-21 |
| 判定 | **通過**（0 條 🔴） |

審查者驗證：整個重新編譯 0 warning；截圖確認第 1 輪 🔴-1（黑畫面無殘留，快轉與一般淡出兩條路都對）、🔴-2（對峙切入左藍右紅）、🟡-5（探頭剪影＋???）已修好；立繪表情列正確（768×768、3×3）；缺 `bg_lake_sunset`／`bg_tsmc_night` 時退回對打地圖且無錯誤訊息；四段 `skipto=99` 都能播到底；`src/games/dandori/` 無改動。

1. 🟡 5 張立繪 `portrait_*.png` 未登記 CREDITS。— **回覆**：已修改（`assets/CREDITS.md` 新增一列）。
2. 🟢 `StoryScene.cpp` 多邊形註解應說「逆時針繞行」而非「從左下開始」。— **回覆**：已修改註解。
3. 🟢 計畫 §3.3／§3.4／§3.6 與白天、清大實景、新背景不同步。— **回覆**：已在 §3.6 背景表後補「組員 A 美術回饋後的調整」。
4. 🟢 淡入未完成時又換背景會跳一下。— **回覆**：不改；劇本每次換背景之間都有台詞要按鍵，正常遊玩遇不到。
5. 🟢 Mystery 立繪張嘴格和閉嘴格幾乎一樣。— **回覆**：刻意的：Mystery 沒有嘴，「說話」用問號區塊微調表現（`proc_portraits.py` 對 Mystery 的嘴／眼都只取問號區），不影響功能。
