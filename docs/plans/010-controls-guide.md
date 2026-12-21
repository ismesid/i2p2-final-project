# 010 — 開場按鍵說明（Controls Guide）

| 欄位 | 內容 |
|---|---|
| 狀態 | 已完成（PR #10 merge，2026-12-15） |
| 負責組員 | 組員 A |
| 撰寫 AI | Claude |
| 建立日期 | 2026-12-15 |
| 核准日期 | 2026-12-15 |
| 對應 proposal 章節 | §7 操作（只是把既有按鍵顯示出來，不新增／不改變任何玩法） |

## 1. 目標
進入**搶蝸牛殼（Snail Scramble）**與**對打（Shell Showdown）**之前，先跳出一個「按鍵說明」彈出視窗：左邊 P1、右邊 P2，用畫出來的鍵帽圖示顯示每個按鍵做什麼，並依照**該玩家選的角色**顯示角色專屬技能。兩位玩家各自按下確認鍵「Ready」，兩人都準備好才開始遊戲（倒數／選地圖）。遊戲中按 ESC 的暫停選單也能再打開這張說明。

做完後：第一次玩的人不用問「怎麼跳、怎麼放大招」，Demo 時助教也能直接上手。

## 2. 範圍
- **要做**：
  - 共用 UI 元件 `ControlsGuide`（彈出視窗：半透明遮罩＋面板＋兩欄＋鍵帽＋Ready 狀態）。
  - 搶蝸牛殼、對打兩款各自提供說明內容（遊戲目標一句話＋按鍵表）。
  - 進入方式：從選角、故事模式、大廳進入時顯示；**暫停選單 Restart／結算畫面 Restart 不再顯示**（已經看過，避免煩人）。
  - 暫停選單新增一項 `Controls`，可隨時查看（查看模式，不需要 Ready）。
  - 截圖除錯模式預設不顯示（不影響既有截圖指令），`--set guide=1` 才顯示。
- **不做**：
  - 宿舍物資爭奪戰（組員 B 的遊戲）**不加**；但介面設計成 opt-in，組員 B 之後想加只要覆寫一個函式。
  - 不做改鍵（key rebinding）、不做「不再顯示」勾選與存檔、不做動畫教學／示範影片。
  - 不新增圖片素材（鍵帽用 Allegro primitives 畫，不需登記 CREDITS）。
  - 不修正 `CharacterInfo::fightSkill()` 的舊文字（見 §6）。

## 3. 設計

### 3.1 參考常見遊戲的顯示方式
同機雙人遊戲常見的開場說明有幾個共通點，本計畫採用：
1. **鍵帽圖示而不是純文字**：畫出像鍵盤按鍵的小方塊（WASD 排成鍵盤上的倒 T 形），玩家一眼就對得上自己的鍵盤。
2. **左右兩欄＝左右兩位玩家**：P1 在左（藍色系）、P2 在右（紅色系），跟兩人實際坐的位置與鍵盤左右半邊一致。
3. **動作名稱＋一句話效果**：例如「G　Heavy　橫揮原文書把對手打飛」（只講效果，不講規則）。
4. **角色專屬招式**：格鬥遊戲的「招式表」概念，每欄顯示該玩家選的角色頭像與它的技能。
5. **雙方 Ready 才開始**：派對遊戲常見的「每人按自己的確認鍵 → 顯示 READY ✓」，避免一個人先跳過、另一個人還沒看完。
6. **暫停選單可以再看一次**（Controls）。

