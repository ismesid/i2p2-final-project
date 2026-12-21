# 清大宿舍抽籤季（King of the House）

![封面](docs/images/readme/title.jpg)

> 清大 I2P2（HT Chen 班）2026 期末專題｜**C++17 + Allegro 5**｜雙人同機（共用一個鍵盤）小遊戲合集
> 組員：林芷瀅（組員 A）、黃昱僖（組員 B）

---

## 1. 簡介

《清大宿舍抽籤季》是兩位玩家共用一個鍵盤、輪流爭奪宿舍資格的**小遊戲合集**。三款小遊戲各自有不同的視角和玩法，但都用同一組角色：

| 關卡 | 小遊戲 | 視角 | 一句話玩法 |
|---|---|---|---|
| 1 | **搶蝸牛殼** Snail Scramble | 俯視角、左右分割畫面 | 在校園裡搶一顆蝸牛殼，先累積持有 30 秒獲勝 |
| 2 | **蝸牛殼保衛戰** Shell Showdown | 橫向平台對打 | 輕／重攻擊、技能、格擋，三戰兩勝 |
| 3 | **宿舍物資爭奪戰** Dorm Supply Showdown | 俯視角、左右分割畫面 | 指揮精靈把物資搬回自己的基地，180 秒比分數 |

四位可選角色在三款遊戲中通用，每位在不同遊戲有各自的技能：

<img src="docs/images/readme/characters.png" width="80%">

## 2. 背景故事

清大的宿舍永遠不夠住。每到抽籤季，校園裡就流傳著一個傳說：

> **擁有「魔幻蝸牛殼」的人，保證抽中宿舍。**

兩名還沒有床位的學生同時聽到了這個傳說：

1. **第一關：搶蝸牛殼**：蝸牛殼出現在校園中央，兩人在湖畔、禮堂、農地之間追逐搶奪，還要躲開到處巡邏的校長「高維園」。
2. **第二關：蝸牛殼保衛戰**：沒搶到的人不甘心，在宿舍頂樓發起決鬥；搶到殼的人成為「守護者」，必須捍衛它。
3. **第三關：宿舍物資爭奪戰**：最後兩人都拿到了宿舍資格，但宿舍資源不足。兩人各自率領一群精靈搬運物資，搬得多的人入住設備完善的宿舍。
4. **結局**：兩人在宿舍頂樓發現校長的私人菜園和被藏起來的物資——原來散播蝸牛殼傳說、說物資不足的，都是想把頂樓改成菜園的高維園。兩人聯手揭穿他。

（劇情是虛構的搞笑故事，不涉及真實的學校政策。）

---

## 3. 如何啟動（Windows）

### 3.1 安裝環境（已裝過 MSYS2 + Allegro 可跳過）
1. 安裝 MSYS2：`winget install --id MSYS2.MSYS2 -e`（或到 https://www.msys2.org 下載，裝在預設的 `C:\msys64`）
2. 開啟「MSYS2 UCRT64」終端機，執行 `pacman -Syu`（中途視窗若自動關閉，重開再執行一次）
3. 安裝編譯器與 Allegro 5：
   ```bash
   pacman -S --needed mingw-w64-ucrt-x86_64-toolchain mingw-w64-ucrt-x86_64-allegro mingw-w64-ucrt-x86_64-pkgconf mingw-w64-ucrt-x86_64-make
   ```
4. 把 `C:\msys64\ucrt64\bin` 加到 Windows 使用者環境變數 `PATH`，然後**重開**終端機。確認 `g++ --version`、`mingw32-make --version` 都能執行。

### 3.2 下載、編譯、執行
```bash
git clone https://github.com/ismesid/i2p2-final-project.git
cd i2p2-final-project
mingw32-make run
```
- `mingw32-make run`：編譯後直接開啟遊戲（第一次編譯約 1 分鐘）。
- 之後可以直接雙擊 `build\game.exe`，程式會自己找到 `assets/` 資料夾。
- 全部重新編譯：`mingw32-make clean` 再 `mingw32-make`。

