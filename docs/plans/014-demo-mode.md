# 014 — Demo 模式：按 0 切換，招式無冷卻、無限使用

| 欄位 | 內容 |
|---|---|
| 狀態 | 完成（程式審查通過） |
| 負責組員 | 組員 A |
| 撰寫 AI | Claude（Opus 5.5） |
| 建立日期 | 2026-12-21 |
| 核准日期 | 2026-12-21（組員 A：「先做014」） |
| 對應 proposal 章節 | 無（Demo 輔助功能，不影響正式玩法；見 §6-1） |

**來源**：組員 A 2026-12-21：「前兩個遊戲按一次 0 可以切換到 DEMO 模式，沒有冷卻，所有招式無限使用」。
目的：12/24 Demo 時可以連續展示每個角色的技能與大招，不用等冷卻或集能量。

## 1. 目標
- 在**搶蝸牛殼**與**對打**遊戲進行中，按一次鍵盤 **0**：切換 Demo 模式（開 ↔ 關）。
- Demo 模式開啟時：
  - 搶蝸牛殼：加速（F／,）、大招（G／.）、嘲諷（H／/）都沒有冷卻，可以連按。
  - 對打：重攻擊／大招（需要 100 能量）永遠是滿能量、沒有冷卻；角色技能沒有冷卻。
  - 畫面**底部中間**顯示「DEMO MODE」小標籤（上方中間是計時器，不能壓到），讓觀眾知道現在是展示模式。
  - 這一場**只要開過** Demo 模式，勝負就**不寫進排行榜**（避免 Demo 紀錄污染排行榜）。
- 再按一次 0 → 回到正常模式：冷卻從 0 開始正常運作；對打兩位玩家的能量**歸零**，要重新累積。

## 2. 範圍
- **要做**：上面列的功能，只在搶蝸牛殼、對打兩款遊戲。
- **不做**：
  - 第三關（物資爭奪戰，組員 B）不加 Demo 模式，不改 `src/games/supply_game/`。
  - 不改任何招式的傷害、範圍、持續時間；只拿掉「冷卻」和「能量門檻」。
  - 不做無敵、不做秒殺、不改計時器。
  - 暫停選單不加開關（按 0 就好，Demo 當下最快）。
  - Demo 模式下木牆、Roachy 大招可以連續暈眩對手（定身連段），屬於展示用的副作用，不處理。

## 3. 設計

| 檔案 | 類別 | 修改內容 |
|---|---|---|
| `src/core/GameSession.h` ★ | `GameSession`、`GameResult` | `GameSession` 新增 `bool demoMode = false;`：存在 session 裡，Restart、換到另一款遊戲時仍保持（Demo 時不用每場重按）。`GameResult` 新增 `bool demoUsed = false;`：這一場有沒有開過 Demo |
| `src/core/MiniGame.h/.cpp` ★ | `MiniGame` | 見下方「MiniGame 的做法」 |
| `src/entities/Skill.h/.cpp` ★ | `Skill` | 新增公開函式 `void resetCooldown()`（呼叫 `cooldown.reset()`） |
| `src/core/InputManager.h` ★（只改註解） | `InputManager` | 只改 `wasKeyPressed()` 的註解（原本寫「僅除錯用」，現在 Demo 開關也用它） |
| `src/games/crown/CrownGame.*` | `CrownGame` | `supportsDemoMode()` 回傳 true；`updatePlaying()` 在 `player.update(dt)` **之後**，若 `isDemoMode()` 對兩位玩家呼叫 `clearCooldownsForDemo()`；`--set demo=1` |
| `src/games/crown/CrownPlayer.*` | `CrownPlayer` | 新增 `clearCooldownsForDemo()`：技能欄 0～2 **非 null 的**呼叫 `resetCooldown()`、`tauntCooldown = 0` |
| `src/games/crown/RoachPullSkill.h/.cpp` | `RoachPullSkill` | 覆寫 `canActivate()`：`return Skill::canActivate() && state == State::Idle;`（見 §6-3） |
| `src/games/fighting/FightingGame.*` | `FightingGame` | `supportsDemoMode()` 回傳 true；在 **`updateWorld()` 函式的最後**，若 `isDemoMode()` 呼叫 `refillForDemo()`（Intro、Fighting、RoundOver 都會經過這裡；大招演出期間不會呼叫 `updateWorld()`，自然跳過）；覆寫 `onDemoModeChanged(false)` 把兩位玩家能量歸零。**兩處都先檢查 `players[0] && players[1]`**：選地圖狀態（`MapSelect`）時角色還沒建立，而 0 鍵在選地圖畫面也會觸發切換；`--set demo=1` |
| `src/games/fighting/PlatformCharacter.*` | `PlatformCharacter` | 新增 `refillForDemo()`：能量補滿（`MAX_ENERGY`）、`heavyCooldown = 0`、`mySkill` 非 null 時 `resetCooldown()`；新增 `clearEnergyForDemoEnd()`：能量歸零 |
| `src/scenes/ResultScene.cpp` | `ResultScene` | `recordToLeaderboard()`：`result.demoUsed` 為 true 時不記錄 |

