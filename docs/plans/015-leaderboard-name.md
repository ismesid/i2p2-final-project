# 015 — 排行榜輸入名字

| 欄位 | 內容 |
|---|---|
| 狀態 | 完成（Windows 編譯與實體鍵盤待組員驗收） |
| 負責組員 | 組員 A |
| 撰寫 AI | Claude（Opus 5.5） |
| 建立日期 | 2026-12-21 |
| 核准日期 | 2026-12-21 |
| 對應 proposal 章節 | §6 系統功能「本地排行榜」（加強既有功能，不改 proposal） |

**來源**：組員 A 2026-12-21：「排行榜登陸的名字可以是：劇情版三個遊戲結束後可以輸入想登記的名字；自由版遊戲結束後輸入想登記的名字」。

## 1. 目標
做完之後：
1. **自由模式**：一場有勝方的比賽結束，如果勝方的成績**擠進該遊戲前 5 名**，結算畫面先跳出「輸入名字」視窗，讓勝方輸入要登記的名字，確認後才寫進排行榜。
2. **故事模式**：三關打完、結局劇情播完後，只要有任何一關有可登記的紀錄（有勝方、非 Demo），就進入「登記名字」畫面。三關中有擠進前 5 名的玩家依序（P1 → P2）輸入名字；他在三關中贏下的所有紀錄都用這個名字登記。之後顯示排行榜，再回主選單。
3. **排行榜**顯示登記的名字（沒有登記名字的舊紀錄顯示角色名）。

## 2. 範圍
- **要做**：上面 3 項；存檔格式加一欄名字（相容舊檔）；截圖除錯選項。
- **不做**：
  - 不支援中文輸入：Allegro 5 只用 `KEY_CHAR` 把組好的字元送出來，沒有 IME 組字中的事件，也沒有選字視窗，所以限制只收 ASCII。名字只收**英文字母、數字、空白、`-`、`_`**，最多 **10 個字**。
  - 沒擠進前 5 名、平手、開過 Demo 模式（計畫 014）的場次：不跳輸入視窗（平手、Demo 照舊不記錄；沒進前 5 名照舊直接用角色名記錄）。
  - 不做帳號、不做名字重複檢查、不做修改已登記的名字。
  - 不改第三關程式（`src/games/supply_game/`）：第三關的紀錄本來就由 `ResultScene` 寫入。

## 3. 設計

### 3.1 檔案與類別
| 檔案 | 類別 | 職責 |
|---|---|---|
| `src/core/SaveManager.h/.cpp` ★ | `LeaderboardEntry`、`SaveManager` | `LeaderboardEntry` 加 `std::string name`（空字串 = 顯示角色名），並加 `static LeaderboardEntry fromResult(const GameResult&)`（勝方角色、用時、分數，名字空白；`ResultScene` 與 `NameEntryScene` 共用，只寫一份）。新增 `int previewRank(const LeaderboardEntry&) const`：只算名次不寫檔（0 起算，沒進前 5 回傳 -1）；**`addRecord()` 內部直接呼叫 `previewRank()` 取得名次**，同分規則只有一份。存檔一行：`遊戲\|角色\|用時\|分數\|日期\|名字`；**名字空白時不寫最後的 `\|`**（讀檔用 `std::getline` 切欄位，會丟掉結尾的空欄位，寫了也讀不回來；程式註解寫明）；**讀檔時 5 欄（舊格式／沒名字）和 6 欄都接受**。寫檔前把名字裡的 `\|`、換行過濾掉（保險，輸入端已經擋） |
| `src/core/InputManager.h/.cpp` ★ | `InputManager` | 處理 `ALLEGRO_EVENT_KEY_CHAR`：**忽略 `event.keyboard.repeat` 為 true 的事件**（按住自動重複不收）；其餘把 Unicode 碼點 **32–126** 的字元累積到 `typed` 字串，`endFrame()` 清空（Backspace、Enter 的字元碼 < 32，自然被擋掉）。新增 `const std::string& typedText() const`、`void injectText(const std::string&)`（截圖除錯用，同樣只收 32–126）。`debugKeyCode()` 加 `"BACKSPACE"`。**Backspace 只用既有的 `wasKeyPressed(ALLEGRO_KEY_BACKSPACE)`**，不另外計數 |
| `src/core/DebugOptions.h/.cpp` ★ | `DebugOptions` | `InputEvent` 加 `std::string text`；`parseInput()` 支援 `幀:TEXT=字串:tap`（`TEXT=` 開頭的鍵名 = 注入文字，只在該幀注入一次）。欄位以 `:`、`;` 切開，**文字不能含這兩個字元**；`printUsage()` 補上這個用法與限制 |
| `src/core/Game.cpp` ★ | `Game` | `injectReplayFrame()`：事件有 `text` 就呼叫 `input.injectText()`，否則照舊 `injectKey()`（只加一個分支） |
| `src/core/GameSession.h` ★ | `GameResult`、`GameSession` | `GameResult` 加 `bool recordable() const`（有勝方且 `!demoUsed`；平手、Demo 的過濾只在這裡寫一次）；`GameSession` 加 `GameResult storyResults[3]`（故事模式三關各自的結果，和 `storyOutcomes` 同一套規則） |
| `src/ui/NameInput.h/.cpp`（新增，★ 共用 UI） | `NameInput` | 輸入框元件：`open(title)`、`close()`、`isOpen()`、`update(InputManager&, double dt)` 回傳 `None / Confirmed / Skipped`、`draw(ResourceManager&)`、`text()`。規則見 §3.2 |
| `src/scenes/ResultScene.h/.cpp` | `ResultScene` | 見 §3.3 |
| `src/scenes/NameEntryScene.h/.cpp`（新增） | `NameEntryScene : Scene` | 故事模式結尾的登記畫面，見 §3.4 |
| `src/scenes/StoryFlow.cpp` | `StoryFlow` | `start()` 清空 `storyResults`；`next()` 在 `storyOutcomes[stage] = …` 的下一行存 `storyResults[stage] = lastResult`（Restart、中途離開都自動正確，只有按 Next Stage 才會記）；`goToStep()` 走到 `STEP_COUNT`（結局播完）時：`storyResults` 有任何 `recordable()` → 換到 `NameEntryScene`，否則照舊回主選單 |
| `src/scenes/LeaderboardScene.h/.cpp` | `LeaderboardScene` | `.h` 加 `void setTab(GameId)`（`tab` 是 private，供 `NameEntryScene` 指定分頁）。「Winner」欄改名 **Player**：有名字顯示名字，後面用小一號灰字加角色英文名，例「LINDA  Bob」；沒名字只顯示角色名（和現在一樣）。空間不夠的處理見 §5 |
| `src/scenes/SceneFactory.cpp` | — | 截圖入口 `nameentry`（假的故事紀錄，見 §5） |