| 常見問題 | 解法 |
|---|---|
| `mingw32-make`／`g++` 找不到 | `C:\msys64\ucrt64\bin` 沒加進 PATH，或加了之後沒有重開終端機 |
| 雙擊 `game.exe` 說缺少 `allegro-5.2.dll` | 同上；或改用終端機執行 `mingw32-make run` |
| `pkg-config` 錯誤、找不到 `allegro.h` | 3.1 第 3 步沒裝完整，重新執行該行 |

### 3.3 操作
| 動作 | P1 | P2 |
|---|---|---|
| 移動（對打：A/D 移動、W 跳、S 下穿） | `W` `A` `S` `D` | 方向鍵 |
| 動作 1：加速／輕攻擊／派遣 | `F` | `,` |
| 動作 2：大招／重攻擊／召回 | `G` | `.` |
| 動作 3：嘲諷／技能 | `H` | `/` |
| 格擋（對打） | 按住 `S` | 按住 `↓` |
| 暫停 | `Esc` | `Esc` |

選單可以用方向鍵、`Enter`、空白鍵操作，也可以用滑鼠點。搶蝸牛殼和對打開場前會跳出「按鍵說明」，兩人都按下準備鍵才開始。

## 4. 遊玩順序

```
開始畫面 → 主選單 ─ Start ─→ 模式選擇
                │                ├─ Story Mode：選角色 → 序章 → 搶蝸牛殼 → 劇情 → 蝸牛殼保衛戰 → 劇情 → 宿舍物資爭奪戰 → 結局 → 主選單
                │                └─ Free Play ：大廳 → 選小遊戲 → 選角色 → 小遊戲 → 結算（Restart／回大廳／主選單）
                ├─ About
                └─ Exit
```

- **故事模式**：兩位玩家各選一個角色（不能選同一個）玩完三關，關卡之間穿插劇情，每關結算畫面按 `Next Stage` 進下一關。
- **自由模式**：一開始就可以在大廳挑任何一款小遊戲，不需要解鎖。
- 任何小遊戲中按 `Esc` 暫停，可以繼續、重新開始、看按鍵說明、調整音樂／音效音量、回大廳。

---

## 5. 各場景介紹

### 5.1 開始畫面 Title
封面插畫（夕陽下的蝸牛殼屋）加上 `Press any key`，按任意鍵進主選單。背景音樂從這裡開始播放。

### 5.2 主選單 Main Menu
<img src="docs/images/readme/menu.jpg" width="70%">

`Start`／`About`／`Settings`／`Leaderboard`／`Exit`。鍵盤和滑鼠都能操作，按鈕有 hover／按下三種狀態和點擊音效。

### 5.3 模式選擇 Select Mode
<img src="docs/images/readme/mode.jpg" width="70%">

選故事模式或自由模式，下方說明框會跟著游標換成對應的說明。

### 5.4 大廳 Free Play Lobby
<img src="docs/images/readme/lobby.jpg" width="70%">

自由模式的入口，可以直接選三款小遊戲中的任一款。

### 5.5 角色選擇 Character Select
<img src="docs/images/readme/charselect.jpg" width="70%">

兩位玩家**同時**選角：P1 用 `A`／`D`、P2 用 `←`／`→`，各自的游標用藍框和紅框區分。下方面板顯示角色定位和這一關的大招說明，雙方都確認後才進遊戲。

### 5.6 按鍵說明 Controls Guide
<img src="docs/images/readme/crown_guide.jpg" width="70%">

進搶蝸牛殼或對打之前，只顯示**兩人選到的角色**的按鍵和效果，新手不用問就能上手。雙方按準備鍵才開始；重新開始時不再顯示，暫停選單裡可以再打開。

### 5.7 第一關：搶蝸牛殼 Snail Scramble
<img src="docs/images/readme/crown.jpg" width="80%">

*左右分割畫面，鏡頭各自跟著 P1、P2。上方是持有秒數、倒數計時，角落是技能冷卻圖示。*

<img src="docs/images/readme/crown_map.jpg" width="80%">

*整張校園地圖（4096×2297）：農地、成功湖與橋、禮堂、宿舍屋頂。*

