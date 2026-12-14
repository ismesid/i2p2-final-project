# 009 — 宿舍物資爭奪戰（Dorm Supply Showdown）

| 欄位 | 內容 |
|---|---|
| 狀態 | Count-based 架構修訂獨立計畫審查通過；D2-R已完成；D3-R實作中，等待組員實機核准，不得進入 D4 |
| 負責組員 | 組員 B |
| 撰寫 AI | Codex／VS Code Copilot |
| 建立日期 | 2026-12-14 |
| 核准日期 | 2026-12-14（組員核准 D1，未核准後續階段） |
| 對應 proposal 章節 | §5 小遊戲三；同步後由組員自行重新提交，不在此階段對外提交 |

## 1. 目標

將已繳交 Proposal 的第三關由「寒冬織圍巾」替換為「宿舍物資爭奪戰」。本計畫只建立正式設計與 D0–D12 開發分段；本階段不新增或修改遊戲程式碼。

## 2. 範圍

要做：

- 建立 `src/games/dandori/` 專用場景及類別。
- 重用 `Scene`、`MiniGame`、`SceneManager`、`InputManager`、`ResourceManager`、`AudioManager`、角色素材、左右分割鏡頭概念與結算框架。
- 實作 2400×1800 世界、雙視口、隊長、物品、兩隊搬運與基地結算。
- 精靈全面改為數量式管理：隊長 available/stored、物品 assigned[2]，不建立精靈實體或狀態機。
- 實作 180 秒時間、60/120 秒刷新與特選、種子精靈數量獎勵、HUD、排行榜介面整合及故事/自由模式路由。

不做：

- 精靈實體、精靈座標、精靈 state machine、隊形、搬運站位、派遣/召回移動時間、Previews、Boids、精靈硬碰撞、物理推力。
- 物品效果、戰鬥、合作模式、障礙物、尋路演算法。
- 提前正式美術；核心階段使用幾何圖形與英文文字。
- 線上連線、Firebase、第三方函式庫或自建場景框架。
- D1 起未經核准不得串接或連續實作下一 D 階段。

## 3. 設計

正式設計文件：`docs/design/dandori.md`。

預計新增類別與檔案：

| 路徑 | 類別／職責 |
|---|---|
| `src/games/dandori/DandoriGame.h/.cpp` | 場景主流程、邊界時間、update/draw、結算、暫停繼承 |
| `src/games/dandori/DandoriConfig.h` | 世界、速度、半徑、物品表、刷新與分數等集中常數 |
| `src/games/dandori/DandoriCaptain.h/.cpp` | 隊長移動、兩隊基地進入、角色素材與相同能力 |
| `src/games/dandori/DandoriWorker.h/.cpp` | D2-R 刪除；不再保留個別精靈實體、座標、state、隊形或移動任務 |
| `src/games/dandori/DandoriCarryItem.h/.cpp` | 保留物品 ID/座標/重量；移除 reserved/attached 站位，改為 assignedWorkers[2]；不做搬運結算前的移動 |
| `src/games/dandori/DandoriBase.h/.cpp` | 保存 storedWorkers，隊長進入領取區時轉回 availableWorkers（後續 D5/D2-R 視使用介面拆分） |
| `src/games/dandori/DandoriBase.h/.cpp` | 計分區、領取區、精靈回收與勝方基地等待 |
| `src/games/dandori/DandoriSpawner.h/.cpp` | 33 點生成、activeItemId、新 ID、刷新與占用偏移 |
| `src/games/dandori/DandoriSpecial.h/.cpp` | 特選類別、王冠、雙倍分數規則 |
| `src/games/dandori/DandoriCamera.h/.cpp` | 重用單世界左右鏡頭、限制世界邊界 |
| `src/games/dandori/DandoriHud.h/.cpp` | 分數、時間、特選、精靈數、小地圖與鎖定提示 |

預計修改：