### 3.2 `NameInput`（輸入框）
- 畫面：置中的 `UiDraw::panel` 像素框，標題例「P1 Bob - New Record! #2」，下面一行說明「Type your name (A-Z, 0-9), Enter: OK, Esc: skip」，中間是輸入框＋閃爍游標。
- 預設文字：空白。
- **輸入鎖**：`open()` 之後 **0.6 秒**內，`update()` 不處理任何字元、Backspace、Enter、Esc，框裡顯示灰色提示（例「...」）。理由：打開輸入框前玩家常在連按（劇情跳過用 Enter／ESC／F，小遊戲結束時還在按攻擊鍵），不鎖的話一開框就被當成確認或跳過。
- 輸入：鎖結束後，從 `typedText()` **只收** `A–Z a–z 0–9 空白 - _`，其他字元忽略；超過 10 個字不再加。`InputManager` 已忽略按住的自動重複，所以按住字母**不會**連續輸入（名字只有 10 個字，不需要）。
- Backspace：`wasKeyPressed(ALLEGRO_KEY_BACKSPACE)` 一次刪最後一個字（不支援按住連刪）。
- **Enter** 確認：去掉前後空白；結果是空字串時，視為 Skip。
- **Esc** 跳過（Skipped）：用角色名登記（`name` 留空）。
- **不用 F／逗號確認**：F 是可以打的字母，所以確認只認 Enter。
- **回傳 `Confirmed`／`Skipped` 的那一幀，呼叫端必須在這一幀就 return**，不能再處理按鈕選單或開下一個框（見 §3.3、§3.4），因為那一幀的 Enter／Esc 仍是「剛按下」。
- 理由：一個小元件同時給 `ResultScene`（自由模式）和 `NameEntryScene`（故事模式）用，兩邊外觀和規則一樣，Demo 時只要解釋一次。

### 3.3 結算畫面 `ResultScene`
在 `update()` 先更新既有 clock、走路與跳舞動畫，再於 `menu.update()` 之前處理輸入框。截圖模式第一次 update 先以全部 --set 的最終結果執行一次登記判斷。正常模式仍在建構時判斷一次。
```
if (nameInput.isOpen()) {                 // 框開著
    結果 = nameInput.update(input, dt);
    if (結果 != None) 完成登記（見下）;
    return;                               // 框開著、或這一幀剛關掉：選單和 ESC 一律下一幀才處理
}
```
`recordToLeaderboard()` 改成：
1. 不是 `result.recordable()`（平手、Demo 場次）：照舊不記錄。
2. 組出 `entry = LeaderboardEntry::fromResult(result)`。
3. **自由模式**：
   - `rank = save().previewRank(entry)`。
   - `rank < 0`（沒進前 5）：照舊 `recordRank = addRecord(entry)`（名字空白），不跳視窗。
   - `rank >= 0`：`nameInput.open("P1 Bob - New Record! #2")`。確認或跳過後 `entry.name = text`（Skipped 時明確指定空字串，不能沿用已打的文字）、`recordRank = addRecord(entry)`；「New Record! #n」照舊閃爍。
   - 勝方走路、跳舞動畫照常在背景播；輸入框畫在最上層。
4. **故事模式**：
   - **不寫檔、不存任何狀態**（三關結果由 `StoryFlow::next()` 存進 `session.storyResults`，見 §3.1）。
   - `recordRank = previewRank(entry)`：只用來顯示。`recordRank >= 0` 時，標題下方照舊顯示「New Record! #n」，旁邊小字「Enter your name after the story」。
   - 理由：組員 A 要求故事模式在三關結束後才輸入名字；中途離開故事（暫停選單回主選單）就不登記，規則簡單：「故事要玩完才上榜」。