**MiniGame 的做法**：
- `virtual bool supportsDemoMode() const { return false; }`：子類別覆寫成 true 才有 Demo 模式（多型）。第三關預設 false，按 0 完全沒反應（不改 session、不播音效）。
- `virtual void onDemoModeChanged(bool on) {}`：切換的那一刻通知子類別（對打用它在關閉時把能量歸零）。
- 按鍵偵測位置：`MiniGame::update()` 裡「開場說明開著就 return」那段**之後**、`updateGame(dt)` **之前**。查看模式的說明、ESC、暫停中都會更早 return，所以不會誤觸。條件：`supportsDemoMode()` 為 true，且按了 `ALLEGRO_KEY_0` 或 `ALLEGRO_KEY_PAD_0`。
- `bool isDemoMode() const`：`supportsDemoMode() && game.session().demoMode`（`Scene` 沒有 `session()`，要經過 `game`）。
- `bool demoUsedThisMatch`：在 `MiniGame::update()` 處理完 0 鍵切換之後、`updateGame(dt)` 之前，寫 `if (isDemoMode()) demoUsedThisMatch = true;`；`finish(const GameResult&)` 收的是 const 參考，所以寫成先 `game.session().lastResult = result;` 再 `game.session().lastResult.demoUsed = demoUsedThisMatch;`。`supportsDemoMode()`、`onDemoModeChanged()`、`isDemoMode()` 放 `MiniGame` 的 protected，`demoUsedThisMatch` 放 private。這樣中途關掉 Demo 也會被記住。
- `draw()`：在 `drawGame()` 之後、開場說明與暫停選單之前，若 `isDemoMode()` 在畫面底部中間（y ≈ 680）畫「DEMO MODE」標籤，不會蓋住暫停選單，也不會壓到上方計時器。

- **為什麼用「每幀清冷卻」而不是在每個技能裡判斷**：技能類別（`BoostSkill`、`WoodWallSkill`、`BookThrowSkill`…）有 8 個以上，各自決定何時開始冷卻。Demo 模式在遊戲層每幀把冷卻歸零，技能程式幾乎不用改（只有 Roachy 要補一個「使用中不能再發動」的判斷，見 §6-3），也不會漏掉某一個技能。Demo 時可以這樣解釋：Demo 模式是「外掛在遊戲迴圈上」的一層，不碰角色本身的邏輯。
- **清冷卻的時機**：放在玩家更新**之後**。如果放在開頭，玩家同一幀發動技能、開始冷卻後，畫面會畫出 1 幀滿冷卻的圖示，圖示會閃一下。
- **為什麼放在 `MiniGame`**：按鍵偵測、標籤繪製、「暫停時不能切換」、排行榜旗標只寫一次；子類別只要覆寫 `supportsDemoMode()`。
- 按鍵：`InputManager::wasKeyPressed(ALLEGRO_KEY_0)`（主鍵盤）和 `ALLEGRO_KEY_PAD_0`（數字鍵盤）。已查證全專案沒有其他地方用到這兩個鍵。
- HUD：搶蝸牛殼 `CooldownIcon` 會一直顯示可用；對打能量條在「可放大招」時本來就會白色閃爍，Demo 期間會一直閃，等於提示「大招可用」，可以接受。
- 對打已查證不用改的部分：大招演出由 `ultimateStartedThisFrame() && isInHeavyStartup()` 觸發，跟能量數值無關；出招中 `isActing()` 會擋住重複出招，4 個技能不會疊在一起；每回合重建角色後，下一幀能量就補滿。
- 截圖除錯：新增 `--set demo=1`（`CrownGame`、`FightingGame` 的 `applyDebugOption` 各加一行設定 `game.session().demoMode = true`）。注意：對打的 `applyDebugOption` 遇到 guide、map 以外的 key 會直接開局（跳過選地圖），不影響驗收。