| 檔案 | 原因與相容性 |
|---|---|
| `src/core/GameSession.h` | 正式將 `GameId::Knitting` 替換為 `GameId::Dandori`。截圖除錯字串仍可接受舊值 `knitting` 一輪作相容別名，但不得建立或開放織圍巾場景。所有 switch、結果、debug、大廳與故事路由都更新為單一 enum 名稱。共用介面變更需組員 A 審查。 |
| `src/scenes/SceneFactory.h/.cpp` | 接上第三關場景名稱 `dandori`／`Dorm Supply Showdown` 與可用性；截圖除錯仍可接受 `knitting` 作為輸入別名並轉成 `Dandori`。 |
| `src/scenes/StoryFlow.h/.cpp` | 第三關改為 `Dorm Supply Showdown` 並更新勝負或平手劇情。由組員 A 維護現有關卡順序，組員 B 修改時列入共用介面檔。 |
| `src/scenes/LobbyScene.cpp` | 第三關按鈕名稱及可用性。現有最低風險做法仍由 `SceneFactory::isAvailable()` 決定。 |
| `src/scenes/ModeSelectScene.cpp` | 故事模式文字及第三關名稱。 |
| `src/scenes/ResultScene.h/.cpp` | 顯示分數、搬運物品數、增加精靈數；平手支援既有 `Outcome::Draw`。 |
| `src/core/DebugOptions.cpp` | 新增第三關截圖場景名稱及固定時間／物品除錯選項。 |
| `src/scenes/SceneFactory.cpp` | 重用既有排行榜佔位或在核准後接入，暫不假設存檔結構。 |
| `Plan.md` | 記錄第三關替換決策、分工、計畫狀態。 |
| `docs/proposal/proposal.md` | 更新 §5、故事及對外類別名；不自行提交 PDF。 |
| `docs/design/dandori.md` | 正式設計。 |
| `assets/CREDITS.md` | 僅美術／音效實作階段新增合法素材時更新。 |

重用但不建立新框架：

- `src/core/Scene.h/.cpp`、`MiniGame.h/.cpp`
- `src/core/InputManager.h/.cpp`
- `src/core/ResourceManager.h/.cpp`、`AudioManager.h/.cpp`
- `src/core/Game.h/.cpp` 固定 60 FPS update 與雙繪製
- `src/entities/CharacterInfo.h/.cpp`、既有角色素材
- `src/games/crown/CrownCamera.h/.cpp` 的鏡頭算法概念
- `src/scenes/ResultScene.h/.cpp` 與 `GameResult`

## 4. 資料模型與不變量

精靈使用：

```cpp
struct DandoriCaptainWorkers {
    int availableWorkers;
    int storedWorkers;
};

struct DandoriCarryItem {
    std::uint32_t id;
    Vec2 position;
    int weight;
    int assignedWorkers[2];
};
```

不建立 `DandoriWorker` 實體、不保存精靈座標、不保存精靈站位、targetItemId 或 state。物品使用 stable ID；D2-R/D3-R 不保存任何指向 worker element 的裸指標。

守恆式：

```text
availableWorkers
+ 所有物品上的己方 assignedWorkers 總和
+ storedWorkers
= initialWorkerCount + seedRewardsClaimed
```

物品結算採「先組裝臨時結果、驗證、再提交」：先計算分數與精靈數量轉移；若任一 ID 無效或守恆不成立，整筆結算取消，原物品、隊長數量、assignedWorkers與生成點不變。驗證通過後才在同一次邏輯 update 提交分數、available/stored/assigned數量、物品停用及生成點釋放；提交後第二次執行只會看到物品已結算而無動作，不允許重複計分。

## 5. 時間與更新順序

使用既有固定步長 `1/60`，且當一個外部 dt 被拆成多段時，每段不跨下一個邏輯邊界。每段依下列順序執行：

1. 若暫停、finished 或遊戲時間已達 180，直接停止場景更新。
2. 計算本段結束遊戲時間；若超過 60、120 或 180，限縮本段到下一個邊界。
3. 若本段結束在邊界且跨入下一輪：先刷新已結算生成點，再切換特選物品，最後處理該邊界仍待結算的物品。
4. 邊界後執行隊長、數量派遣／召回與 assignedWorkers搬運更新；不執行精靈實體或站位追蹤。
5. 限步或 swept 更新物品；只在物品實際進入基地計分區時呼叫原子結算。
6. 若段首在一個邊界之前、段尾在邊界之後，前一段先走完搬運並結算；到達邊界時刷新與特選切換；剩餘 dt 不追溯前輪規則或補算新特選分數。
7. 到達 180.00 時只停止場景，不執行刷新、特選切換、結算或任何玩家輸入。

畫面只讀取更新後狀態；一次 update 後對 P1/P2 分別套用鏡頭並 render，update 不發生於兩次 render 之間。