5. **第三關（`result.supply`）**：`draw()` 目前畫完 `drawSupplyResult()` 和選單後會**提早 return**。輸入框（自由模式）與故事提示小字（故事模式）要在這個 return **之前**畫；「New Record! #n」文字第三關維持不顯示（不改版面）。`result.score` 本來就是勝方分數（`SupplyGame.cpp:667` 的 `max(scores[0], scores[1])`），不用改第三關。
6. **截圖除錯**：`applyDebugOption` 新增 `seconds=` 與 `score=`。截圖模式建構時不登記，所有結果選項只更新結果與畫面資料。因 `Game::runScreenshot()` 在第一幀前套用全部選項，`ResultScene` 用一次性待處理旗標，在第一次 update 判斷最終結果後清旗標。禁止每個選項重跑登記。第三關範例的勝方分數與 result.score 同步，同一組參數換序應得到相同結果。驗證切換 game、outcome 與重複指定 seconds 不會在記憶體多留範例紀錄。
7. 截圖模式（`readOnly`）照舊不寫檔。

### 3.4 故事結尾 `NameEntryScene`
- 進場時：
  - 把 `storyResults` 裡 `recordable()` 的結果用 `LeaderboardEntry::fromResult()` 組成待登記的 `entries`（含所屬玩家：`P1Win` → P1，`P2Win` → P2）。
  - **要輸入名字的玩家** `askList` = `previewRank(entry) >= 0` 的紀錄所屬玩家，去重，P1 在前。可以是 0、1 或 2 人。
  - 排行榜要停的分頁 = 第一筆進前 5 的紀錄的遊戲；都沒進前 5 就用第一筆的遊戲。
- 背景：用標題背景圖（和主選單一樣）加暗。上方顯示 P1、P2 這次故事上榜的紀錄摘要（例「Snail Scramble 1:12.4 #2」）。
- `update()`：
  ```
  if (nameInput.isOpen()) {                      // 輸入中
      if (nameInput.update(input, dt) != None) { Confirmed 記下名字，Skipped 留空; 換下一位; }
      return;                                    // 這一幀到此為止：P1 按 Enter 的那一幀不會讓 P2 的框吃到同一個 Enter
  }
  if (還有人沒問) { nameInput.open("P1 Bob - Story Records"); return; }   // 下一幀才開下一位
  commitRecords();                               // 全部問完（或 0 人要問）
  換到 LeaderboardScene(Back 回主選單) 並 setTab(...)
  ```
- **`commitRecords()` 是唯一寫檔的地方**：把 `entries` 裡**所有**紀錄（包含沒進前 5 的）設好所屬玩家的名字（沒問過的玩家名字空白）後 `addRecord()`；再清空 `storyResults`，避免重複寫入。沒進前 5 的也寫入，和自由模式一致（檔案每款留 20 筆）。
- `NameEntryScene` 沒有 ESC 回主選單；每位玩家的 ESC 只代表「跳過名字」，確保紀錄一定會寫入。

### 3.5 相容與邊界
- 舊存檔（5 欄）照常讀，名字空白 → 顯示角色名。新檔：有名字寫 6 欄、沒名字寫 5 欄。
- 名字可能和別人一樣：允許。
- 自由模式兩人選同角色：標題用「P1 Bob」區分（`ResultScene` 已有的 (P1)/(P2) 規則）。
- 故事模式同一位玩家贏兩關：只問一次名字，套用到兩筆紀錄。
- 故事模式三關都平手或都用過 Demo：不進 `NameEntryScene`，照舊回主選單。

## 4. 實作步驟（一個里程碑；依組員 A 授權決定是否停下試玩）
1. `SaveManager`：`name` 欄位、5/6 欄存讀、`previewRank()`、`fromResult()`；`GameResult::recordable()`。
2. `InputManager`：KEY_CHAR（忽略 repeat）、`typedText()`、`injectText()`、`BACKSPACE` 除錯鍵名；`DebugOptions`／`Game.cpp`：`TEXT=` 注入與用法說明。
3. `NameInput` 元件（含 0.6 秒輸入鎖）。
4. `ResultScene` 自由模式流程、`applyDebugOption` 的 `seconds=`／`score=` 與重跑 `recordToLeaderboard()`。
5. `GameSession::storyResults`、`StoryFlow`、`ResultScene` 故事模式與第三關畫面、`NameEntryScene`。
6. `LeaderboardScene`：顯示名字、`setTab()`。
7. 0 warning 編譯 → 截圖自驗（§5）→ 獨立子代理程式審查 → 更新 README（§5.11、§5.12）、Plan.md → commit。

## 5. 驗收方式
截圖測試請使用隔離的測試存檔目錄（可複製執行檔及 assets 到專案外，從該處啟動，確認實際使用該處 save）。每個案例重置資料，勿覆蓋玩家存檔。空榜用於必進榜案例。落榜案例先為各款準備五筆有效紀錄，前兩款各為 30、40、50、60、70 秒，第三款為 500、400、300、200、100 分。另測空榜 9999 秒仍為第 1 名、與第 5 名同成績不入榜、勝者分數較高優先。截圖只檢查記憶體名次與畫面，持久化另用隔離的可寫存檔重啟驗證。