## 4. 實作步驟
1. `Skill::resetCooldown()`、`GameSession::demoMode`、`GameResult::demoUsed`。
2. `MiniGame`：`supportsDemoMode()`、`onDemoModeChanged()`、0 鍵切換、`isDemoMode()`、`demoUsedThisMatch`、DEMO MODE 標籤。
3. `RoachPullSkill::canActivate()`；`CrownPlayer::clearCooldownsForDemo()` + `CrownGame` 呼叫與 `--set demo=1`。
4. `PlatformCharacter::refillForDemo()`、`clearEnergyForDemoEnd()` + `FightingGame` 呼叫與 `--set demo=1`。
5. `ResultScene` 看 `result.demoUsed`，不記錄排行榜。
6. 編譯 0 warning → 截圖驗證 → 獨立子代理程式審查 → commit。
- 實作放在計畫 013 的分支 `plan/013-demo-polish` 上一起 PR（改動小，約 60 行），commit 訊息分開寫 `feat: 計畫 014 Demo 模式`。

## 5. 驗收方式
- [ ] `mingw32-make` 0 warning。
- [ ] 搶蝸牛殼：按 0 → 底部出現「DEMO MODE」；連按 F 加速可以連續發動（冷卻圖示一直是亮的）；木牆可以放、收、再放；再按 0 → 標籤消失，加速用完要等 6 秒冷卻。
- [ ] Roachy：Demo 模式下吸附途中再按大招不會發動，對手被吸完照常恢復行動。
- [ ] 對打：選地圖畫面按 0 開啟不會當機；Demo 開著進對打、在選地圖畫面按 0 **關掉**也不會當機，開局後能量是 0；開局後能量條一直是滿的，重攻擊／大招可以連續發動；技能（H／/）沒有冷卻；再按 0 → 兩位玩家能量歸零，要重新累積。
- [ ] 暫停選單開著、開場按鍵說明開著時按 0 不會切換。
- [ ] 第三關按 0 沒有任何反應、沒有標籤。
- [ ] Demo 模式下打完一場：結算不顯示「New Record!」，排行榜沒有新增這筆；中途開過 Demo、結束前關掉，也不記錄。
- [ ] Restart 後 Demo 模式仍然開著；換到另一款遊戲也仍然開著。
- [ ] 截圖（`--set countdown=0` 跳過倒數）：
  - `--screenshot crown 60 out.png --set countdown=0 --input "10:0:tap;20:P1_A1:tap"`：用真實的 0 鍵切換，第 60 幀加速圖示是亮的（可用）；同一個指令拿掉 `10:0:tap`，第 60 幀加速圖示在冷卻，用來對照。
  - 搶蝸牛殼是左右分割畫面，順便確認底部「DEMO MODE」標籤蓋在中間分隔線上是否好看。
  - `--screenshot fighting 200 out.png --set demo=1`：能量條是滿的。

## 6. 風險與待決問題
1. **proposal**：Demo 模式是展示用的輔助功能，不改任何承諾的玩法，所以不改 proposal。若助教問起，說明是「展示用開關，正式玩法照 proposal」。
2. **共用介面（★）**：`GameSession.h`（加一個欄位）、`MiniGame`（加虛擬函式）、`Skill`（加 `resetCooldown()`）。都是新增、不改既有簽名，組員 B 的第三關不受影響（`supportsDemoMode()` 預設 false）。PR 描述要標註並告知隊友。
3. **使用中重按**（逐一查證，第 1 輪 🔴1）：Demo 每幀清冷卻後，技能「使用中」也能再按。
   - 木牆：再按＝提早收回，OK。
   - Bob 隱形：使用中再按＝瞬移，最多 2 次，OK。
   - Mystery 衝刺：衝刺／回程中 `activate()` 回傳 false，OK。
   - 加速：同來源的效果只延長時間，OK。
   - **Roachy 吸人：原本沒有保護**。吸附中再按會把狀態重設成蓄力，卻沒放開對手，對手會永久不能動。所以覆寫 `canActivate()`，只有閒置時才能發動。正常模式下按下就開始 10 秒冷卻，本來就不會在使用中重按，所以這個修改不影響正常玩法。