### 3.2 畫面草圖（1280×720）
```
┌──────────────────────── Snail Scramble ────────────────────────┐
│      搶到蝸牛殼並累積持有 30 秒就贏！（遊戲目標一句話）          │
├──────────────── P1 ───────────────┬──────────────── P2 ─────────┤
│ [頭像] Student 學生                │ [頭像] Roachy 蟑螂           │
│     [W]                           │      [↑]                    │
│  [A][S][D]   Move 移動             │   [←][↓][→]  Move 移動       │
│  [F]  Boost 加速                   │   [,]  Boost 加速            │
│  [G]  Ultimate 大招：放木牆擋路…   │   [.]  Ultimate 大招：吸人…  │
│  [H]  Taunt 嘲諷                   │   [/]  Taunt 嘲諷            │
│                                   │                             │
│      按 [F] 準備    → READY ✓      │      按 [,] 準備             │
└───────────────────────────────────┴─────────────────────────────┘
                        ESC：暫停選單
```
- 遊戲畫面（地圖／選地圖畫面）畫在後面，上面蓋半透明黑色遮罩 → 有「彈出視窗」感。
- 文字：標題與動作名稱用英文（符合 2026-11-22「介面英文」決策），說明用中文（`cubic_11` 支援中英）。

### 3.3 兩款遊戲的內容
**Snail Scramble**（目標：搶到蝸牛殼，累積持有 30 秒獲勝）
| 動作 | P1 | P2 | 說明 |
|---|---|---|---|
> **說明文字原則（組員 A 2026-12-15）**：每列只用一句話講「**按下去會發生什麼效果**」，不寫使用條件、冷卻、能量等規則。說明在**選完角之後**才出現，畫面上**只顯示兩位玩家選到的角色**（左欄 P1 的角色、右欄 P2 的角色）；下面的四角色表格只是程式裡的資料來源，不會四個一起畫出來。

| 動作 | P1 | P2 | 說明（共用） |
|---|---|---|---|
| Move | WASD | 方向鍵 | 移動 |
| Boost | F | , | 短時間跑得更快 |
| Ultimate | G | . | 角色大招（見下表） |
| Taunt | H | / | 頭上冒出嘲諷表情 |

| 角色 | Ultimate（G／.） |
|---|---|
| Student | 放出木牆擋路，撞到的人暈眩 |
| Roachy | 把附近的對手吸過來並暈眩 |
| Bob | 隱形，期間可瞬移兩次 |
| Mystery | 往前衝刺，再按一次瞬間回到原位 |

**Shell Showdown**（目標：三戰兩勝，HP 歸零或被打出場外就輸一回合）
| 動作 | P1 | P2 | 說明（共用） |
|---|---|---|---|
| Move | A／D | ←／→ | 左右移動 |
| Jump | W | ↑ | 跳躍，空中再按一次二段跳 |
| Guard | 按住 S | 按住 ↓ | 按住：擋下正面攻擊 |
| Drop | S＋W | ↓＋↑ | 從平台往下跳 |
| Light | F | , | 角色專屬（見下表） |
| Heavy | G | . | 角色專屬（見下表） |
| Skill | H | / | 角色專屬（見下表） |

| 角色 | Light（F／,） | Heavy（G／.） | Skill（H／/） |
|---|---|---|---|
| Student | 用書角往前短打 | 橫揮原文書把對手打飛 | 朝前丟出原文書 |
| Roachy | 前腳快速連拍 | 把對手拉近再甩出去 | 拍翅飛起，可飛回平台 |
| Bob | 朝前射出一支筆 | 射出重筆箭，把對手擊退 | 往後閃步拉開距離 |
| Mystery | 快速出拳 | 蓄力重拳把對手打飛 | 高速衝刺攻擊 |

角色專屬說明寫在 `CrownGame`／`FightingGame` 各自的小表格（依 `docs/design/fighting.md` §3 與實際技能行為），不用 `CharacterInfo` 的舊文字。