截圖固定 dt（約 60 FPS），輸入鎖 0.6 秒 ≈ 36 幀，所以「有效輸入」的幀數要 ≥ 60，「鎖定期間」的測試用 < 30。
- [ ] `mingw32-make` 0 warning。
- [x] 自由模式：`--screenshot result 120 out.png --p1 bob --set game=crown --set seconds=1 --input "60:TEXT=LINDA:tap"`（空榜）→ 看到輸入框，框內是 `LINDA`。再加 `;70:ENTER:tap` → 輸入框關閉、「New Record! #1」閃爍，**畫面仍停在結算頁**（沒有被 Restart 重開）。
- [x] 沒進前 5：五筆基準榜下使用 `--set seconds=9999` → 不跳輸入框，照舊直接記錄、不顯示輸入框。
- [x] 輸入鎖：開框後第 1～10 幀送 `ENTER`／`ESC`（例：`--input "5:ENTER:tap;8:ESC:tap;10:TEXT=ddd:tap"`）→ 框**不會**被關掉，框內仍是空的。
- [x] 輸入過濾：注入 `Ab1 -_|,中` → 只剩 `Ab1 -_`；注入 15 個字 → 只留前 10 個。（截圖的 `argv` 是系統字碼頁，「中」進來是 ≥128 的 byte，只能測到 byte 過濾；真正的碼點 32–126 過濾靠最後一條實機測試。）
- [x] Backspace：`60:TEXT=ABC:tap;70:BACKSPACE:tap` → 剩 `AB`（一次只刪一個字）。Enter 空字串＝跳過；Esc 跳過。
- [x] 第三關（`--set game=dandori --set score=9999`）：自由模式也會跳輸入框；故事模式顯示「Enter your name after the story」小字。
- [x] 故事模式：`--screenshot nameentry` 入口（隔離空榜，假的 `storyResults`：P1 贏第 1、3 關、P2 贏第 2 關，`seconds=1`、`score=9999` 保證進前 5）→ 先問 P1、再問 P2（P1 按 Enter 後，P2 的框是下一幀才開、且同樣有輸入鎖）→ 結束後進排行榜，三個分頁都看到對應名字；分頁停在第一筆上榜的遊戲。
- [x] 故事模式沒人要輸入名字（以測試用 GameSession 注入 9999 秒、9999 秒、1 分，搭配五筆基準榜）→ 仍會寫入紀錄（名字空白）並進排行榜。三關全平手或 Demo 則由 StoryFlow 的結局出口驗證回主選單、不寫檔，不直接建立 NameEntryScene。
- [x] 故事中途從暫停選單回主選單 → 不寫任何紀錄；重新開始故事 → `storyResults` 清空。
- [x] 故事中 Restart 一關、改成另一人贏 → 只登記最後一次。
- [x] 舊格式（5 欄）的 `save/leaderboard.txt` 讀得到，顯示角色名；存檔後有名字的行是 6 欄、沒名字的行是 5 欄。
- [x] 平手、Demo 場次：不跳輸入框、不記錄。
- [x] 截圖模式不寫檔（`save/` 內容不變）。
- [x] 排行榜版面：使用隔離的測試存檔，放一筆名字「WWWWWWWWWW」（10 個 W）＋角色 Mystery 的紀錄，截 `leaderboard` 確認名字欄沒有貼到成績欄；太擠就把角色名縮小或放在名字下一行。
- [ ] 實機手動測一次真的鍵盤輸入（截圖模式無法測真實 KEY_CHAR 與按住不重複），包含：劇情連按 Enter 跳過結局後不會誤確認、自由模式結束時輸入鎖期間連按 F 不會打出 fff，鎖後新按的 F 正常輸入。

## 6. 風險與待決問題
1. **改到共用介面**（PR／commit 要標註，告知組員 B）：`SaveManager`（`LeaderboardEntry.name`、`previewRank`、`fromResult`、檔案格式）、`InputManager`（`typedText`、`injectText`、KEY_CHAR）、`DebugOptions`／`Game.cpp`（`TEXT=` 注入）、`GameSession`（`recordable()`、`storyResults`）、新共用元件 `src/ui/NameInput`。
2. **時程**：Demo 12/24，今天 12/21 晚上。預估 1 個 session 可完成；若來不及，可以只做自由模式（§3.3 第 3 點＋§3.2＋§3.1 的 SaveManager／InputManager／LeaderboardScene），故事模式之後再做。
3. 中文名字不支援（§2）——Demo 時被問到的回答：「Allegro 5 只把組好的字元用 `KEY_CHAR` 送出來，沒有 IME 組字中的事件，也沒有選字視窗，所以我們限制只收 ASCII」。
4. ~~待組員 A 決定~~ → **已決定**（組員 A 2026-12-21）：只有進前 5 名才跳輸入框；故事模式輸入完顯示排行榜。實作由 Sonnet 子代理執行，AI 審查通過即開工、一路做完。
5. **舊版 build 會洗掉新存檔**：舊版 `loadLeaderboard()` 遇到不是 5 欄的行就跳過，`writeLeaderboard()` 每次重寫整個檔案，所以用還沒 merge 本計畫的舊 build 打完一場，所有有名字的 6 欄紀錄都會消失。處理：merge 後提醒組員 B 先 `git pull` 再測；**Demo 機只用最新 build**。
6. 輸入鎖 0.6 秒的取捨：框一開要等一下才能打字，換來不會被前一個畫面的連按誤確認；框內有灰色提示，不會讓人以為當掉。

---

## 審查紀錄
<!-- 每一輪審查貼在這裡，格式見 docs/templates/review_template.md。撰寫 AI 修改後在每條意見下方回覆處理方式。 -->

### 第 1 輪審查

| 欄位 | 內容 |
|---|---|
| 審查者 | Claude 獨立子代理（Opus 5.5） |
| 日期 | 2026-12-21 |
| 判定 | 需修改 |