- **目標**：撿起蝸牛殼戴在頭上，**先累積持有 30 秒**的人獲勝。碰到持殼者就能把殼搶走，被搶的人暈眩 3 秒；持殼時移動速度變慢。
- **共通技能**：`F` 短時間加速（冷卻 6 秒）。
- **角色大招**（`G`，冷卻 10 秒）：

  | 角色 | 大招 |
  |---|---|
  | Student | 在前方放一道木牆，對手撞到會暈眩 |
  | Roachy | 蓄力後把範圍內的對手吸過來：對手有殼就直接搶走，沒殼就暈眩 |
  | Bob | 隱形一段時間，期間可以短距離瞬移兩次（對手看不到瞬移光效和水花） |
  | Mystery | 向前衝刺並標記原點，5 秒內再按一次就高速衝回原點 |

- **流浪狗與道具箱**：狗會在地圖上亂跑，碰到牠會掉出道具箱，有 6 種隨機效果：加速、減速、暈眩、對手視野縮小、持有秒數 +5、瞬移到對手身邊。
- **NPC 高維園（舍監）**：在左上農地巡邏，玩家進入農地就會被追，碰到會暈眩。
- **地形**：湖、建築、圍欄有碰撞，角色能貼著牆滑動；踩進水坑時，沒持殼的人速度減半，還會濺出水花。
- **演出**：開場「3、2、1」倒數、加速殘影、暈眩星星、浮動文字、`H` 嘲諷表情；結算時獲勝者戴著殼從畫面中央走出去。

### 5.8 第二關：蝸牛殼保衛戰 Shell Showdown
<img src="docs/images/readme/fight_mapsel.jpg" width="60%">

*自由模式可以選地圖：成功湖畔、宿舍頂樓。*

<img src="docs/images/readme/fight_lakeside.jpg" width="80%">

*成功湖畔：地面兩側是湖，上方三個可以下穿的浮空平台。*

<img src="docs/images/readme/fight_rooftop.jpg" width="80%">

*宿舍頂樓：左低右高兩棟屋頂，中間是來回移動的清潔吊籃，跳不過缺口就會掉下去。*

- **勝負**：三戰兩勝。每回合 HP 100、時限 99 秒；**HP 歸零（KO）**、**被打出場外**、或時間到時 HP 較少的人輸掉該回合。HP 越低，被打得越遠。
- **共通招式**：

  | 按鍵 | 招式 | 說明 |
  |---|---|---|
  | `F` | 輕攻擊 | 命中 +20 能量，可以邊走邊打 |
  | `G` | 重攻擊（大招） | 能量集滿 100 才能用，觸發全場凍結 + 滿版演出 |
  | `H` | 角色技能 | 各角色不同，各有冷卻 |
  | 按住 `S` | 格擋 | 擋下正面攻擊，只受 20% 傷害、不被擊退 |

  被打中也會累積能量（+10），讓落後的一方有機會逆轉。
- **角色招式**：

  | 角色 | 輕攻擊 `F` | 重攻擊 `G` | 技能 `H` |
  |---|---|---|---|
  | Student | 用書角往前短打 | 橫揮原文書把對手打飛 | 丟出原文書（飛行道具） |
  | Roachy | 前腳快速連拍 | 把對手拉近再甩出去 | 拍翅起飛，可以在空中飛回平台 |
  | Bob | 用弓射出筆 | 拉弓射出重筆箭，擊退很強 | 往後閃步拉開距離 |
  | Mystery | 快速出拳 | 蓄力重拳把對手打飛 | 高速衝刺攻擊 |