## 6. 邊界、刷新與 RNG

- 測試點：59.99、60.00、60.01、119.99、120.00、120.01、179.99、180.00 秒及跨越 60/120/180 的單次 dt。
- 固定驗收案例：一幀跨越 60.00 時，前一段先結算基地內搬運；到 60 時先刷新，再切特選；跨越後新特選不追溯既有物品分數。
- 固定區間：`[0,60)`、`[60,120)`、`[120,180)`。
- 邊界前完成搬運使用前一輪規則；邊界後新物品不追溯補分。
- 每個生成點只有 `activeItemId`；結算釋放後才能建立新物品。
- 未結算物品、搬運中物品、僵持物品及召回後物品全部保留。
- 占用位置依配置順序偏移；無合法位置則延後補充。
- 固定 RNG seed 用於巨型物品及特選序列重現測試。正式設計採兩個 seed：場次 seed 決定巨型物品及特選序列，測試可從 debug option 指定固定 seed；重開預設使用相同場次 seed 複現物品配置，玩家選擇新場時產生新 seed。

## 7. 實作階段

D1：世界、場景、隊長、雙視角。
D2-R：移除舊精靈實體與隊形；隊長 available/stored count、基地 stored 顯示、隊長頭上 available 顯示、守恆。
D3-R：物品 assignedWorkers[2]、立即派遣／召回、2W上限、物品數字與鎖定提示，不做搬運站位或移動時間。
D4：搬運力量、反向搶奪與基地 swept 移動。
D5：基地結算、精靈回收與原子清理。
D6：種子獎勵與領取守恆。
D7：刷新、特選、固定 seed 與邊界測試。
D8：完整 180 秒 MVP、精簡 HUD 與結果畫面。
D9：33 點對稱配置與數值平衡。
D10：正式美術、音效、HUD、小地圖。
D11：故事、自由模式、結算、排行榜整合。
D12：最終回歸、跨平台、獨立審查與 PR。

每階段只實作該階段內容，完成後停止並等待組員實機或人工驗收。

## 8. 物品資料與 HUD 驗收基準

物品最低需求、分數、精靈獎勵及初始生成點：

| 類型 | W | 單方上限 | 分數 | 精靈獎勵 | 初始點 |
|---|---:|---:|---:|---:|---:|
| Eraser | 1 | 2 | 10 | 0 | 4 |
| Key | 1 | 2 | 10 | 0 | 4 |
| Hanger | 1 | 2 | 10 | 0 | 4 |
| Instant Noodles | 5 | 10 | 30 | 0 | 4 |
| Mug | 5 | 10 | 30 | 0 | 2 |
| Hair Dryer | 5 | 10 | 30 | 0 | 2 |
| Textbook | 10 | 20 | 60 | 0 | 2 |
| Backpack | 10 | 20 | 60 | 0 | 2 |
| Mattress／Suitcase（場次選一） | 15 | 30 | 150 | 0 | 1 |
| Small Seed | 1 | 2 | 0 | 2 | 6 |
| Medium Seed | 5 | 10 | 0 | 5 | 2 |

33 點座標與對稱對應在 D9 前仍屬設計暫定值，不得在 D1–D8 先視為完成平衡；正式座標須在 D9 驗收時建立並記錄。

HUD 基準：在既有 1280×720 畫布與各種縮放／視窗尺寸下，P1 分數固定於整體畫面左上、P2 固定於整體右上，中央時間下方顯示特選與刷新倒數。精靈資訊維持各自半畫面下方，小地圖維持各自角落。使用半透明面板；分數、特選與精靈文字不得跨分割線重疊，特選物品保持金色王冠。

## 9. 共用介面風險與回歸

- 修改 `GameSession.h` 的 enum 或結構時，會影響所有場景與結果畫面，測試四角色、兩種模式、重開及結算。
- 修改 `SceneFactory` 或 `StoryFlow` 時，需回歸第一關、對打、自由／故事路由及占位畫面。
- 修改 `ResultScene` 時，需回歸 P1/P2 勝、Draw、重開、Next Stage、Back to Lobby、Main Menu。
- 修改 `DebugOptions` 時，需回歸既有截圖指令及其場景名稱。
- 不修改 `CrownGame` 或 `FightingGame` 的內部邏輯；只重用不修改或重用的公開介面。