#### 檢查清單
- [x] 規則：只用 Allegro + C++、有 OOP、無抄襲／模板相似風險（`NameInput` 是自寫元件，用的是 Allegro 的 `KEY_CHAR`，沒有引入第三方函式庫）
- [x] 與 proposal 一致（只加強 §6「本地排行榜」，沒有刪減，也沒有偏離太多）
- [x] 時程可行、沒有過度設計（§6-2 有「只做自由模式」的退路；意見 5 可以再簡化）
- [x] 檔案放在正確資料夾、命名符合 `AGENTS.md`（`src/ui/NameInput`：兩個場景共用；`src/scenes/NameEntryScene`）
- [x] 不會破壞對方負責的模組；共用介面變更已說明（§6-1 列了 SaveManager／InputManager／GameSession／NameInput；但 `DebugOptions.h`、`Game.cpp`、`LeaderboardScene.h` 沒列到，見意見 6、7）
- [ ] 組員能在 Demo 時解釋（Backspace 有兩個輸入來源，`PendingRecord` 又分兩處寫入，不好解釋，見意見 2、5）
- [ ] 驗收方式具體可檢查（截圖指令的前提和現有程式不符，見意見 7）

#### 意見
1. 🔴 **輸入框一打開就會吃到「上一個畫面留下的按鍵」**。我對照了程式碼：故事劇情 `StoryScene` 用 `menuConfirm()`（F、逗號、Enter、Space）翻頁，用 ESC 跳過（`StoryScene.cpp:355/381`）。玩家常會連按這幾個鍵跳過結局。淡入結束（`SceneManager` 0.3 秒）後，連按的 Enter 會直接把名字確認成空字串，也就是 Skip；ESC 也是 Skip；F 會打出 `fff`。自由模式也一樣：小遊戲結束的瞬間，玩家常常還按著 D 或狂按 F 攻擊，而 `KEY_CHAR` 按住會自動重複，框裡會出現 `dddddd`。建議改法（規則越單純越好，寫進 §3.2）：
   - `NameInput::open()` 之後有 **0.6 秒輸入鎖**：這段時間 `update()` 不處理任何字元、Enter、Esc，框裡顯示灰色提示。
   - 可印字元**忽略 `event.keyboard.repeat == true` 的 KEY_CHAR**。名字最多 10 個字，不需要按住連打，也能擋掉「按住 D」的連發。這樣 §3.5「按住字母會連續輸入」那句也要刪掉。
   - 驗收補一條：`--input` 在開框後第 1～10 幀送 ENTER 或 ESC，確認框**不會**被關掉。
   - **回覆**（撰寫 AI 填）：已修改：§3.2 加 `open()` 後 0.6 秒輸入鎖（不處理字元／Backspace／Enter／Esc，顯示灰色提示）；§3.1 `InputManager` 忽略 `repeat` 的 KEY_CHAR，§3.2 與 §3.5 不再有「按住字母連續輸入」；§5 加「開框後第 1～10 幀送 ENTER／ESC 框不會被關掉」，實機測試也補了「劇情連按 Enter 跳過」「狂按 F」。

2. 🔴 **按一次 Backspace 會刪兩個字**。照 §3.1 的設計，按下 Backspace 的第一下會同時產生兩個事件：`KEY_DOWN`（讓 `wasKeyPressed(ALLEGRO_KEY_BACKSPACE)` 成立）和一個 `unichar == 8` 的 `KEY_CHAR`（讓 `backspaceCount()` +1）。`NameInput` 兩個都看的話，一次就刪兩個字。另外 `injectKey()` 只會改 `keyPressed`、不會加 `typedBackspaces`，現有的 `debugKeyCode()` 也沒有 `BACKSPACE` 這個名稱，所以 §5「Backspace 刪字」用截圖測不了。建議：**拿掉 `typedBackspaces` 和 `backspaceCount()`**，Backspace 只看 `wasKeyPressed(ALLEGRO_KEY_BACKSPACE)`（一次刪一個字，不支援按住連刪，名字只有 10 個字夠用）；`debugKeyCode()` 加上 `"BACKSPACE"`。這樣介面少一個函式，Demo 時也好解釋。
   - **回覆**（撰寫 AI 填）：已修改：拿掉 `typedBackspaces`／`backspaceCount()`，Backspace 只看 `wasKeyPressed(ALLEGRO_KEY_BACKSPACE)`（一次刪一字、不支援按住連刪）；`debugKeyCode()` 加 `"BACKSPACE"`；§5 加 Backspace 截圖測試（`TEXT=ABC` 後 BACKSPACE → `AB`）。