- **大招演出**：發動重攻擊時全場凍結，分兩段演出，演完後招式才真正打出去。

  **① 戰場內起手動畫**：其他東西全部變暗靜止，鏡頭拉近，只有發動者亮著演出一小段劇情。

  **Student**：攤開原文書認真讀 →「???」看不懂 → 猛然闔書、死魚眼

  <img src="docs/images/readme/windup_student.jpg" width="90%">

  **Roachy**：偷偷摸摸蹲低 → 燈「嗒！」一聲亮起，嚇到舉手 → 燈滅，只剩發亮的橘色眼睛

  <img src="docs/images/readme/windup_roachy.jpg" width="90%">

  **Bob**：檢查短鉛筆「HB ✗」→ 嫌棄地往後丟 → 莊嚴捧出超長藍鉛筆「2B ✓」

  <img src="docs/images/readme/windup_bob.jpg" width="90%">

  **Mystery**：低頭捏住領帶 → 猛然拉正（白光一閃）→ 歪頭安靜看著對手，頭上冒出「？」

  <img src="docs/images/readme/windup_mystery.jpg" width="90%">

  **② 滿版插畫**：接著播放角色專屬的大招插畫和招式名稱。

  | Student「證明從略」 | Roachy「誰開燈的！」 |
  |---|---|
  | <img src="docs/images/readme/ult_student.jpg" width="100%"> | <img src="docs/images/readme/ult_roachy.jpg" width="100%"> |
  | 橫揮原文書把對手打飛 | 把對手拉近再甩出去 |
  | **Bob「限用 2B」** | **Mystery「這題會考嗎？」** |
  | <img src="docs/images/readme/ult_bob.jpg" width="100%"> | <img src="docs/images/readme/ult_mystery.jpg" width="100%"> |
  | 拉弓射出重筆箭 | 蓄力重拳把對手打飛 |
- **打擊感**：命中停頓、火花、角色專屬刀光、重擊畫面震動、KO 慢動作、起跳落地灰塵、場外警示；跳躍有緩衝和土狼時間，按鍵有輸入緩衝。
- **故事模式**：固定在宿舍頂樓開打；第一關搶到殼的人是「守護者」（劇情台詞會不同），站位一樣是 P1 左、P2 右。

### 5.9 第三關：宿舍物資爭奪戰 Dorm Supply Showdown
<img src="docs/images/readme/dandori.jpg" width="80%">

- **玩法**：兩位玩家各控制一名隊長，在 2880×2160 的宿舍空間中移動。靠近物品後按 `F` 派一隻精靈去搬、按 `G` 召回。人數比對手多的一方，物品就往自己的基地移動。
- **物品**：橡皮擦、鑰匙、衣架、泡麵、馬克杯、吹風機、原文書、背包、床墊／行李箱等，各有不同的最低搬運人數和分數。**種子**不計分，搬回基地會增加精靈數量。
- **時間**：每場 180 秒；第 60、120 秒補充物資，並切換「特選物品」（頭上有金色王冠，搬回基地時分數加倍）。
- **畫面**：左右分割視角，上方是分數、可用精靈數、倒數與下一次刷新時間，角落有小地圖。
- **設計重點**：精靈不建立個別物件，只用「可用／搬運中／基地內」三種**數量**管理，並維持總數守恆，避免大量物件跟隨造成卡頓。

### 5.10 暫停選單 Pause
<img src="docs/images/readme/pause.jpg" width="60%">

任何小遊戲按 `Esc`：`Resume`、`Restart`、`Controls`（再看一次按鍵說明）、音樂音量、音效音量、`Back to Lobby`。

### 5.11 結算畫面 Result
<img src="docs/images/readme/result.jpg" width="70%">

顯示勝者和這一場的數據（例如持有秒數、用時），有專屬的結算音樂。按鈕：`Restart`、`Back to Lobby`（故事模式為 `Next Stage`）、`Main Menu`。

### 5.12 About／劇情畫面
<img src="docs/images/readme/about.jpg" width="60%">

- **About**：美術、字型、音樂來源（讀取 `assets/data/about.txt`）。
- **Settings、Leaderboard**：目前為佔位畫面；音量可以在遊戲中的暫停選單調整。

### 5.13 故事模式劇情 Story
<img src="docs/images/readme/story.jpg" width="80%">

序章、第 1→2 關之間、第 2→3 關之間、結局共 4 段劇情，像動畫一樣演出：
- **依角色與勝負變化**：由兩位玩家選的角色說話，每個角色有自己的語氣（Student 愛吐槽、Roachy 怕光、Bob 話很短滿口 2B 梗、Mystery 只講問句）；台詞依上一關誰贏、誰輸或平手而不同。
- **分鏡**：全景、推近說話者、雙人鏡頭、橫移、電影黑邊、對峙切入（左藍右紅斜切）、滿版事件插畫。
- **講話動畫**：立繪對嘴、眨眼、呼吸、換表情彈一下、說話者往前、驚訝跳起、生氣抖動、頭上情緒符號。
- **打字機字幕**：一個字一個字出現，每個角色的打字音高不同。
- **場景與音樂**：以清大實景地標（公告欄與大草坪、成功湖、台積館、北校門、宿舍）為參考的像素風背景，時間從白天、黃昏、夜晚到隔天早上；4 首劇情 BGM 依氣氛切換。
- 劇本放在 `assets/data/story/scenes.txt`（場景與分鏡指令）和 `lines.txt`（每個角色的專屬台詞），改劇情不用改程式。