回歸指令：`mingw32-make`；截圖模式依第三關實作後新增 `dandori` 場景；macOS 若無 Windows GUI，必須說明未驗證項目。

## 10. 階段完成門檻與 D1 驗收

每個 D 階段完成前：

1. 列出本階段實作目標與實際新增／修改檔案。
2. 執行 `mingw32-make` 或相同專案既有指令，記錄成功或失敗。
3. 執行精靈守恆、邊界、結算或刷新可重現測試中適用的項目。
4. 完成獨立 AI 程式審查，修正紅黃問題後再做下一輪。
5. 執行必要前階段回歸，明列未通過或未測項目。
6. 建立單一階段性 Git commit；不得直接推送 main，不自行 merge PR。
7. 停止並提供手動試玩清單及預期畫面，等待組員明確核准後才進下一 D 階段。

D1 建議驗收清單：

- 場景可由現有場景路由進入，退出或重入後無殘留狀態。
- P1 WASD 與 P2 方向鍵可同時移動。
- 雙方向斜移速度與單方向一致；移動不越界或越過世界邊界。
- 左右鏡頭跟隨各自隊長並限制於世界邊界。
- 一次 update 更新世界一次，左右 render 不修改世界狀態。
- ESC 暫停後隊長不移動、時間不變；恢復後繼續。
- D1 階段無物品、派遣、戰鬥或正式美術要求。

## 11. 驗收

- [ ] 實際 plans 編號為 009，獨立審查完成且組員已核准 D1。
- [ ] Proposal 草案第三關已同步，未自行提交 PDF。
- [ ] `src/games/dandori/` 使用既有 Scene/MiniGame 桌面，不另建遊戲框架。
- [ ] P1 分數在整體左上；P2 分數在整體右上；時間在中央上方。
- [ ] 特選在時間下方；精靈資訊在各自下方；小地圖保留原角落。
- [ ] 59.99 至 180.00 秒邊界測試及跨邊界 dt 測試可重現。
- [ ] available/stored/assigned 精靈守恆在派遣、召回、結算、重開、種子獎勵後成立。
- [ ] 場上不存在精靈實體、精靈座標、精靈 state machine、精靈隊形、搬運站位或精靈移動任務。
- [ ] D3-R 每次派遣只把1隻available轉入物品assigned；長按不連發。
- [ ] D3-R 每次召回只把鎖定物品全部己方assigned立即轉回available。
- [ ] Eraser與Noodles/Textbook分別遵守2W容量，滿額時鎖定不切換。
- [ ] assigned物品數值立即參與搬運力；不等待任何抵達或返回時間。
- [ ] 物品結算只發生一次，生成點只補已結算物品。
- [ ] 固定 seed 可重現巨型物品與特選序列。
- [ ] 暫停不推進任何時間或搬運邏輯。
- [ ] 第 D 階段編譯成功且人工試玩清單逐項驗收。

---

## 審查紀錄

### 第一輪審查

| 欄位 | 內容 |
|---|---|
| 審查者 |獨立設計審查（不帶撰寫脈絡）|
| 日期 | 2026-12-14 |
| 判定 | 需修改 |

處理前的六項紅問題：

1. Proposal 修改許可未知：已由組員確認可重新提交，阻塞解除；仍未自行提交 PDF。
2. 正式計畫未落地：已建立 `009-dandori.md`，並補第一輪逐條處理與審查紀錄。
3. 共用介面未完整列出：已列 `GameSession`、SceneFactory、StoryFlow、Lobby、Result、DebugOptions 與相容性風險；enum 最終決策已定為替換為 `Dandori`。
4. 時間邊界未精確：已補固定區間、拆分步長、刷新→特選→結算順序及 180 秒停止。
5. 守恆與結算清理不足：已補互斥狀態、守恆式、單次驗證提交交易及無效 ID處理。
6. 各階段驗收不足：已補單階段檔案範圍、編譯、守恆、自動化／人工驗收、獨立審查、commit 與停止門檻。

### 第二輪審查

| 欄位 | 內容 |
|---|---|
| 審查者 |獨立 Explore agent（不帶撰寫脈絡）|
| 日期 | 2026-12-14 |
| 判定 | 需修改 |

檢查清單：

- [ ] 紅色問題逐條修正並可由計畫直接驗證
- [ ] 共用介面最終決策完整
- [ ] 邊界與原子結算演算法可重現
- [ ] HUD 與資料基準可驗證
- [ ] 每個 D 階段完成門檻完整