3. 🔴 **輸入框關掉的那一幀，Enter 會漏給按鈕選單**。`ResultScene::update()` 在框開著時會跳過 `menu.update()`。但如果 `NameInput::update()` 回傳 `Confirmed` 之後同一幀繼續往下走，`ALLEGRO_KEY_ENTER` 這一幀仍然是 `keyPressed`，會讓 `menuConfirm()` 成立。自由模式游標預設停在 **Restart**，結果是「輸入完名字按 Enter → 立刻重開一場」。Skip 的時候 ESC 也有一樣的問題。請在 §3.2／§3.3 明寫：**`update()` 只要框開著，或在這一幀剛關掉，就 `return`，選單下一幀才處理**。`NameEntryScene` 依序問 P1、P2 時也一樣：P1 按 Enter 的那一幀不能接著開 P2 的框、讓 P2 的框吃到同一個 Enter（意見 1 的 0.6 秒鎖可以順便擋掉）。驗收「輸入框開著時按 F／Enter 不會觸發 Restart」要改成「**按 Enter 關框之後**，畫面仍停在結算頁」。
   - **回覆**（撰寫 AI 填）：已修改：§3.2 規定回傳 `Confirmed`／`Skipped` 的那一幀呼叫端必須 return；§3.3 `ResultScene::update()` 開頭「框開著或這一幀剛關掉就 return」，選單下一幀才處理；§3.4 `NameEntryScene` 同一套寫法，P1 確認那一幀不開 P2 的框（下一幀才開，且 P2 的框也有輸入鎖）；§5 驗收改成「按 Enter 關框後畫面仍停在結算頁」。

4. 🟡 **故事模式「沒人進前 5」時，紀錄會整筆漏掉**。§3.1 `StoryFlow` 寫「有任何 storyRecords 會進前 5 → `NameEntryScene`，否則照舊回主選單」，但 §3.4 說沒進前 5 的 valid 紀錄「也寫入，和自由模式一致」。照現在的寫法，三關都沒進前 5 時，三筆都不會寫。建議：只要有任何 valid 紀錄就進 `NameEntryScene`。這個畫面要輸入名字的玩家是 0 人時，直接寫入（名字空白）再回主選單或進排行榜。「寫入全部故事紀錄」只放在一個函式裡，例如 `NameEntryScene::commitRecords()`。
   - **回覆**（撰寫 AI 填）：已修改：§3.1 `StoryFlow` 改成只要 `storyResults` 有任何 `recordable()` 就進 `NameEntryScene`；§3.4 要輸入的人數是 0 時走同一條路徑（`askList` 為空）直接寫入再進排行榜；寫檔集中在 `NameEntryScene::commitRecords()`；§5 加「沒人進前 5 仍會寫入」。

5. 🟡 **故事紀錄可以更簡單：不要新 struct，也不要在 `ResultScene` 寫入**。`GameSession.lastResult`（`GameResult`）已經有 game、outcome、p1Char/p2Char、elapsedSeconds、score、demoUsed，`StoryFlow::next()` 也已經在同一個地方用「以最後一次為準」記 `storyOutcomes`（`StoryFlow.cpp:51-58`）。建議 `GameSession` 加 `GameResult storyResults[3]`，在 `StoryFlow::next()` 裡 `storyOutcomes[stage] = ...` 的下一行一起存，`start()` 一起清空。好處：
   - 不需要 `PendingRecord`，也不用解釋循環 include。
   - Restart、中途離開、按 Main Menu 放棄，全部自動得到正確結果（只有按 Next Stage 才會記），和劇情分支完全同一套規則，Demo 只要講一次。
   - `ResultScene` 故事分支只剩「顯示 `previewRank` 的 New Record 和提示小字」，不用寫任何狀態。
   - 平手或 Demo 場次在最後組 entry 時才過濾（`isVersus && !demoUsed`），不必另外設 `valid = false`。
   - **回覆**（撰寫 AI 填）：已修改：移除 `PendingRecord`；`GameSession` 加 `GameResult storyResults[3]`，`StoryFlow::next()` 在 `storyOutcomes[stage] = …` 下一行一起存、`start()` 清空；`ResultScene` 故事分支只顯示 `previewRank` 的 New Record＋提示小字、不存狀態。平手／Demo 的過濾做成 `GameResult::recordable()` 一處，並加 `LeaderboardEntry::fromResult()` 讓兩個場景共用組 entry 的程式。

6. 🟡 **介面細節和現有程式不符，影響的檔案沒列全**：
   - `LeaderboardScene` 建構子只有 `(Game&, bool backToLobby)`，`tab` 是 private，只有 `applyDebugOption("tab")` 能改。§3.4「分頁預設停在第一筆上榜的遊戲」需要在 `.h` 加 `void setTab(GameId)`（或建構子多一個參數），§3.1 表格要列 `LeaderboardScene.h`。
   - `ResultScene::draw()` 遇到 `result.supply`（第三關）會在畫完 `drawSupplyResult()` 和選單後**提早 return**，現在第三關本來就不顯示「New Record!」。輸入框（和故事模式的提示小字）在 supply 分支也要畫，計畫要寫明。
   - 第三關 `result.score = max(scores[0], scores[1])`（`SupplyGame.cpp:667`），等於勝方分數，§3.3 用 `result.score` 是對的，在這裡確認一下就好，不用改。
   - **回覆**（撰寫 AI 填）：已修改：§3.1 列入 `LeaderboardScene.h` 並加 `setTab(GameId)`；§3.3 第 5 點寫明第三關 `draw()` 提早 return 前要畫輸入框與故事提示（New Record 文字第三關維持不顯示）；已對照 `SupplyGame.cpp:667`，`result.score = max(scores[0], scores[1])` 就是勝方分數，不用改。