### 3.4 新增／修改的檔案
| 檔案 | 類別 | 職責 | 備註 |
|---|---|---|---|
| `src/ui/ControlsGuide.h/.cpp` | `ControlsGuide`（新）＋ `ControlRow`、`ControlsSheet` 資料結構 | 彈出視窗的狀態（Ready／查看模式）、輸入、繪圖（鍵帽、兩欄、頭像） | ★ 新共用 UI（兩款遊戲使用 → 放 `src/ui/`） |
| `src/core/InputManager.h/.cpp` | `InputManager` | 新增 `static std::string keyLabel(int player, Action action)`：回傳鍵帽上要印的字（"W"、","、"↑"…），和 `keyFor()` 放在一起，之後改鍵說明不會不同步 | ★ 共用介面（只新增函式） |
| `src/core/MiniGame.h/.cpp` | `MiniGame` | 新增 `virtual ControlsSheet controlsSheet() const`（預設回傳空 → 不顯示）；建構子讀出並清除 skip 旗標（見 3.6）；第一次 `update()` 時取 `controlsSheet()`：有內容就 `pauseMenu.setHasControls(true)`，且沒被要求跳過就打開說明；說明開著時不呼叫 `updateGame()`；暫停選單選 `Controls` 時開查看模式；新增 protected `forceControlsGuide()` 給子類別的除錯選項用。說明狀態與 `paused` 分開存，`isPaused()` 行為不變 | ★ 共用介面；宿舍物資爭奪戰沒覆寫 → 行為完全不變 |
| `src/core/GameSession.h` | `GameSession` | 新增 `bool skipNextControlsGuide = false;`（兩種 Restart 設成 true；`MiniGame` 建構子讀出後**無條件**設回 false） | ★ 共用介面 |
| `src/ui/PauseMenu.h/.cpp` | `PauseMenu` | 建構子簽名**不變**；新增 `void setHasControls(bool)`（預設 false）。為 true 時在 Restart 下面多一項 `Controls`，回傳新的 `Result::Controls`。項目改用 `std::vector<Item> items` 列出目前有哪些項目，`selected` 是 vector 的位置（插入 Controls 後 BGM／SFX／Exit 的索引不會亂）；面板高度依項目數計算（6 項需約 494 px，現在固定 460） | ★ 共用 UI；宿舍物資爭奪戰不會呼叫 `setHasControls` → 選單仍是 5 項 |
| `src/scenes/ResultScene.cpp` | `ResultScene` | 按 Restart 前設 `skipNextControlsGuide = true` | 組員 A 的框架 |
| `src/games/crown/CrownGame.h/.cpp` | `CrownGame` | 覆寫 `controlsSheet()`；除錯選項 `guide=1`（在 `applyDebugOption` **最開頭**處理，呼叫 `forceControlsGuide()`） | |
| `src/games/fighting/FightingGame.h/.cpp` | `FightingGame` | 覆寫 `controlsSheet()`（含四角色招式小表）；除錯選項 `guide=1`（同樣放最開頭：現有第 538 行對不認得的 key 會 `beginMatch()` 跳過選地圖，放後面會拍不到「說明 → 選地圖」） | |

### 3.5 類別關係與重點設計（Demo 解說用）
- **多型（Template Method）**：`MiniGame` 已經用 `updateGame()`／`drawGame()` 讓子類別只寫遊戲本身；這次再加一個虛擬函式 `controlsSheet()`，**父類別決定「什麼時候顯示、顯示時暫停遊戲」，子類別只提供「要顯示什麼」**。三款遊戲共用同一套流程，不用各自寫一次。
- **組合**：`MiniGame` 擁有一個 `ControlsGuide`（和它擁有 `PauseMenu` 一樣），`ControlsGuide` 不知道是哪款遊戲，只吃 `ControlsSheet` 資料 → 純 UI 元件、可重用。
- **資料與畫面分離**：`ControlsSheet` 只是資料（標題、目標、每列的動作／按鍵／說明），`ControlsGuide` 只負責畫。新增一款遊戲的說明＝填一張表。
- **為什麼不在 `MiniGame` 建構子裡打開說明**：C++ 建構子裡呼叫虛擬函式不會呼叫到子類別的版本（子類別還沒建好），所以改成「第一次 `update()` 時再檢查」。這是 Demo 可以講的 C++ 細節。
- **按鍵字從 `InputManager` 來**：說明上的字跟實際判定用同一份對照表，不會發生「畫面寫 F、實際是 J」。
- **Ready 鍵不會漏到遊戲裡**：說明關閉的那一幀直接 `return`，不呼叫 `updateGame()`；下一幀「剛按下」旗標已被 `endFrame()` 清掉，所以按 F 準備不會同時觸發加速／輕攻擊／選地圖確認。