第二輪意見回覆：

1. 第一輪審查紀錄缺失：已補第一輪判定、六項紅問題與逐項回覆。
2. 共用 enum 未定案：已決定以 `Dandori` 替換 `Knitting`；debug 輸入可短期接受舊字串作別名。
3. 階段無 commit／停止門：已補逐階段流程、獨立審查、回歸、人工試玩、commit/PR、停止等待核准。
4. 結算失敗恢復未定：已採「先組裝、驗證、再提交」交易式處理。
5. Count-based 召回：只清除鎖定物品己方assigned，立即加回available，不涉及站位、移動或target state。
6. 邊界演算法不足：已補單次跨界案例與剩餘 dt、刷新、特選、結算順序。

黃色及綠色意見已納入：物品資料表、HUD 1280×720 基準、固定 seed、關卡座標暫定、不自行提交 PDF、現有框架重用及 Makefile 自動遞迴編譯。

### 第三輪審查

| 欄位 | 內容 |
|---|---|
| 審查者 |獨立審查（不帶撰寫脈絡）|
| 日期 | 2026-12-14 |
| 判定 | 通過（獨立計畫審查） |

檢查結論：

- [x] 使用 Allegro 5 + C++17，重用既有 Scene／MiniGame OOP 框架。
- [x] 第三關 Proposal 草案與實際設計一致，未自行提交 PDF。
- [x] 第一輪六項紅、第二輪紅黃問題均已補入正式計畫。
- [x] 共用介面、時間邏輯、精靈守恆、原子結算、召回、刷新與 RNG 已可審查。
- [x] D1–D12 階段、人工試玩、編譯、回歸、獨立審查與停止門完整。

判定結論：無阻擋通過的計畫紅／黃項目。組員已核准 D1；組員已實機核准 D1並核准進入 D2。此紀錄不授權開始 D3 或後續階段。

### D1 程式審查

| 欄位 | 內容 |
|---|---|
| 審查者 |獨立只讀程式審查|
| 日期 | 2026-12-14 |
| 判定 | 通過；無紅色阻塞，僅註解／截圖紀錄黃項已處理或列為後續清理 |

- 完整專案編譯與連結通過；Mac 直接 g++ 編譯產生 `build/manual/game`。
- 截圖模式實際產生 `dandori` 雙視口畫面及 ESC 暫停畫面。
- 已驗證 P1/P2 同時輸入可更新兩位隊長；截圖未聲稱 Windows/MSYS2 實機成功。
- 已確認更新順序：單次 `updateGame(dt)` 更新世界，左右鏡頭各一次 render。
- 已確認暫停由既有 `MiniGame` 控制，不推進隊長位置。
- 未實作物品、精靈、計分、刷新、特選、正式美術或 D2–D12。

### D2-R／D3-R Count-based 修訂

本節取代先前 D2/D3 的個別精靈實體、隊形、站位、預留、抵達、返回及移動時間設計。現有 `DandoriWorker`、隊形向量、reserved/attached站位與worker移動是遷移前的舊實作，不是 count-based 成品；D2-R 必須刪除或替換後才算完成。

#### 刪除清單

- 刪除 `src/games/dandori/DandoriWorker.h/.cpp`。
- 移除隊長／精靈世界座標、精靈 vector、stable worker ID、隊形演算法、fixed p1pos/p2pos worker 除錯與精靈逐實體繪製。
- 移除 `DandoriCarryItem` 的 reservedStations／attachedStations／stationPosition／搬運站位；改為 assignedWorkers[2]。
- 移除派遣／召回移動速度、Approaching/Attached/Returning等待、worker update／render及Pending容量。
- 刪除 `DandoriConfig.h` 中 `WORKER_RADIUS`、`WORKER_SPACING_X/Y`、`WORKER_BACK_DISTANCE`、隊形欄數、approach/return speed等只有舊實體使用的常數。
- 刪除 `--workers`、精靈座標／隊形／reserved/attached除錯輸入與HUD；保留隊長位置、物品鎖定、2W容量等與新架構相關的debug資料。

#### D2-R 計畫