---

## 6. 評分項目對照

依 [課程規則](docs/rules/project_rule.md)（占學期成績 25% + 5% bonus）。A＝林芷瀅、B＝黃昱僖。

### 遊戲性（15%）

| 規則要求 | 我們完成的內容 | 負責 |
|---|---|---|
| 主選單：Start／About／Exit | 主選單 Start、About、Exit（另有 Settings、Leaderboard 按鈕，目前為佔位畫面；音量在暫停選單調整）；鍵盤＋滑鼠操作 | A |
| 開始／結束畫面、Restart | 封面 Title、模式選擇、結算畫面（Restart／回大廳／主選單）、暫停選單 Restart、故事模式序章與結局畫面 | A |
| 角色（至少一個可操控主角） | 4 位可選角色 × 3 款遊戲，雙人同時操控；俯視移動（`TopDownCharacter`）、平台跳躍（`PlatformCharacter`）兩種移動方式 | A |
| 道具（item、技能、屬性） | 搶蝸牛殼：6 種道具效果、加速＋4 種大招；對打：每角色 3 招＋格擋、飛行道具（書、筆、重筆箭）；物資爭奪：多種不同分數的物資、種子、特選物品 | A（物資 B） |
| 計量（血量、能量、時間…） | 持有秒數、HP、能量條、技能冷卻、回合時間、勝場數、分數、精靈數 | A（物資 B） |
| 互動 | 搶殼／搶奪、攻擊／格擋／擊退、暈眩、隱形、拉人、NPC 追人、狗掉道具、派遣／召回精靈、爭奪同一物品 | A（物資 B） |
| 移動 | 八方向自由移動＋碰撞貼牆、重力跳躍＋二段跳＋下穿平台、移動平台（吊籃）、NPC 巡邏與追人、狗遊走、物品往基地移動 | A（物資 B） |
| 場景移動 | 開始畫面 → 主選單 → 模式 → 大廳／選角 → 三款小遊戲 → 結算，SceneManager 淡入淡出切換；大地圖鏡頭跟隨、雙視角 | A |

### 音樂美術（7%）

| 規則要求 | 我們完成的內容 | 負責 |
|---|---|---|
| 主角技能、動畫、場景特效 | 四角色走路動畫；對打每角色 15+ 張動作影格（待機、跳、受擊、攻擊、格擋、技能、KO）；四種大招滿版插畫演出；刀光、火花、灰塵、水花、殘影、暈眩星星 | A |
| 道具 UI、特殊動畫 | 技能冷卻圖示、狀態效果圖示、道具箱、浮動文字、HP 白色殘影、能量集滿閃爍 | A |
| 互動趣味性（NPC、立繪） | 角色選擇頭像與立繪、嘲諷表情、高維園 NPC、流浪狗、開場按鍵說明；故事模式五位角色 9 種表情立繪（對嘴、眨眼）、事件插畫 | A |
| 音樂（場景轉換、暫停、音量） | 主選單／大廳／搶殼／對打／結算各有 BGM，劇情 4 首 BGM 依氣氛切換、角色打字音；攻擊、命中、格擋、KO、跳躍、大招等音效；暫停選單可調音樂與音效音量 | A |
| 移動特殊性 | 俯視角左右分割雙鏡頭、橫向平台、場外擊落 | A（物資雙視角 B） |
| 地圖 | 連續校園大地圖、成功湖畔、宿舍頂樓（兩張對打背景＋自製圖塊） | A |