### 3.6 介面流程
| 進入方式 | 顯示說明？ |
|---|---|
| 選角完成 → 遊戲（自由模式） | ✅ Ready 模式 |
| 故事模式進入 Stage 1／Stage 2 | ✅ Ready 模式 |
| 暫停選單 → Restart | ❌ 直接開始 |
| 結算畫面 → Restart | ❌ 直接開始 |
| 暫停選單 → Controls | ✅ 查看模式（任一確認鍵或 ESC 回暫停選單） |
| 截圖除錯模式 | ❌（`game.isScreenshotMode()` 預設關閉；`--set guide=1` 才顯示。`--set` 在建構與 `onEnter()` 之後、第一幀 `update()` 之前套用，所以和「第一次 update 才打開」可配合） |

**skip 旗標的生命週期**：兩種 Restart 把 `session.skipNextControlsGuide` 設 true → 下一個 `MiniGame` 的**建構子**讀出存成成員 `skipGuide`，並**無條件**設回 false（建構子只讀資料、不呼叫虛擬函式，安全）→ 第一次 `update()` 才用 `skipGuide` 決定。這樣宿舍物資爭奪戰按 Restart 也會被清掉，不會漏到下一場搶蝸牛殼。

- Ready 模式：P1 按 F、P2 按 , 切換自己的 READY（再按一次取消）；兩人都 READY 後等 0.4 秒關閉（讓玩家看到兩個 ✓），**這 0.4 秒內鎖定、不能再取消**。按 Enter／空白鍵＝兩人一起準備（單人測試方便）。
- Ready 模式中按 ESC：照常打開暫停選單（可以直接回大廳）；關掉暫停後回到說明。
- `MiniGame::update()` 的處理順序：① 說明在**查看模式**時，先交給 `ControlsGuide` 處理（ESC 或確認鍵 → 關閉說明、回暫停選單）然後 `return`，不走下面的 ESC 暫停切換；② ESC 切換暫停；③ 暫停中跑 `PauseMenu`，選到 `Controls` 的那一幀**只打開說明就 `return`**（避免同一幀的確認鍵立刻把說明關掉）；④ 說明在 Ready 模式 → 更新說明、`return`；⑤ 否則 `updateGame()`。
- 查看模式也接受滑鼠左鍵點擊關閉（暫停選單本身支援滑鼠）。
- 開場說明（Ready）開著時按 ESC 再選 `Controls`：直接回到開場說明（不另開查看模式），保留兩人已按的 READY（刻意設計）。
- **初始化時機**：`SceneManager` 淡入的 0.3 秒內只呼叫 `draw()`、不呼叫 `update()`。為了不讓玩家先看到沒有說明的畫面，把「取 `controlsSheet()`、設定 `PauseMenu`、決定要不要打開說明」包成私有的 `initGuideOnce()`（`guideInitialized` 旗標防重複），在 `update()` 與 `draw()` 開頭都呼叫（此時子類別已建好，呼叫虛擬函式安全）。
- `MiniGame::draw()` 疊放順序：`drawGame()` → 說明在 Ready 模式時畫說明 → `paused` 且不在查看模式時畫 `PauseMenu` → 查看模式時只畫說明（不畫 PauseMenu）。所以 Ready 說明上按 ESC，暫停選單會蓋在說明上面。
- 兩種 Restart 都要在 `changeScene(SceneFactory::createMiniGame(...))` **之前**設 skip 旗標（新場景的建構子在 `createMiniGame` 裡就執行）。
- `InputManager::keyLabel()` 對方向鍵回傳 "↑↓←→"；若 `cubic_11` 沒有這些字，由 `ControlsGuide` 認出這幾個字串改畫三角形（在 `keyLabel` 註解寫明這個約定）。
- 對打自由模式：順序是 **說明 → 選地圖 → Round 1**（說明是 `MiniGame` 層級，選地圖在 `FightingGame` 內）。
- 說明開著時搶蝸牛殼的開場倒數**不會開始跑**（`updateGame()` 沒被呼叫）。
- BGM：`onEnter()` 照舊播放，說明畫面時就有音樂。