7. 🟡 **截圖驗收的前提不成立**：
   - (a)「空排行榜 → 一定進前 5」不對：截圖模式的 `SaveManager(readOnly)` 會**照常讀** `save/leaderboard.txt`，只是不寫檔。`result` 入口的範例用時是 102.4 秒（`SceneFactory.cpp`），開發者的存檔有 5 筆更快的搶蝸牛殼紀錄時，框就不會出現，測試結果取決於本機存檔。建議 `ResultScene::applyDebugOption` 加 `seconds=`（例如 `--set seconds=1`），保證會進前 5；「沒進前 5」那條用 `--set seconds=9999`。
   - (b) 現在的 `applyDebugOption`（改 game/outcome）只會把 `recordRank` 設成 -1，不會重新判斷。計畫要寫明：套用除錯選項後，**關掉輸入框並重跑 `recordToLeaderboard()`**。readOnly 模式不寫檔，所以安全。
   - (c) `TEXT=` 注入要改的不只 InputManager：`DebugOptions::InputEvent` 只有 `keycode/down`，要加 `std::string text`；`parseInput()` 用 `:`、`;` 切欄位，文字裡不能有這兩個字元（驗收字串 `Ab1 -_|,中` 沒問題，但要在用法說明寫出來）；`Game.cpp` 的 `injectReplayFrame()` 要呼叫 `injectText()`；`printUsage()` 要更新。§3.1 表格要補 `DebugOptions.h/.cpp`、`Game.cpp`。
   - (d) Windows 的 `argv` 是系統字碼頁（例如 Big5），`中` 進來是兩個 ≥128 的 byte，只能測到「byte 過濾」。真正的 `KEY_CHAR` 給的是 Unicode 碼點，過濾規則要寫成「碼點 32–126 才收」，並保留 §5 最後一條實機測試。
   - **回覆**（撰寫 AI 填）：已修改：(a)(b) §3.3 第 6 點：`ResultScene::applyDebugOption` 加 `seconds=`（另加 `score=` 供第三關測試），任何會改結果的選項套用後關框、`recordRank = -1`、重跑 `recordToLeaderboard()`，驗收指令改用 `--set seconds=1`／`9999`；(c) §3.1 補 `DebugOptions.h/.cpp`（`InputEvent.text`、`parseInput` 支援 `TEXT=`、文字不可含 `:` `;`、`printUsage()` 更新）與 `Game.cpp`（`injectReplayFrame` 呼叫 `injectText`）；(d) 過濾規則寫成「碼點 32–126 才收」，§5 註明截圖只測得到 byte 過濾，保留實機測試。

8. 🟡 **舊版程式會把新存檔洗掉**。舊版 `loadLeaderboard()` 遇到 `parts.size() != 5` 就跳過整行，而 `writeLeaderboard()` 每次都**重寫整個檔案**。所以只要有人在同一台電腦（例如 Demo 機）用還沒 merge 本計畫的舊 build 打完一場，所有有名字的 6 欄紀錄都會消失。§6 風險請補一句：merge 後提醒組員 B 先 `git pull` 再測；Demo 機只用最新 build。另外提醒實作：`std::getline` 會丟掉結尾的空欄位，名字空白時寫出的 `…|日期|` 讀回來只有 5 欄。照計畫「5 或 6 欄都接受」不會出錯，但最好在註解寫明，或名字空白時乾脆不寫最後的 `|`。
   - **回覆**（撰寫 AI 填）：已修改：§6-5 補風險「舊版 build 會洗掉 6 欄紀錄 → merge 後提醒組員 B 先 `git pull`，Demo 機只用最新 build」；§3.1 `SaveManager` 規定名字空白時不寫最後的 `|`，並要求註解說明 `std::getline` 會丟結尾空欄位；讀檔仍 5／6 欄都接受。

9. 🟡 **兩個待決問題請在核准前定案**（§6-4）。推薦照計畫的建議：「只有進前 5 才跳框」「故事輸入完後顯示排行榜」。定案後把 §6-4 改成「已決定」，實作時才不會停下來等人回答。
   - **回覆**（撰寫 AI 填）：已修改：§6-4 已改成「已決定」（只有進前 5 才跳框；故事輸入完顯示排行榜），§3.3、§3.4 照此寫。

10. 🟢 `addRecord()` 直接呼叫 `previewRank()` 算名次（再 `push_back` 加寫檔），這樣「同分時舊紀錄排前面」的規則只有一份，不會兩邊不一致。
    - **回覆**（撰寫 AI 填）：已修改：§3.1 `SaveManager`：`addRecord()` 內部直接呼叫 `previewRank()` 取得名次，同分規則只有一份。

11. 🟢 排行榜名字欄的空間：`COL_NAME`（x=350）到 `COL_VALUE`（x=780，靠右對齊的成績）大約 330px。`manaspace` 是等寬字型，名字 10 個字（28px）加上小一號的角色名有可能貼到成績欄。請截一張「10 個 W ＋ Mystery」的圖確認，太擠就把角色名縮小，或改成放在名字下一行。
    - **回覆**（撰寫 AI 填）：已修改：§5 加「10 個 W ＋ Mystery」的排行榜截圖驗收（先備份 `save/leaderboard.txt`），§3.1 `LeaderboardScene` 註明太擠就角色名縮小或放下一行。

12. 🟢 Demo 被問「為什麼不支援中文名字」時，比較好的說法是：「Allegro 5 只把組好的字元用 `KEY_CHAR` 送出來，沒有 IME 組字中的事件，也沒有選字視窗，所以我們限制只收 ASCII」。這比只說「會不穩」具體。§6-3 可以改成這句。
    - **回覆**（撰寫 AI 填）：已修改：§2 與 §6-3 都改成「Allegro 5 只用 `KEY_CHAR` 送出組好的字元，沒有 IME 組字中事件與選字視窗，所以限制 ASCII」。