### Creativity（3% bonus）
- **三種玩法合一**：俯視搶奪、橫向格鬥、指揮搬運三種完全不同的玩法，用同一組角色和故事串起來。
- **角色差異**：同一角色在不同遊戲有不同技能，但定位一致（例如 Bob 都是「隱匿、遠距」）。
- **演出**：對打大招全場凍結＋滿版插畫，加上命中停頓、慢動作 KO 等格鬥遊戲手感設計。
- **劇情分鏡**：故事模式劇情有鏡頭運鏡、對峙切入與講話動畫，台詞依兩位玩家的角色與每關勝負變化。
- **清大題材**：成功湖、禮堂、宿舍頂樓、抽籤季、校長 NPC。

### Proposal（3%）
- 已於 12/7 繳交（[proposal.pdf](docs/proposal/proposal_submitted.pdf)）。A 撰寫遊戲架構、搶蝸牛殼、對打、系統章節；B 撰寫第三關章節。

### 半成品展示（2% bonus）
- 半成品影片（對打的走動、攻擊、死亡）由 B 錄製繳交。

---

## 7. 程式架構（OOP）

```
Scene（抽象）
 ├─ TitleScene、MainMenuScene、ModeSelectScene、LobbyScene、CharacterSelectScene、ResultScene、AboutScene…
 └─ MiniGame（小遊戲共同流程：按鍵說明、暫停、結算）
     ├─ CrownGame       搶蝸牛殼
     ├─ FightingGame    蝸牛殼保衛戰
     └─ DandoriGame     宿舍物資爭奪戰

GameObject（抽象：位置、碰撞框、update/draw）
 └─ Character（HP、暈眩、狀態效果、技能冷卻）
     ├─ TopDownCharacter → CrownPlayer          俯視移動
     └─ PlatformCharacter                       重力、跳躍、下穿平台
 └─ WanderingNpc → DormSupervisor、Dog；SnailShell、ItemBox、WoodWall、Projectile…

Skill（抽象）→ BoostSkill、WoodWallSkill、RoachPullSkill、BobStealthSkill、MysteryDashSkill、
               BookThrowSkill、FlutterSkill、BackstepSkill、DashStrikeSkill
ItemEffect（抽象）→ SpeedUpEffect、SlowDownEffect、SelfStunEffect、BlindEffect、TimeBonusEffect、TeleportEffect
UltimateCutIn（抽象）→ StudentCutIn、RoachyCutIn、BobCutIn、MysteryCutIn
StoryActor（抽象：劇情中的角色，立繪、表情、動畫）→ PlayerActor（玩家角色）、KaoActor（校長，剪影／探頭）
StoryScene 劇情場景 ─ StoryScript（讀劇本指令）、StoryCamera（分鏡）、DialogBox ─ TypewriterText（打字機字幕）
```

- **多型**：小遊戲、技能、道具效果、大招演出都由父類別指標呼叫，新增一種只要多寫一個子類別。
- **共用系統**（`src/core/`）：`Game` 主迴圈、`SceneManager` 切場景、`InputManager` 雙人按鍵、`ResourceManager` 圖片／字型快取、`AudioManager` BGM 與音效。

## 8. 素材來源
- 角色、屋頂地圖、介面：吳是悅（組員 A 舊作《King of the House》的繪者，經同意沿用）。搶蝸牛殼沿用組員 A 舊作（Cocos）的玩法，以 Allegro + C++ 重新撰寫，已取得助教同意。
- 對打的補畫動作影格、背景、大招插畫：以原作者的圖為參考，用 AI 圖像模型生成後手動修整（原作者同意）。
- 音樂、音效、字型：來源與授權詳見 [assets/CREDITS.md](assets/CREDITS.md)。

## 9. 分工

依 proposal 原訂的工作分配：

| 組員 | 原訂負責內容 |
|---|---|
| **A 林芷瀅** | 程式框架、場景系統、角色系統、**搶蝸牛殼**、**蝸牛殼保衛戰** |
| **B 黃昱僖** | 大廳、設定、排行榜、劇情系統、**宿舍物資爭奪戰**、半成品影片 |

**分工比例（依原訂分配推估）：A 60%／B 40%**

| 項目 | A | B |
|---|---|---|
| 共用系統 | 程式框架、場景系統、角色系統 | 大廳、設定、排行榜、劇情系統 |
| 小遊戲 | 2 款 | 1 款 |
| 其他 | — | 半成品影片 |