## 4. 實作步驟（可試玩里程碑）

### M1：開場說明（Ready 模式）
1. `InputManager::keyLabel()`。
2. `ControlsGuide`（資料結構、Ready 狀態、鍵帽繪製、兩欄版面、頭像）。
3. `MiniGame` 加 `controlsSheet()` 虛擬函式與「第一次 update 打開」邏輯；`GameSession::skipNextControlsGuide`；`MiniGame::restart()` 與 `ResultScene` Rematch 設 skip。
4. `CrownGame`、`FightingGame` 覆寫 `controlsSheet()`、除錯選項 `guide=1`。
5. 截圖自測（見 §5），0 warning 編譯。

### M2：暫停選單 Controls
1. `PauseMenu` 加 `Controls` 項目與 `Result::Controls`（只有 `hasControls` 時出現）。
2. `MiniGame` 處理 `Controls`：開查看模式，關閉後回暫停選單。
3. 截圖自測、確認宿舍物資爭奪戰暫停選單沒有變。

## 5. 驗收方式
- [ ] `mingw32-make` 編譯 0 warning。
- [ ] **M1** 自由模式選 Student vs Roachy 進搶蝸牛殼 → 先看到說明：左欄 Student 頭像＋WASD/F/G/H，右欄 Roachy 頭像＋方向鍵/,/./ /；大招說明分別是木牆、吸人。
- [ ] **M1** 只按 F → 左欄顯示 READY ✓，遊戲還沒開始；再按 , → 兩人 ✓，約 0.4 秒後說明消失、開場倒數開始；按 F 的那一下**沒有**觸發加速。
- [ ] **M1** 說明開著時等 10 秒 → 倒數沒有跑、角色不能動。
- [ ] **M1** 進對打（自由模式）→ 說明（Jump／Guard／Drop／Light／Heavy／Skill；選 Bob 的那欄 Light 寫「朝前射出一支筆」、Skill 寫「往後閃步拉開距離」；每列都只寫效果，沒有能量／冷卻等規則文字）→ Ready → 選地圖畫面 → 選地圖時按 F 沒有被說明那一下誤觸。
- [ ] **M1** 故事模式 Stage 1、Stage 2 都會出現說明。
- [ ] **M1** 結算畫面 Restart、暫停選單 Restart → **不**出現說明，直接開始。
- [ ] **M1** 宿舍物資爭奪戰 → 結算 Restart → 回大廳 → 進搶蝸牛殼 → **仍會**出現說明（skip 旗標沒有漏到下一場）。
- [ ] **M1** 兩人都 READY 後 0.4 秒內再按 F → 不會取消。
- [ ] **M1** 說明畫面按 ESC → 暫停選單；Back to Lobby 可正常回大廳。
- [ ] **M1** 宿舍物資爭奪戰進場**沒有**說明、行為不變。
- [ ] **M1** 既有截圖指令（`--screenshot crown …`、`--screenshot fighting …`）結果不變；加 `--set guide=1` 會拍到說明畫面。
- [ ] **M2** 遊戲中 ESC → 暫停選單有 `Controls`（6 項都在面板內）→ 打開看到同一張說明（沒有 Ready 提示，不會一打開就被同一下確認鍵關掉）→ 按確認或 ESC 回**暫停選單**（不是直接回遊戲）→ BGM／SFX 音量列仍調得動 → Resume 繼續遊戲。
- [ ] **M2** 宿舍物資爭奪戰的暫停選單仍是原本 5 項。