---

## 審查紀錄
<!-- 每一輪審查貼在這裡，格式見 docs/templates/review_template.md。撰寫 AI 修改後在每條意見下方回覆處理方式。 -->

### 第 1 輪審查

| 欄位 | 內容 |
|---|---|
| 審查者 | Claude 獨立子代理（Opus 5.5） |
| 日期 | 2026-12-21 |
| 判定 | 需修改 |

| # | 等級 | 意見摘要 | 處理方式 |
|---|---|---|---|
| 1 | 🔴 | Roachy 吸附中重按會讓對手永久不能動；§6-3「canActivate 會擋」的說法不成立 | `RoachPullSkill` 覆寫 `canActivate()`；§3 表格、§6-3 改成逐一分析；驗收加一條 |
| 2 | 🔴 | 對打選地圖時 `players` 還沒建立，開頭補能量會 crash | 改在 `updateWorld()` 之後、`MapSelect` return 之後，另加 null 檢查 |
| 3 | 🟡 | 截圖驗收沒跳過倒數、木牆重按不需要 Demo 也會成功 | 加 `countdown=0`、改測加速連按、用真實 0 鍵 |
| 4 | 🟡 | 關掉 Demo 後能量仍是滿的 | 新增 `onDemoModeChanged()`，對打關閉時能量歸零 |
| 5 | 🟡 | 中途關掉 Demo 可以繞過排行榜 | `MiniGame` 記 `demoUsedThisMatch` → `GameResult::demoUsed` |
| 6 | 🟡 | 標籤會壓到上方計時器 | 改放底部中間，畫在暫停選單之前 |
| 7 | 🟡 | 0 鍵要先檢查 `supportsDemoMode()`；偵測位置要寫明 | 已寫明條件與位置 |
| 8 | 🟢 | 開頭清冷卻會閃 1 幀 | 改在玩家更新之後清 |
| 9 | 🟢 | 技能欄 null 檢查 | 已寫明 |
| 10 | 🟢 | `wasKeyPressed` 註解；對打 `--set` 會跳過選地圖 | 改註解；計畫註明 |
| 11 | 🟢 | 對打能量補滿的副作用已查證沒問題 | 寫進 §3 當解說依據 |

### 第 2 輪審查

| 欄位 | 內容 |
|---|---|
| 審查者 | Claude 獨立子代理（Opus 5.5，與第 1 輪不同） |
| 日期 | 2026-12-21 |
| 判定 | 需修改 |

- 第 1 輪 11 條都已改到並查證正確。

| # | 等級 | 意見摘要 | 處理方式 |
|---|---|---|---|
| 1 | 🔴 | 選地圖畫面「關掉」Demo，`onDemoModeChanged(false)` 會解參考 null 的 `players` | 兩處都先檢查 `players[0] && players[1]`；驗收補一條 |
| 2 | 🟡 | 補能量位置不明確 | 寫死在 `updateWorld()` 函式最後 |
| 3 | 🟡 | `demoUsedThisMatch` 設定位置不明確 | 寫明在 0 鍵切換之後、`updateGame()` 之前 |
| 4 | 🟢 | 截圖驗收看不出第二次加速 | 改看加速圖示亮／冷卻，並附對照指令 |
| 5 | 🟢 | `session()` 要寫成 `game.session()` | 已改 |
| 6 | 🟢 | `InputManager.h` 也是共用標頭 | 標 ★（只改註解） |
| 7 | 🟢 | 分割畫面底部標籤蓋分隔線 | 驗收時截圖確認 |

### 第 3 輪審查
| 欄位 | 內容 |
|---|---|
| 審查者 | Claude 獨立子代理（Opus 5.5，與第 1、2 輪不同） |
| 日期 | 2026-12-21 |
| 判定 | **通過** |