### 第 2 輪審查

| 欄位 | 內容 |
|---|---|
| 審查者 | Codex（獨立於原計畫撰寫者，對照 main 的 a3ca066） |
| 日期 | 2026-12-21 |
| 判定 | 需修改 |

#### 檢查清單
- [x] 規則符合 Allegro 5、C++17、OOP，無額外依賴。
- [x] 與 proposal §6 三款分榜、排名方向與 Demo 排除一致。
- [x] 時程可行，可共用 NameInput 與既有排名比較。
- [x] 檔案位置及命名符合 AGENTS.md。
- [x] 已列出共用介面，第三關直接使用既有勝方分數。
- [x] 已確認第 1 輪的輸入鎖、單次刪字、選單隔離、故事結果暫存和單次提交設計。
- [ ] 驗收資料與截圖流程仍有下列問題。

#### 意見
1. 🔴 名次取決於同款的現有成績。SaveManager.cpp 的 addRecord 從 0 起算，空榜 9999 秒仍是第一名。只給秒數不能保證落榜，測試不能依賴個人存檔。
   - **回覆**：已修改 §5，指定隔離空榜、五筆基準榜、同分、無人上榜及全無有效紀錄的入口，區分畫面與磁碟驗收。
2. 🔴 SaveManager.cpp 的 records.push_back 在 readOnly 判斷之前。ResultScene 建構時先登記，再逐項重算，會留下中間結果，甚至把範例的搶殼紀錄帶到其他分榜。Game.cpp 已在首幀前套完所有 --set。
   - **回覆**：已修改 §3.3。截圖首次更新才判斷一次，正常流程維持建構時判斷。保留 readOnly 下的記憶體更新，讓故事登記後能看到排行榜。
3. 🟡 ResultScene::update 在輸入框分支直接 return 會凍結勝方動畫。Esc 跳過時也要避免沿用輸入中的字。
   - **回覆**：已修改 §3.3，先更新動畫再隔離選單，Skipped 明確寫空名。故事登記同樣只在 Confirmed 時採用輸入文字。

### 第 3 輪審查

| 欄位 | 內容 |
|---|---|
| 審查者 | Codex 獨立子代理 |
| 日期 | 2026-12-21 |
| 判定 | 通過 |

#### 檢查清單
- [x] 僅使用 Allegro 5 與 C++，符合 OOP 與原創要求。
- [x] 與 proposal §6 的分榜、排序及 Demo 排除規則一致。
- [x] 共用輸入框與排名邏輯，範圍及時程可行。
- [x] 檔案位置及命名符合 AGENTS.md。
- [x] 共用介面及組員 A 負責模組的變更已列明。
- [x] 輸入鎖、排名預判、故事紀錄提交流程可在 Demo 解釋。
- [x] 隔離存檔、排名邊界、截圖及實機鍵盤驗收方式具體。

#### 意見
1. 🟢 已核對 SaveManager.cpp 第 121–131 行及 Game.cpp 第 241–251 行。§3.3 在截圖首幀套用所有選項後只判斷一次，可避免中間結果污染記憶體排名。§5 的空榜與五筆基準榜可分別驗證入榜、落榜及同分。
2. 🟢 已核對 ResultScene.cpp 第 143–150 行。先更新動畫再隔離選單輸入，並在跳過時明確清空姓名，已處理第二輪剩餘問題。

本輪僅審查計畫，未執行功能驗收。

## 程式審查紀錄

### 第 1 輪程式審查

| 欄位 | 內容 |
|---|---|
| 審查者 | Codex 獨立子代理 code015 |
| 日期 | 2026-12-21 |
| 判定 | 通過 |

#### 檢查清單

- [x] 符合 Allegro 5、C++、OOP 與檔案命名規則。
- [x] 排行榜功能與計畫 015 一致，共用介面變更在授權範圍內。
- [x] 設計簡潔，組員可解釋輸入鎖、排名與故事結算流程。
- [x] 驗收條件具體可檢查。

#### 意見

1. 🟢 未發現阻擋合併的程式問題。已核對同分排序、五欄與六欄存檔、跳過姓名、同幀按鍵隔離、故事重玩與結局登記、截圖首幀判斷。
   - **回覆** 已確認。本輪獨立審查為靜態審查，以下測試由實作者執行。

### 2026-12-21 實作驗收

- macOS Allegro 5.2.11，使用 `make -B -j8` 完整重編，0 警告。再次執行 `make -j8` 確認已更新。
- 在專案外複製遊戲與素材，使用隔離空榜和五筆基準榜。實機截圖確認自由模式確認後仍停在結算、第三關提示、兩位玩家依序輸入、三分頁姓名、最寬姓名與舊紀錄。截圖模式未改寫測試存檔。
- 專案外 C++ 測試連結遊戲物件，以模擬事件及注入勝負驗證重玩、暫停退出、重新開始、跳過結局、全平手、Demo、全落榜、同分與名字套用。實際寫入隔離存檔，重新建立 SaveManager 讀回五欄及六欄紀錄。KEY_CHAR 測試涵蓋重複事件與非 ASCII 碼點。
- 未在 Windows 執行 mingw32-make。請組員 A 以實體鍵盤測 F、Backspace、Esc、長按及連按 Enter 跳過劇情，並實際玩完故事三關。兩位組員及 Demo 機都須更新，舊版重寫排行榜會丟失六欄紀錄。