## 6. 風險與待決問題
- **改到共用介面**：`src/core/MiniGame.h`、`GameSession.h`、`InputManager.h`、`src/ui/PauseMenu.h`、新增 `src/ui/ControlsGuide.h`。組員 B 的 `DandoriGame` 繼承 `MiniGame`，但因為 `controlsSheet()` 有預設實作、`PauseMenu` 建構子不變（`Controls` 項只在 `setHasControls(true)` 時出現）、`isPaused()` 行為不變，**組員 B 的程式不用改**。要在 commit／PR 標註並告知隊友（他之後若想加說明，只要覆寫 `controlsSheet()`）。
- **規模**：預估約 350 行（`ControlsGuide` 約 200 行，其餘各檔小改）且改共用介面 → 依 `AGENTS.md` 開分支 `plan/010-controls-guide` + PR，組員 A 自審 merge。
- **字型**：`cubic_11` 需確認有 ↑↓←→ 字元；若沒有，鍵帽改用 primitives 畫三角箭頭（實作時截圖確認）。
- **`CharacterInfo::fightSkill()` 文字是舊版**（例：Roachy 寫「範圍吸引」，實際 H 是拍翅起飛）。本計畫不用它，改在 `FightingGame` 寫招式表；目前也沒有其他地方顯示它。要不要順手修正留給之後的小修。
- **時程**：今天 12/15，對打與搶蝸牛殼都已完成，這是 Demo（12/22／24）前的體驗改善；M1 約半天、M2 約 1–2 小時，不影響 12/19 完成目標。
- **不改 proposal**：只是把 proposal §7 已列的操作顯示在畫面上，不新增玩法。

---

## 審查紀錄
<!-- 每一輪審查貼在這裡，格式見 docs/templates/review_template.md。撰寫 AI 修改後在每條意見下方回覆處理方式。 -->

### 第 1 輪審查

| 欄位 | 內容 |
|---|---|
| 審查者 | Claude 獨立子代理 |
| 日期 | 2026-12-15 |
| 判定 | 需修改 |

#### 檢查清單
- [x] 規則：只用 Allegro + C++、有 OOP、無抄襲／模板相似風險（Template Method＋組合，鍵帽用 primitives 畫，不新增素材）
- [x] 與 proposal 一致（只把 proposal §7 已列的按鍵畫出來；按鍵表與 `InputManager::keyFor()`、`CrownPlayer`、`PlatformCharacter` 的實際判定相符）
- [x] 時程可行、沒有過度設計
- [x] 檔案放在正確資料夾、命名符合 `AGENTS.md`
- [ ] 不會破壞對方負責的模組；共用介面變更已說明（見 🔴1、🔴2）
- [x] 組員能在 Demo 時解釋
- [x] 驗收方式具體可檢查

#### 意見
1. 🔴 `PauseMenu(hasControls)` 沒辦法照計畫的方式傳：`pauseMenu` 在 `MiniGame` 建構子初始化列表建立，`DandoriGame` 不會傳參數，而建構子裡也不能呼叫虛擬的 `controlsSheet()`。建議改為 `PauseMenu::setHasControls(bool)`，由 `MiniGame` 第一次 `update()` 設定。
   - **回覆**：已修改。`PauseMenu` 建構子不變，新增 `setHasControls(bool)`，`MiniGame` 第一次 `update()` 取得 `controlsSheet()` 後設定（§3.4、§6）。
2. 🔴 `skipNextControlsGuide` 清除時機：宿舍物資爭奪戰按 Restart 也會設旗標，若只在有說明時清除，會漏到下一場搶蝸牛殼。建議 `MiniGame` 建構子讀出存成員並無條件清掉，並補驗收情境。
   - **回覆**：已修改。§3.6 新增「skip 旗標的生命週期」；§5 補「宿舍 → Restart → 回大廳 → 搶蝸牛殼仍出現說明」。
3. 🟡 查看模式下 ESC 會被 `MiniGame` 的暫停切換先吃掉。
   - **回覆**：已修改。§3.6 寫明 `update()` 處理順序，查看模式先交給 `ControlsGuide` 並 `return`。
4. 🟡 選到 `Controls` 那一幀的確認鍵會立刻關掉說明。
   - **回覆**：已修改。選到 Controls 那一幀只打開就 `return`（§3.6 ③），驗收也補上。
5. 🟡 `PauseMenu` 6 項超出面板（494 > 460），且 enum 索引會位移。
   - **回覆**：已修改。改用 `std::vector<Item>` 列項目、`selected` 為 vector 位置，面板高度依項目數計算（§3.4）。