- 前兩輪的 🔴（Roachy 拉扯中重按卡死、選地圖時 players 是 null）都已正確修改，和程式碼對照過。
- 🟢1 §3 截圖除錯寫成 `session()` → 已改成 `game.session()`。
- 🟢2 `finish()` 收 const 參考，不能直接改 `result` → 已在 §3 寫清楚改 `lastResult`。
- 🟢3 存取層級 → 已補：三個虛擬函式 protected、`demoUsedThisMatch` private。
- 🟢4 選地圖時開過 Demo 就不記排行榜：保守做法，接受。
- 🟢5 大招滿版演出時 DEMO MODE 標籤會蓋在上面：展示用可接受，實作時截圖確認。
- 🟢6 Student 丟書在 Demo 下可連發：預期的展示效果，不處理。

## 實作紀錄
- commit：`feat: 計畫 014 Demo 模式`（分支 `plan/013-demo-polish`），照 §3 表格實作，沒有超出範圍。
- 截圖驗證：
  - 搶蝸牛殼：用真實 0 鍵開啟後，加速連按兩次，第 60 幀圖示仍亮著；對照組（沒按 0）顯示冷卻 6 秒。底部 DEMO MODE 標籤蓋在分割線上，看起來可以接受。
  - 對打：`--set demo=1` 能量條滿格；第 220 幀按 0 關閉後，兩人能量歸零。
  - 第三關按 0 沒有標籤、沒有反應（之後追加了第三關 Demo，見下方）。
- **組員 A 追加（2026-12-21，輕量流程：只改 `CrownGame.cpp` 約 12 行、不改介面）**：搶蝸牛殼在 Demo 模式下按 **1** → P1 直接獲勝、按 **2** → P2 直接獲勝（走正常的勝利字幕 → 結算流程）。只在遊戲進行中（`updatePlaying`）有效；開過 Demo 的場次本來就不寫排行榜。已確認全專案沒有其他地方用到 1／2 鍵（截圖除錯的 `--input` 名稱除外）。
- **組員 A 追加（2026-12-21，第三關也加 Demo 模式）**：⚠️ 改到**組員 B 的模組** `src/games/supply_game/SupplyGame.h/.cpp`（約 20 行，不改共用介面）。第三關覆寫 `supportsDemoMode()` 回傳 true，按 0 會出現 DEMO MODE 標籤；Demo 下按 **1** → P1 直接獲勝、按 **2** → P2 直接獲勝（直接呼叫原本的 `finishMatch()`，只把勝負改成指定的一方，分數照原樣顯示）；新增 `--set demo=1` 除錯選項。截圖驗證：開 Demo 後按 2 → 結算顯示 Roachy 獲勝；沒開 Demo 按 2 沒有反應。需告知組員 B。

## 程式審查紀錄

### 第 1 輪
| 欄位 | 內容 |
|---|---|
| 審查者 | Claude 獨立子代理（Opus 5.5） |
| 日期 | 2026-12-21 |
| 範圍 | `git diff 3242e87..b2d3058 -- src/`（按 1／2 直接獲勝是之後的輕量追加，由撰寫者截圖驗證） |
| 判定 | **通過**（0 🔴、0 🟡） |

- 實測：0 warning；搶殼加速連按、對打滿能量、選地圖畫面開關 Demo 不 crash、選地圖關掉後開局能量 0、大招演出中按 0 不 crash、Roachy 連按大招對手會恢復行動，都截圖確認；排行榜以讀程式確認。

| # | 等級 | 意見摘要 | 處理方式 |
|---|---|---|---|
| 1 | 🟢 | 對打 `--set demo=1` 會停在選地圖畫面（`demo` 分支先 return），和 §3 的描述不同 | 這樣比較好（可以測選地圖時關 Demo），在這裡註明：`--set demo=1` 不會跳過選地圖 |
| 2 | 🟢 | `demoMode` 會一路帶進故事模式 | 符合「換遊戲仍保持」。**Demo 前提醒組員 A：正式跑故事模式前，先確認底部沒有 DEMO MODE 標籤** |
| 3 | 🟢 | Roachy 在 Demo 下可以連續暈眩 | §2 已接受，不處理 |
| 4 | 🟢 | 分割畫面標籤蓋在分隔線上 | 看起來整齊，接受 |