| 欄位 | 內容 |
|---|---|
| 狀態 | 待獨立計畫審查通過後實作，先 D2-R，再等待實機核准；不得連續進 D3-R |
| 修改檔案 | `DandoriCaptain.h/.cpp`、`DandoriCarryItem.h/.cpp`、`DandoriGame.h/.cpp`、刪除 `DandoriWorker.h/.cpp` |
| 資料 | 每隊 availableWorkers=10、storedWorkers=0；物品 assignedWorkers[2]={0,0}；初始不得沿用已提交分支中的 workers=80 測試預設 |
| 顯示 | 隊長頭上 available、基地 stored、物品數字與鎖定提示；場上不渲染精靈實體 |
| 驗收 | initial 10、0/10/30/50/80/100、守恆、隊長無精靈重疊、重新開始及暫停 |
| 不做 | D3-R派遣、D4搬運、正式美術、站位或精靈移動 |

#### D3-R 計畫

| 欄位 | 內容 |
|---|---|
| 狀態 | 在 D2-R 實機核准後才實作 |
| 修改檔案 | `DandoriCarryItem.h/.cpp`、`DandoriGame.h/.cpp`、DandoriGame輸入與draw |
| 功能 | 最近物品鎖定、F/逗號派遣、G/句點召回、單方容量2W、物品雙方assignedWorkers數字、available/assigned守恆 |
| 驗收 | 每次派遣立即available--/assigned++；每次召回全部己方assigned轉回available；無負數、不召回其他物品或對方、守恆 |
| 不做 | D4搬運、基地結算、物品移動、刷新、正式美術 |

### Count-based 独立計畫審查

D2-R 独立只讀程式審查已通過；狀態為等待組員實機驗收。此取代先前個別精靈架構的 D2/D3 實作紀錄與審查結論。

### D2-R 独立程式審查

| 欄位 | 內容 |
|---|---|
| 審查者 | 独立只讀程式審查 |
| 日期 | 2026-12-14 |
| 判定 | 通過；無紅色問題 |

- 不存在 `DandoriWorker.h/.cpp`；無精靈實體、座標、隊形、state、站位、派遣／召回移動。
- 隊長初始 available=10、stored=0；基地顯示 stored；隊長頭上顯示 available。
- `DandoriCarryItem` 只保留 assignedWorkers[2]介面，D2-R未呼叫派遣／召回。
- 守恆在 D2-R 範圍為 available+stored；重開由新場景重建，暫停不改數量。
- 完整編譯與0/10/30/50/80/100截圖已產生；Windows/MSYS2實機仍待組員驗收。

### D3-R 實作紀錄

| 欄位 | 內容 |
|---|---|
| 狀態 | 已實作並通過語法/完整編譯，等待獨立程式審查與組員實機核准 |
| 新增／修改 | `DandoriCarryItem` count介面、`DandoriGame`鎖定／派遣／召回、物品數字與assigned守恆 |
| 不變 | D4搬運公式、物品移動、基地結算與刷新暫不實作 |

驗收重點：

- [x] F/逗號派遣一次只扣一隻available並加一個assigned。
- [x] G/句點召回只清目前鎖定物品己方assigned並立即加回available。
- [x] Eraser單方最多2；Noodles最多10；Textbook最多20。
- [x] 已滿時不切換最近物品鎖定。
- [x] 物品顯示0/W、N/W或N1:N2/W。
- [x] 守恆同時包含available、stored、物品assigned合計。
- [ ] Windows/MSYS2實機按鍵與數字驗收待組員。
- [x] 已修正滿額物品永久鎖定：`updateLocks()`不再因 assigned==2W 而跳過最近物品搜尋。
- [x] 鎖定每個隊長每 tick 依最新位置獨立更新；半徑含 180、等距以 stable item ID 決勝。
- [x] 派遣失敗、available=0與2W滿額不阻止鎖定更新。

### D3-R 独立程式審查

| 欄位 | 內容 |
|---|---|
| 審查者 | 独立只讀程式審查 |
| 日期 | 2026-12-14 |
| 判定 | 通過；無紅色問題 |

- 物品保留 stable ID、世界座標、W與assignedWorkers[2]。
- 最近物品鎖定包含180半徑邊界，等距以stable ID決勝。
- F/逗號派遣、G/句點召回使用單次按鍵；滿2W不派且維持鎖定。
- 召回只清鎖定物品己方assigned並立即加回available，無負數。
- 守恆包含available+stored+物品assigned合計；暫無物品移動或基地結算。
- 未實作D4搬運；等待組員實機按鍵與數字核准。