6. 🟡 `FightingGame::applyDebugOption` 的 `guide` 要放最前面（第 538 行會 `beginMatch`），並用 protected `forceControlsGuide()`。
   - **回覆**：已修改（§3.4、§3.6）。
7. 🟢 結算畫面按鈕實際叫 `Restart`。
   - **回覆**：已修改，全文改為「結算畫面 Restart」。
8. 🟢 兩人 READY 後 0.4 秒鎖定；查看模式可接受滑鼠點擊。
   - **回覆**：兩者都採用（§3.6、§5）。
9. 🟢 說明狀態與 `paused` 分開存，`isPaused()` 不變。
   - **回覆**：已採用（§3.4、§6）。

### 第 2 輪審查

| 欄位 | 內容 |
|---|---|
| 審查者 | Claude 獨立子代理 |
| 日期 | 2026-12-15 |
| 判定 | 通過 |

#### 檢查清單
- [x] 規則：只用 Allegro + C++、有 OOP、無抄襲／模板相似風險
- [x] 與 proposal 一致
- [x] 時程可行、沒有過度設計
- [x] 檔案放在正確資料夾、命名符合 `AGENTS.md`
- [x] 不會破壞對方負責的模組；共用介面變更已說明（`DandoriGame` 只用 `MiniGame(game, id)` 與 `isPaused()`，兩者不變）
- [x] 組員能在 Demo 時解釋
- [x] 驗收方式具體可檢查

#### 上一輪 🔴 確認
- 🔴1 `PauseMenu(hasControls)`：已解決（`setHasControls`，第一次 update 設定）。
- 🔴2 skip 旗標清除時機：已解決（建構子讀出並無條件清除，驗收已補）。

#### 意見
1. 🟡 淡入 0.3 秒只呼叫 `draw()`，說明會晚出現。建議 `initGuideOnce()` 在 `update()` 與 `draw()` 開頭都呼叫。
   - **回覆**：已採用（§3.6）。
2. 🟡 `MiniGame::draw()` 疊放順序要寫清楚（Ready＋暫停、查看模式）。
   - **回覆**：已採用（§3.6）。
3. 🟢 skip 旗標要在 `createMiniGame` 之前設。
   - **回覆**：已寫入 §3.6。
4. 🟢 Ready 說明 → ESC → Restart 會跳過說明，符合規則，可接受。
   - **回覆**：維持現狀。
5. 🟢 `keyLabel()` 方向鍵字元與畫三角形的約定寫在註解。
   - **回覆**：已寫入 §3.6。
6. 🟢 確認 Ready 鍵不會漏到遊戲與選地圖。
   - **回覆**：無需修改。

### 程式審查 第 1 輪

| 欄位 | 內容 |
|---|---|
| 審查者 | Claude 獨立子代理 |
| 日期 | 2026-12-15 |
| 判定 | 通過 |

- 範圍：`git diff main...HEAD -- src`，14 檔 +532／−28；`-Wall -Wextra` 0 warning。
- 逐項確認：Ready 說明不漏鍵、0.4 秒鎖定、ESC 暫停疊放、Controls 查看模式（開啟那一幀不被關、ESC 回暫停選單）、兩種 Restart 的 skip 旗標時機、截圖模式與 `guide=1`、`PauseMenu` vector 索引／滑鼠／音量皆正確；`DandoriGame` 不受影響。

#### 意見
1. 🟡 Ready 說明 → ESC → Controls 會直接回到 Ready 說明，計畫沒寫。
   - **回覆**：已補在 §3.6（刻意保留 READY 狀態）。
2. 🟢 宿舍暫停面板高度 460→450。
   - **回覆**：已修，去掉 `-10`，5 項時面板高度維持 460。
3. 🟢 `drawKeys()` 回傳值沒用到。
   - **回覆**：已改成 `void`。
4. 🟢 計畫寫 `ControlEntry`，程式叫 `ControlRow`。
   - **回覆**：計畫已改。
5. 🟢 Guard 文字計畫與程式不一致。
   - **回覆**：計畫同步為程式的「按住：擋下正面攻擊」。
