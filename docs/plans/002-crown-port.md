# 002 — 搶蝸牛殼（俯視角）完整移植

| 欄位 | 內容 |
|---|---|
| 狀態 | 已核准（2026-11-22，AI 第 3 輪審查通過），M2 與 M2 增補（005 校園地圖，2026-12-08）已完成自測；M3 已完成自測並通過程式審查第 1 輪（🟡 已於 M4 修正）；M4 已完成自測並通過程式審查第 1 輪（🟡 已於 M5 修正）；M5 已完成自測並通過程式審查第 1 輪（🟡 已於 M6 修正）；M6 已完成自測（2026-12-08）。**M2–M6 已完成自測，待組員 A 實機** |
| 負責組員 | 組員 A |
| 撰寫 AI | Claude |
| 建立日期 | 2026-11-22 |
| 核准日期 | 2026-11-22（依組員 A 2026-11-22 對話授權） |
| 對應 proposal 章節 | §4 角色（搶蝸牛殼大招）、§5 搶蝸牛殼、§8 音樂、§9 操作、§10 架構（`Skill`、`ItemEffect` 多型）、§11「NPC/狗 AI」 |
| 前置計畫 | 001 核心框架（v2 介面，見 §3.0） |
| 修訂 | v2（2026-11-22）：依第 1 輪審查與組員 A 裁示修改，回覆見文末 |

> 左右雙視角、Bob 的分側可見性與視野縮小改動見 [004 顯示與結算增補](004-fullscreen-crown-views.md)，已於 2026-11-22 核准。M2 起使用本文件已同步的 004 規格。
>
> **地圖改為校園**：[005 校園地圖](005-crown-campus-map.md)（2026-11-22 核准、2026-12-08 實作）把單一屋頂改成 4096×2297 的連續校園草地，宿舍屋頂縮放後放在左下。§3.3、§3.8、§3.10、§4 M2、§5 已改成新地圖的有效規格；下方審查紀錄與原 M2 自測紀錄保留舊座標作為歷史。

## 1. 目標
依 proposal §5，用 Allegro + C++ 重寫組員 A 舊作 *King of the House* 的雙人搶蝸牛殼，取代 001 的 `CrownGame` stub。做完之後：
- 兩名玩家在連續的校園地圖（草地、小屋、湖橋、禮堂，以及有紅磚牆、女兒牆、樓梯間、高台的宿舍屋頂）上搶蝸牛殼，**持有累積 30 秒**者獲勝，進入共用 `ResultScene`。
- 碰觸持有者即搶走，被搶者**暈眩 3 秒**，搶奪後 **3.5 秒冷卻**；從高台**跳下會掉落蝸牛殼**。
- 4 角色共通**加速**（1.5 倍、1 秒、冷卻 6 秒）+ 各自**大招**（冷卻 10 秒）。
- **兩隻流浪狗**亂跑，碰到會掉出道具箱，隨機 **6 種效果**；**高維園（清大校長，程式類別 `DormSupervisor`）**會追最近的玩家，碰到會暈眩 2 秒。
- HUD 顯示雙方持有秒數、技能冷卻、狀態效果圖示；**左右雙視角**各自跟隨 P1／P2。
- BGM 與音效；ESC 暫停（001 的 `PauseMenu`）。

### 開發安排（組員 A 2026-11-22 決定）
001（M1）完成後由 AI 接著完成本計畫；003（對打核心）由組員 A 之後親自實作，兩者不互相等待。本計畫切成 **M2–M6 五個可試玩里程碑**（§4），每個里程碑完成就停下讓組員 A 實機試玩；M2–M3 為核心（完成即最小可玩版），M4–M6 為技能、道具、NPC 與收尾。時間不夠時依 §6「刪減順序」砍。

### 原則：與舊作的關係
**數值與規則以舊作實際行為為準**（`reference/crown-cocos/assets/scripts/`）。刻意調整的地方標 **【新設計】** 並寫理由。

## 2. 範圍
- **要做**：校園地圖與宿舍屋頂（自訂文字資料，見 005）、牆壁碰撞、高台與跳下、蝸牛殼撿取／搶奪／計時／勝負、5 種技能（加速 + 4 大招）、2 隻狗、道具箱 + 6 種 `ItemEffect`、舍監（追人）、HUD、左右雙視角、單側鏡頭視野縮小、卡牆保險、開場倒數、勝利橫幅、BGM／音效、`--set` 除錯選項、`CooldownIcon`（001 移過來）。
- **小幅加分（可刪，不寫進 proposal）**：H／`/` 嘲諷表情（沿用舊作，冷卻 2 秒）、加速殘影。
- **不做**：小地圖、畫面外指示器、舊作的泳池減速區（水窪只當地景）、鳥等純裝飾（湖、樹已由 005 納入地圖）、腳印與塵土粒子、線上連線、排行榜寫檔（B 的 `SaveManager` 讀 `GameResult.elapsedSeconds` 即可）。

## 3. 設計

### 3.0 依賴 001（v2）的共用介面
本計畫**不修改**共用 `.h`，但依賴 001 第 1 輪修正後的下列介面；若 001 實作時有變動，本計畫跟著調整：
- `Skill`：`activate()` 回傳 bool、`protected startCooldown()`（各大招自己決定冷卻起點）、`onOwnerStunned()`（中斷衝刺／蓄力／隱形）、`draw()`（範圍圈、原點標記）、`isActive()`（HUD「使用中」）。
- `Character`：`addEffect(type, sec, value, source)` 的「種類＋來源」疊加規則、`virtual speedMultiplier()` 與 `effectProduct()`（持殼 ×0.85）、`facing()`／`setFacing()`、`stun()`、暈眩中仍呼叫 `updateControl()`（跳下高台的空中動畫不中斷）。
- `MiniGame::finish(GameResult)`、`GameResult.stats`、`Scene::applyDebugOption()`、`--set`／`--input`／`--shot-at`／`--debug-draw`。
- crown 資料夾內的 `TopDownCharacter`、`TopDownWorld`（001 建立，本計畫可直接修改，非共用介面）。

### 3.1 檔案與類別
全部放 `src/games/crown/`（只有搶蝸牛殼使用），`CooldownIcon` 例外放 `src/ui/`（★ 新增共用元件，003 的 HUD 也可用，PR 中標註）。

| 檔案 | 類別 | 職責 |
|---|---|---|
| `CrownGame.h/.cpp` | `CrownGame : MiniGame, TopDownWorld` | 整場流程：倒數 → 遊戲 → 勝利橫幅 → `finish()`；擁有所有物件；每幀更新順序（§3.9）與互動判定（每種互動一個 private 函式）；實作 `isBlocked()`；`applyDebugOption()` |
| `CrownConfig.h` | `CrownConfig`（只含 `static constexpr` 的 struct） | 所有數值集中一處 |
| `CrownMap.h/.cpp` | `CrownMap` | 讀 `assets/data/crown_campus.txt` 與 `crown_rooftop.txt`（005）；底圖與地標圖片、牆與地標腳底框、世界外框、高台、跳下帶、出生點、舍監範圍；`wallBlocks(rect)`、`isUpper(pos)`、`ledgeAt(feet)`、`randomEdgePoint(random)`、`findFreeSpot(pos, isBlockedFn)` |
| `CrownPlayer.h/.cpp` | `CrownPlayer : TopDownCharacter` | 持殼、持有秒數、跳下高台（空中）狀態、被吸附狀態；依角色建立技能；覆寫 `speedMultiplier()`；卡牆保險 `resolveStuck()` |
| `SnailShell.h/.cpp` | `SnailShell : GameObject` | 在地上或被誰持有、搶奪冷卻；`drop(pos)`、`giveTo(player)`；畫在地上或持有者頭上 |
| `BoostSkill.h/.cpp` | `BoostSkill : Skill` | 共通加速 |
| `WoodWallSkill.h/.cpp` | `WoodWallSkill : Skill` | Student 大招 |
| `WoodWall.h/.cpp` | `WoodWall : GameObject` | 木牆本體：碰撞框、擁有者、「已撞暈過對手」旗標（存在時間由 `WoodWallSkill` 計時，見 M4 實作補充） |
| `RoachPullSkill.h/.cpp` | `RoachPullSkill : Skill` | Roachy 大招 |
| `BobStealthSkill.h/.cpp` | `BobStealthSkill : Skill` | Bob 大招 |
| `MysteryDashSkill.h/.cpp` | `MysteryDashSkill : Skill` | Mystery 大招 |
| `ItemEffect.h/.cpp` | `ItemEffect`（抽象） | `apply(picker, opponent, game)` 純虛擬、`name()`；`static createRandom(Random&)`、`static create(int type)`（除錯用） |
| `BlindEffect`、`SpeedUpEffect`、`SlowDownEffect`、`SelfStunEffect`、`TimeBonusEffect`、`TeleportEffect`（各自 `.h/.cpp`） | `… : ItemEffect` | 6 種效果（§3.7） |
| `ItemBox.h/.cpp` | `ItemBox : GameObject` | 地上道具箱：持有 `unique_ptr<ItemEffect>`，出現 0.5 秒後才能撿 |
| `WanderingNpc.h/.cpp` | `WanderingNpc : GameObject`（抽象） | 狗與舍監共用：位置、方向、速度、動畫、`moveStep(dt)`（撞牆回報）、`chooseFreeDirection()`；純虛擬 `think(dt)`（決定方向）與 `onTouchPlayer(CrownPlayer&)` |
| `Dog.h/.cpp` | `Dog : WanderingNpc` | 流浪狗（§3.7） |
| `DormSupervisor.h/.cpp` | `DormSupervisor : WanderingNpc` | 舍監（§3.7） |
| `CrownCamera.h/.cpp` | `CrownCamera` | 左右獨立鏡頭（§3.8） |
| `CrownHud.h/.cpp` | `CrownHud` | HUD（§3.10），含「+5 秒／瞬移」1.5 秒的短暫圖示 |
| `FloatingText.h/.cpp` | `FloatingText : GameObject` | 頭上漂浮文字，1.2 秒淡出 |
| `EffectSprite.h/.cpp` | `EffectSprite : GameObject` | 一次性光效（瞬移光、衝刺起點光；M6 改用圖形函式畫，原點標記仍由技能畫，見 M6 實作補充） |
| ★ `src/ui/CooldownIcon.h/.cpp` | `CooldownIcon` | 技能圖示 + 冷卻暗色扇形 + 剩餘秒數；`isActive` 時加亮框 |

### 3.2 類別關係
```
Scene ← MiniGame ← CrownGame ──實作──▶ TopDownWorld
CrownGame 擁有：CrownMap、CrownCamera×2、CrownHud、
               CrownPlayer×2、SnailShell、Dog×2、DormSupervisor、
               vector<ItemBox>、vector<WoodWall>、vector<FloatingText>、vector<EffectSprite>

GameObject ← Character ← TopDownCharacter ← CrownPlayer
GameObject ← WanderingNpc（抽象）← Dog / DormSupervisor
GameObject ← SnailShell / WoodWall / ItemBox / FloatingText / EffectSprite

Skill ← BoostSkill / WoodWallSkill / RoachPullSkill / BobStealthSkill / MysteryDashSkill
  CrownPlayer 技能欄：slot 0 = BoostSkill、slot 1 = 依角色的大招
ItemEffect ← BlindEffect / SpeedUpEffect / SlowDownEffect / SelfStunEffect / TimeBonusEffect / TeleportEffect
```
- **建立大招的唯一 `switch`**：`CrownPlayer` 建構時依 `CharacterId` 建立大招子類別；之後只透過 `Skill*` 呼叫（取代舊作散落各處的 `if (charName === …)`）。被暈眩時 `Character::stun()` 自動呼叫每個技能的 `onOwnerStunned()`，`CrownPlayer` 不需要知道技能的具體類別。
- **道具同理**：`ItemEffect::createRandom()` 是唯一 `switch`，撿到時只呼叫 `apply()`。
- **狗與舍監**：共同的「走一步、撞牆換方向」在 `WanderingNpc`；「往哪走」（`think`）與「碰到玩家做什麼」（`onTouchPlayer`）由子類別覆寫。
- 技能與道具透過 `CrownGame&` 的公開函式操作世界：`opponentOf()`、`shell()`、`map()`、`isBlocked()`、`addWoodWall()`、`addFloatingText()`、`addEffectSprite()`、`audio()`、`random()`。

### 3.3 地圖資料（tmx → 自訂文字格式）
> 2026-12-08 依 005 改寫。原本「屋頂原圖 ×2」的單一屋頂格式已停用。
- **不解析 tmx**。舊作 `rooftop.tmx` 的 `triggers` 物件層（16 個牆框）由人工抄成 `assets/data/crown_rooftop.txt`，另補四個樓梯側柱；高台、跳下帶、舍監範圍依 `rooftop.png` 實測。不寫轉換腳本。
- 地圖分成兩個檔案：
  - `assets/data/crown_campus.txt`：**世界座標**（4096×2297，左上原點、y 向下）。草地底圖、`ground`（底層圖片：湖、橋、湖岸、水窪）、`prop`（地標圖片 + 接地 y）、`block`（腳底碰撞矩形）、`roof`（屋頂圖片裁切與擺放）、出生點。
  - `assets/data/crown_rooftop.txt`：**屋頂原圖座標**的 `wall`、`upper`、`ledge`、`npc_area`。載入時依 `roof` 行換成世界座標：`worldX = 260.767 + (sourceX − 313) × 1536 / 1610`、`worldY = 1347.015 + (sourceY − 308) × 800 / 657`（寬高乘各自倍率，`landY` 套 y 公式）。
- **程式內與 `--set` 一律用世界座標**。換算後的屋頂幾何：高台 x 449.7–1521.1、y 1437.1–1708.7；紅磚立面 x 644.3–1334.1、y 1708.6–1877.9；跳下帶 x 644.3–1334.1、y 1688.0–1708.7，落地 y 1912.0；左梯通道 x 515.5–617.6（中心 567）、右梯 x 1362.7–1463.8（中心 1413）；南側入口 x 914.3–1052.6；南牆上緣 y 2077.6；舍監範圍 x 305.6–1736.7、y 1885.2–2080.0。
- 出生點（腳底）P1 `(1728,1192)`、P2 `(2368,1192)`，蝸牛殼中心 `(2048,1148.5)`，皆在中央草地。
- `CrownMap` 用 `std::ifstream` + `std::istringstream` 逐行讀關鍵字，`#` 之後為註解；格式錯誤印出檔名與行號並略過該行。
- 用 `--debug-draw --set view=map` 疊圖校正：綠框＝牆與地標腳底框、青框＝高台、黃框＝跳下帶、白框＝屋頂圖片範圍、洋紅線＝地標接地線。以兩個資料檔為準，後續若改座標則同步 §5。

### 3.4 移動、碰撞與卡牆保險
- 角色 `pos` 為腳底中心；碰撞用腳底框 50×28（`pos.x±25`、`pos.y-28 ~ pos.y`）。軸分離移動：先動 x 撞牆則還原 x，再動 y（可沿牆滑）。
- 速度 = 300 × `speedMultiplier()`。`CrownPlayer::speedMultiplier()`（舊作 `handleMovement`）：所有 SpeedUp 相乘；**持殼時 ×0.85 且不套用來源為 `"item"` 的減速**；不持殼時套用所有 SlowDown（跳下高台的落地減速來源為 `"ledge"`，持殼與否都套用）。
- **卡牆保險 `resolveStuck()`**（對應舊作 `pushOutOfObstacles`）：每幀更新後若腳底框與「牆」重疊，依距離 8、16、…、400 在 8 個方向找第一個可站點並移過去。這裡的「牆」＝`isBlocked()` 會擋的一切：**地圖牆＋場上所有木牆**。瞬移、被吸附、木牆放在自己腳下等任何「直接設定位置」的情況都由這個保險兜底。
- **例外：Mystery 回程中跳過 `resolveStuck()`**（同舊作：`PlayerController.update()` 在 `isReturning` 時提早 return，不呼叫 `pushOutOfObstacles()`）。`CrownPlayer::isPassingThroughWalls()` 回傳 `MysteryDashSkill` 是否在回程中；否則回程穿過紅磚立面時每幀會被推回，永遠到不了原點。回程終點是衝刺前站過的位置，抵達後必定可站（若原點被木牆佔住，抵達後恢復的 `resolveStuck()` 會推出）。

### 3.5 高低差與跳下高台
- 是否在高台：`CrownMap::isUpper(腳底)`，**由位置判斷**，不需要樓層變數；樓梯是一般可走區域。
- 紅磚立面是牆，所以下面的人只能走樓梯上去；高台上的人腳底在**跳下帶**內且按住「下」→ 跳下：
  1. 若持殼 → 蝸牛殼掉在**起跳點**（留在高台邊緣，對應舊作 `Crown.drop()`「留在原地」）。
  2. 0.4 秒空中：腳底 y 線性移到 `land_y`，圖片再加拋物線高度；地上畫影子；空中不能操作、不碰撞、不能撿殼、不能被搶、舍監與狗不會碰到。
  3. 落地：`addEffect(SlowDown, 1.5, 2.0, "ledge")`（舊作 FloorTrigger：×0.5、1.5 秒）。
- 舊作 `FloorTrigger` 寫了跳下掉冠但場景沒有掛上；本計畫依 proposal §5 做成可用機制 **【新設計：機制本身】**，數值沿用 FloorTrigger。

### 3.6 蝸牛殼與勝負（數值皆在 `CrownConfig`）
| 項目 | 數值 | 來源／說明 |
|---|---|---|
| 勝利持有秒數 | 30 | proposal §5、`GameManager.WIN_TIME` |
| 撿殼距離（腳底中心距） | 60px | `Crown.ts` |
| 搶奪距離（兩人腳底中心距） | 80px | `Crown.ts` |
| 被搶者暈眩 | 3 秒 | `PlayerController.stun()` |
| 搶奪冷卻 | 3.5 秒 | `Crown.ts` |
| 持殼者速度 | ×0.85 | `PlayerController` |
| 基本移動速度 | 300 px/s | `PlayerController` |
| 撿起地上的殼、`--set holder=` 直接給殼 | 不啟動搶奪冷卻 | 同舊作 `Crown.pickUp()`：只有「搶奪」才設 3.5 秒冷卻 |
| 兩人同一幀都在撿殼範圍內 | 距離較近者撿到 | **【新設計】**（M3 程式審查 🟡3）舊作依物理碰撞先後；固定 P1 優先對 P2 不公平 |
| 暈眩中、空中的玩家不能撿也不能搶 | — | **【新設計】**舊作被暈的人仍可碰觸搶殼；改成暈眩者不能主動搶，較符合「暈眩」直覺（被搶者剛被暈 3 秒，冷卻 3.5 秒，結果差異很小） |
- 開局蝸牛殼在中央草地 `(2048,1148.5)` 地上（005 改圖後）。持有者每幀 `holdTime += dt`（暈眩中也算，同舊作）；任一方 ≥ 30 → 停止所有更新、顯示「P1 搶到入住憑證！」橫幅 2 秒 → `finish()`：`outcome`、雙方角色、`elapsedSeconds`（排行榜「最快獲勝時間」）、`stats` = {P1 持有秒數, P2 持有秒數}（「用時」由 `ResultScene` 依 `elapsedSeconds` 自行顯示，不重複放進 stats）。
- 開場倒數「3、2、1、開始！」3 秒，期間不能移動（`--set countdown=0` 跳過）。**【新設計】**舊作直接開始；倒數讓兩人先確認位置。

### 3.7 技能、道具、狗、舍監（舊作數值；`SkillConfig.ts` 等）
**技能**（按鍵：P1 F/G、P2 `,`/`.`）
| 技能 | 行為 | 冷卻起點 |
|---|---|---|
| 加速（全部） | `addEffect(SpeedUp, 1, 1.5, "boost")`；後方殘影（可刪） | 按下（6 秒） |
| Student 木牆 | 放在 `pos + facing()×150`，**一律橫放**（同舊作，木牆不旋轉），碰撞框 300×60、以放置點為中心（x ±150、y ±30）；圖片 `wooden_wall.png` 300×85 底部對齊碰撞框底部，上面 25 px 只是立面不擋路；持續 5 秒；**只檢查與地圖牆重疊**（同舊作 `placeWall()` 只查地圖障礙物）→ 重疊則放置失敗、不冷卻；**放置者與對手都會被擋**（同舊作，木牆屬障礙物）。面向左右時木牆一端會與放置者腳底框重疊約 25px，此時照舊作處理：放置成功，放置者在同一幀第 5 步被 `resolveStuck()`（含木牆）推到最近的空位，不會被卡住。`resolveStuck()` 的方向順序固定為「右、左、上、下、右上、左上、右下、左下」，距離由 8 px 往外找、同距離先找到的方向優先；面向右放牆時，往左 32 px 是第一個可站點（x 1205 → 1173）。放置當下與對手重疊 → 把對手推到最近的牆外側並暈眩 1.5 秒。之後每幀 `CrownGame::handleWoodWalls()` 檢查「對手腳底框四周擴大 2px 後與木牆重疊、且該牆尚未觸發」→ 暈眩 1.5 秒並標記已觸發（每面牆一次）。持續中再按大招 → 提早收回 | 木牆消失時（10 秒） |
| Roachy 範圍吸人 | 按下 → 蓄力 1 秒：畫黃色範圍圈（半徑 250）、自己 `addEffect(SpeedUp, 1, 1.5, "roach")`。**蓄力中被暈眩 → 中斷、不發動**（組員 A 裁示）。蓄力結束：對手不在 250 內 → 無事；對手在範圍內且**沒持殼** → 對手暈眩 2 秒（不吸）；對手**持殼** → 以 1200px/s 把對手吸過來（對手不能操作），距離 < 80 時**直接搶殼**：對手暈眩 3 秒、殼給 Roachy、搶奪冷卻設 3.5 秒（不受原本冷卻限制）。吸附中 Roachy 被暈眩 → 停止吸附、不搶殼 | 按下時（10 秒） |
| Bob 隱形瞬移 | 按下 → 技能 5 秒，並 `addEffect(Invisible, 5, 1, "bob")`：**HUD 的隱形圖示與 `CrownGame` 的分側可見性都讀取這個效果**（單一來源）。每 0.5 秒在現形與隱形間交替。隱形時己方約 50% 不透明，對手側看不到該角色與隨身物件，沿用舊作。期間再按大招 → 往 `facing()` 瞬移 120px，最多 2 次。被暈眩 → `clearEffect(Invisible, "bob")` 立即現形，但 5 秒內剩餘瞬移次數仍可用（同舊作）。5 秒到 → 結束 | 技能結束時（10 秒） |
| Mystery 衝刺回溯 | **照舊作（proposal §4）**：按下 → 往 `facing()` 衝刺 300px、0.5 秒，每步 8px 檢查牆、撞牆即停；原點留下標記 5 秒。**標記期間再按大招 → 以 1500px/s 直線回到原點**（最後 50px 減速；回程穿牆、期間跳過 `resolveStuck()`，§3.4）。**5 秒內沒按 → 標記消失、人留在原地不回程**。衝刺中被暈眩 → 停在當下位置，標記保留、照常倒數 | 開始回程時；未回程則標記到期時（10 秒，同舊作 `dashMarkTimer` 到期設冷卻） |

**與舊作不同處（技能）**
- 【新設計】Bob 瞬移不進牆：舊作只限制在地圖範圍內，可能瞬移進牆後靠推出機制彈出。本計畫目標點被擋就每次縮短 10px 找可站點，找不到則該次不消耗。
- 【新設計】Mystery 衝刺公式：舊作位移積分約 1.27 倍距離（4/π）；改為 `sin(πt)·(D/T)·(π/2)·dt`，積分剛好 300px。
- 【新設計】Mystery 回程不可中斷：回程直線穿牆，若中途被暈眩停下會卡在牆內；因此回程期間仍可被加上暈眩計時，但位移持續到抵達原點才停（暈眩剩餘時間抵達後照常生效）。
- 【新設計】Roachy 吸附有牆碰撞：舊作吸附直接改座標可穿牆；本計畫用一般移動（會被牆擋），被擋住 0.3 秒仍未吸到就停止、不搶殼，避免把對手拖進紅磚立面。
- Roachy 蓄力被暈眩即中斷：舊作暈眩中計時會繼續並照常發動；組員 A 裁示改為中斷。
- 【新設計】Mystery 標記一律倒數 5 秒：舊作衝刺撞牆（`if (!hitWall)` 不設倒數）或衝刺中被暈時，標記不倒數、冷卻永遠不開始直到回程，屬舊作 bug；本計畫不論衝刺跑完、撞牆或被暈，標記都照常倒數 5 秒、到期開始冷卻。**衝刺中、回程中再按大招無效**（同舊作 `if (isDashing || isReturning) return`）。

**道具**（舊作 `Item.ts`、`Dog.spawnItem`）
- 狗被碰到 → 在狗周圍 100px 內隨機點生成 `ItemBox`（被擋則找最近可站點）；外觀統一 `item_box.png`（同舊作，看不出是哪種）。生成 0.5 秒後才能撿；玩家腳底距離 < **40px** 即撿起（同舊作）→ `effect->apply()`、頭上 `FloatingText`、HUD 圖示、音效。6 種等機率：

| 類別 | 對象 | 實作 | HUD |
|---|---|---|---|
| `BlindEffect` | 對手 | `addEffect(Blind, 3, 1, "item")` → 對手的鏡頭放大至 2× | `icon_blind` |
| `SpeedUpEffect` | 自己 | `addEffect(SpeedUp, 5, 1.5, "item")` | `icon_speed_up` |
| `SlowDownEffect` | 自己 | `addEffect(SlowDown, 5, 1.5, "item")`（持殼時不生效，§3.4） | `icon_slow` |
| `SelfStunEffect` | 自己 | `stun(1.5)` | `icon_dizzy` |
| `TimeBonusEffect` | 自己 | `holdTime += 5`（可能直接獲勝） | `icon_time` 1.5 秒（由 `CrownHud` 顯示） |
| `TeleportEffect` | 自己 | 位置設成對手位置；**對手在空中時改用對手的落地點**【新設計，避免進入立面牆】；之後 `resolveStuck()` 兜底 | `icon_teleport` 1.5 秒 |

**Dog ×2**（舊作 `Dog.ts`；`Dog1`／`Dog2` 各 5 格動畫，往左時水平翻轉）
- 開局 **10 秒後**出現：Dog1 在地圖邊緣隨機點（`randomEdgePoint`：世界外框向內 80px 的四邊上隨機取點，被擋則重試，最多 20 次，失敗用中央草地的殼出生點），Dog2 在 Dog1 對地圖中心的**點對稱位置**（被擋則另取邊緣點）。
- 速度 150px/s；**每 10 秒**隨機換方向；撞牆 → 試 12 個隨機方向（前方 24px 與 90px 都可站才算），都不行就反向，連續卡住 4 次 → 重生。
- 腳底框（70×30）與玩家腳底框重疊 → 生成道具箱、狗叫聲、消失 **5 秒**後在 `randomEdgePoint` 重生。
- 【新設計】舊作的「依距離調整的循環狗叫聲」簡化為碰到時播一次。

**DormSupervisor（舍監）**（舊作 `NpcController.ts`；`npc/` 4 方向 × 4 格）
- 速度 150px/s。每幀先找**最近且不在忽略名單、且位於 `npc_area` 內**的玩家 → 方向設為指向他的單位向量（追人）；沒有目標時隨機遊走，每 `3 × (0.5~1.5)` 秒換方向，並限制在 `npc_area` 內（碰到邊界反彈）。
- 撞牆 → 換隨機方向，且 1 秒內不追人（`wallCooldown`，同舊作）。
- 碰到未暈眩、非空中的玩家 → 該玩家暈眩 2 秒（**不掉殼**）、打擊音效；舍監自身 3 秒內不再觸發；該玩家加入忽略名單 7 秒（不追、不碰）。

### 3.8 鏡頭與視野縮小
- 左右各 640×720，P1 在左、P2 在右。各鏡頭跟隨自己的角色中心（腳底往上 43.5 px，005 還原舊版構圖），基本倍率 1×。以各自區域寬高除以兩倍倍率，得出限制鏡頭中心用的可見半寬高。
- 一幀更新一次玩法，左右視角各畫一次同一世界。每側設定裁切和世界轉換，畫完恢復繪圖狀態後疊 HUD 與暫停。
- M4 Bob 隱形時由 `CrownGame` 依觀看方決定是否繪製。己方約 50% 不透明；對手側略過角色、P 標記、暈眩星星及持有殼。現形時兩側照常繪製。
- M5 的視野縮小沿用舊作。只將受影響者的鏡頭放大至 2×，持續 3 秒，HUD 尺寸維持。
- `--set view=map` 使用等比全圖。一般截圖用左右視角，`--set zoom=` 可固定除錯倍率。

### 3.9 每幀更新順序（`CrownGame::updateGame`）
1. 倒數中 → 只更新倒數；勝利橫幅中 → 只更新橫幅計時。
2. 兩名玩家 `update()`（Character：暈眩、效果、技能 → `updateControl`：輸入、移動、跳下）。
3. 狗、舍監、道具箱、木牆、特效更新。
4. 互動：`handleShell()`（撿取／搶奪）、`handleWoodWalls()`、`handleDogs()`、`handleItems()`、`handleSupervisor()`。
5. 兩名玩家 `resolveStuck()`。
6. 持有秒數累加、勝利判定；鏡頭更新；移除 `alive == false` 的物件。

### 3.10 繪製與 HUD
1. 底層：草地背景 → 湖岸、湖、橋、水窪 → 屋頂合圖（005）。
2. 地上物件依 `sortY()` 排序繪製，並和校園地標（樹、小屋、禮堂、圍欄、旗幟、石頭、草垛、木材，依接地 y）交錯：道具箱、地上的殼、木牆、狗、舍監、玩家（玩家之後立刻畫頭上的殼、P1/P2 三角標記、暈眩星星）。
3. 技能 `draw()`（Roachy 範圍圈、Mystery 原點標記）畫在所有世界物件之上，不被地標蓋住（M4 試玩回饋，M5 修正）；之後 `EffectSprite`、`FloatingText`；`--debug-draw` 時：牆（綠）、高台（青）、跳下帶（黃）、腳底框（紅）與玩家座標文字。
4. 恢復單位矩陣與完整裁切，畫分隔線及 HUD：
   - P1 左半、P2 右半的上方專屬面板：**頭像 = `walk_down_0` 上半部裁切**、名字、持有秒數條「12.3 / 30.0」（持殼時旁邊閃小蝸牛殼）、兩個 `CooldownIcon`（加速 `icon_speed_up`、大招 `skill_<角色>.png`，下標 F/G 或 , .）、狀態圖示列（暈眩、加速、減速、視野、隱形各附剩餘秒數；+5 秒／瞬移顯示 1.5 秒）。
   - 上方中央：比賽用時 mm:ss；倒數與勝利橫幅置中大字。
5. 暫停時 `MiniGame` 疊上 `PauseMenu`。

### 3.11 除錯選項（`CrownGame::applyDebugOption`，`--set` 可重複）
| key=value | 作用 |
|---|---|
| `countdown=0` | 跳過開場倒數 |
| `dogdelay=<秒>` | 狗首次出現延遲（預設 10） |
| `holder=1\|2` | 開局蝸牛殼直接給 P1/P2 |
| `p1time=<秒>`、`p2time=<秒>` | 設定持有秒數 |
| `p1pos=<x>,<y>`、`p2pos=<x>,<y>` | 設定腳底位置（世界座標） |
| `zoom=<值>` | 固定兩側除錯倍率（0.1～4），全圖模式仍以地圖等比縮放 |
| `view=map` | 截圖改用全圖，檢查地形與座標 |
| `spawnitem=<0-5>@<x>,<y>` | 放指定效果的道具箱（0 視野、1 加速、2 減速、3 暈眩、4 +5 秒、5 瞬移），可重複 |
| `dogpos=<i>,<x>,<y>` | 第 i 隻狗（0/1）立即出現在指定位置 |
| `npcpos=<x>,<y>` | 舍監移到指定位置 |

### 3.12 素材（來源 `reference/crown-cocos/assets/`）
> **2026-11-22 變更**：素材由主對話直接匯入 main；實作時 `git merge main` 取得，**路徑以 main 為準**，下表僅列用途與來源。`assets/data/crown_rooftop.txt` 仍由本計畫撰寫。
| 新路徑 | 來源 |
|---|---|
| `assets/images/maps/rooftop/rooftop_full.png` | `maps/rooftop.png` |
| `assets/images/maps/campus/background.png` | `image/map_assets/background.png` |
| `assets/images/characters/dog/dog1_<0-4>.png`、`dog2_<0-4>.png` | `image/Dog1/`、`image/Dog2/` |
| `assets/images/characters/supervisor/walk_<方向>_<0-3>.png` | `image/npc/<方向>.<格>.0.png` |
| `assets/images/effects/snail_shell.png` | `image/crown.png`（蝸牛殼；`crown.2.png`、`crown(1).png` 是皇冠，不用） |
| `assets/images/effects/item_box.png`、`wood_wall.png`、`teleport.png` | `image/Objects/item_box.png`、`image/wood.png`、`image/teleport.png` |
| `assets/images/effects/taunt.png` | `resources/emoji/taunt.png`（Kenney Emotes，CC0） |
| `assets/images/ui/skill_student.png`、`skill_roachy.png`、`skill_bob.png`、`skill_mystery.png` | `image/skill_icon/*.png`（中文檔名改英文） |
| `assets/audio/bgm/crown.mp3` | `audio/bgm/bgm_game.mp3` |
| `assets/audio/sfx/punch.wav`、`dog_bark.wav`、`taunt.wav` | `resources/audio/sfx/` |
| `assets/audio/sfx/boost.wav`、`footstep.wav` | `audio/sfx/sfx_skill_boost.wav`、`sfx_footstep.wav` |
| `assets/audio/sfx/win_laugh.wav`、`item_pickup.wav`、`teleport.wav` | `audio/sfx/mixkit-cartoon-voice-laugh-343.wav`、`mixkit-modern-technology-select-3124.wav`、`mixkit-sci-fi-click-900.wav` |
- `assets/data/crown_rooftop.txt`、`assets/data/crown_campus.txt`：自寫。
- `CREDITS.md`：地圖、角色、狗、舍監、道具、技能圖示繪者「吳是悅（已同意沿用，無限制）」；`rooftop.png` 是否含 AI 生成圖塊「待確認」（`building/` 內 `ChatGPT Image…png`、`orign*.png` 不使用）；Kenney Emotes CC0；Mixkit 音效（Mixkit Free License）；BGM、`punch/dog_bark/taunt/boost/footstep` 來源「待確認」。

## 4. 實作步驟（里程碑 M2–M6）
接續計畫 001 的 M1。**里程碑規則**：每個里程碑結束時都必須能編譯（0 warning）並開起來玩；AI 先用 `--screenshot` 跑完該里程碑對應的 §5 驗收項 → commit（`feat: M? …`）→ 回報並**停下**，等組員 A 依試玩清單實機試玩、回饋後才開始下一個。每個里程碑對應的 §5 驗收項以 **[M?]** 標記。

### M2：屋頂地圖 + 角色移動與動畫 + 牆碰撞（含卡牆保險）+ 雙人鏡頭
1. `CrownConfig`、`CrownMap`、`crown_rooftop.txt`；先只畫地圖 + `--debug-draw`，截圖校正牆框、高台、跳下帶。
2. `CrownPlayer`（暫不含技能、持殼）+ `CrownGame::isBlocked()` + `resolveStuck()`：行走、滑牆、爬不上立面、可走樓梯。
3. `CrownCamera`（左右裁切、獨立跟隨 + 地圖邊界）。
- **試玩清單**：
  1. 進搶蝸牛殼 → 看到清大屋頂地圖，P1 在左下、P2 在右下。
  2. 兩人各自走動 → 4 方向走路動畫正確，斜走時速度不會變快。
  3. 走向女兒牆、矮牆、紅磚立面 → 被擋住且能沿牆滑動，不會卡住或穿牆。
  4. 從下層走左右兩側樓梯 → 能上到高台；從高台往下走到紅磚立面 → 被擋住（跳下在 M6 才做）。
  5. 兩人往屋頂兩端分開 → 左右各追蹤自己的角色。靠近時兩側都能看到兩人，縮放保持一致。

M2 自測（舊屋頂地圖，歷史紀錄）：一般版與除錯版各 0 個編譯警告。截圖確認左右樓梯腳底都到 y=960，正面碰牆停在 y=1520，斜向持續沿立面滑動，從牆內復原後可自由移動。相同世界以左右兩側各 1× 繪製。另驗證暫停覆蓋完整畫面與 M1 結算測試鍵。

**M2 增補（005 校園地圖，2026-12-08）試玩清單**：
  1. 進搶蝸牛殼 → P1、P2 在中央草地左右兩側，P1 畫面右緣、P2 畫面左緣各看到同一顆蝸牛殼的一半。
  2. 兩人分頭走 → 經過左上小屋與草垛、右上湖與橋、左下宿舍屋頂、右下禮堂，可走到地圖四邊。
  3. 走過湖上的橋（兩個方向）→ 能過橋；離開橋往湖中走 → 在岸邊停住並能沿岸滑。
  4. 從屋頂南側入口進到下層 → 左右樓梯都能上高台再走下來；正面撞紅磚立面會停並可側滑。
  5. 在樹、小屋、禮堂、圍欄後面走 → 角色被地標擋住；走到前面 → 角色畫在地標上。撞到小屋、旗幟、石頭、禮堂會停，草垛可以穿過。

M2 增補自測：一般版與除錯版各 0 個編譯警告；§5 [M2] 各項以新座標重跑並截圖確認（數值見 §5）。

### M3：蝸牛殼撿起／搶奪／暈眩／冷卻 + 持有計時 + 30 秒勝負 + HUD 秒數（最小可玩版）
1. `SnailShell`、`handleShell()`、暈眩星星。
2. 持有秒數累加、勝利橫幅 → `finish()` → `ResultScene`；開場倒數。
3. `CrownHud` 基本版：頭像、持有秒數條、用時。
- **試玩清單**：
  1. 開局 → 「3、2、1、開始！」倒數，期間不能動；中央草地上有蝸牛殼（兩人畫面內側各見一半）。
  2. 走到殼旁 → 殼跑到頭上，HUD 該玩家秒數開始增加，移動稍微變慢。
  3. 另一人碰到持有者 → 殼換人、被搶者頭上有暈眩星星 3 秒不能動；3.5 秒內立刻碰回去不會被搶回。
  4. 持有累積 30 秒 → 「P? 搶到入住憑證！」橫幅 → 結算顯示雙方秒數與用時。
  5. 遊戲中 ESC 暫停 → 秒數停止；重新開始 → 回到倒數、秒數歸零。

M3 自測（2026-12-08）：一般版與除錯版各 0 個編譯警告。截圖在 `build/m3/`，結果：
- **撿殼** `pick.png`：第 10 幀殼在 P1 頭上，HUD P1 0.2 秒、旁邊閃小殼。
- **搶奪與冷卻** `steal_10`：殼在 P2 頭上、P1 暈眩星星；`steal_100`：兩人仍重疊、殼仍在 P2（P1 秒數 0.0、P2 1.7）；`steal.png`（第 240 幀）：殼回到 P1、P2 暈眩（P1 0.5、P2 3.5，即第 1 幀搶走、約第 211 幀冷卻結束搶回）。
- **勝利** `win_60`：「P1 搶到入住憑證！」橫幅、P1 30.0；`win.png`：`ResultScene` P1 Wins、P1 持有秒數 30.0、P2 0.0、用時 0:00。
- **暫停** `pause_6` 與 `pause.png` 的 P1 秒數都是 0.1。暫停選單 Restart（`restart.png`，`--input "5:ESC:tap;8:P1_DOWN:tap;11:ENTER:tap"`）→ 新場景回到倒數「3」、雙方 0.0、殼在地上。
- **倒數**（不加 `countdown=0`）：`cd_30` 顯示「3」；`cdpos_170`（按住右鍵從第 1 幀起）P1 仍在 (1728,1192)；第 185 幀顯示「開始！」，第 200 幀 P1 到 x 1823。
- **持殼變慢**：`speed.png` 兩人同時往右 60 幀，持殼 P1 1200→1459（259 px）、P2 1200→1505（305 px），比例 0.85。
- **HUD（基本）**：上述截圖都有頭像（`walk_down_0` 上半）、名字、持有秒數條、上方中央用時 mm:ss。
- 實作補充：開局 M1 留下的「1／2 鍵直接結算」測試鍵已移除（改用 `--set p1time=` 測勝利）。持殼時 P1／P2 標記上移，殼畫在頭頂與標記之間。「開始！」在倒數結束後顯示 0.7 秒，此時已可移動。

### M4：共通加速 + 4 角色大招 + 技能冷卻 UI
1. `CooldownIcon`（★ `src/ui/`）、`BoostSkill`。
2. `WoodWallSkill`／`WoodWall` → `RoachPullSkill` → `BobStealthSkill` → `MysteryDashSkill`（每完成一個就截圖驗證）。
- **試玩清單**：
  1. 按 F／`,` → 明顯加速 1 秒，HUD 加速圖示變暗並倒數 6 秒。
  2. Student 按 G → 前方出現橫放木牆（面向左右時自己會被輕推開一小段，不會卡住）；對手撞上 → 暈眩 1.5 秒（同一面牆只暈一次）；5 秒後消失才開始冷卻 10 秒。
  3. Roachy 按 G → 黃色範圍圈 1 秒；圈內對手持殼 → 被吸過來並直接搶走殼；對手沒持殼 → 只被暈眩 2 秒；蓄力時被暈 → 技能失效。
  4. Bob 按 G → 0.5 秒交替隱形／現形。隱形時己方看到半透明角色、對手側看不到角色和隨身標記；5 秒內再按 G 兩次 → 往前瞬移，第三次無效，不會瞬移進牆。
  5. Mystery 按 G → 往前衝刺並留下標記；5 秒內再按 G → 回到標記處（中間隔著牆也能回去）；5 秒內不按 → 留在原地、標記消失；衝刺撞牆時停在牆前。
  6. 四角色的大招圖示在 HUD 上正確，冷卻中顯示剩餘秒數、使用中有亮框。

M4 自測（2026-12-08）：一般版與除錯版（清除物件檔後全量重編）各 0 個編譯警告。截圖在 `build/m4/`，§5 [M4] 各項結果寫在該項後面。實作補充：
- **技能怎麼拿到世界**：`CrownPlayer` 建構時多收一個 `CrownGame&`（取代原本的 `TopDownWorld&`，`CrownGame` 本身就實作 `TopDownWorld`），大招的唯一 `switch` 在這裡。技能只透過 `CrownPlayer` 的公開小工具動玩家：`canStandAt()`、`tryStep()`（衝刺每 8 px）、`pushBy()`（吸附，會被牆擋）、`setPulled()`／`setSkillMoving()`（期間方向鍵無效）、`setPassingThroughWalls()`（Mystery 回程跳過卡牆保險）。未改 `Character`／`Skill`。
- **木牆的存在時間由 `WoodWallSkill` 計時**（§3.1 原寫在 `WoodWall`）：時間到或提早收回時 `wall->kill()` 並開始冷卻，`CrownGame::removeDeadObjects()` 在同一幀最後移除，技能不會拿著已刪除的指標。`CrownGame` 用 `vector<unique_ptr<WoodWall>>` 保持位址不變。
- **Bob 分側可見性**：`CrownPlayer::isInHiddenPhase()` 只讀 Invisible 效果的剩餘秒數算出目前在第幾個 0.5 秒（偶數段隱形），`CrownGame::buildDrawOrder(viewer)` 依觀看方決定半透明或略過；殼、P 標記、暈眩星星跟著角色一起處理。全圖除錯（`view=map`）兩人都畫。
- **技能地面圖**（Roachy 範圍圈、Mystery 原點標記）原本在底圖之後、地標與角色之前畫；M5 依試玩回饋改到所有世界物件之後（§3.10 第 3 步），不再被圍欄等地標蓋住；M4 的原點標記先用紫色圈＋叉（M6 換 `EffectSprite`）。
- **頭上堆疊順序**（M3 後試玩回饋）：頭頂 → 蝸牛殼（持殼時）→ 暈眩星星 → P1／P2 標記，三者不重疊；星星不再蓋到臉。
- **HUD**：兩個 `CooldownIcon`（52 px）放在各自面板正下方，P1 靠左、P2 靠右；開場倒數大字移到畫面高度 30% 處，不再蓋住中央的殼。
- 大招發動成功時顯示 1 秒大招姿勢（舊作 `isUltimateActive`）；放牆失敗、第三次瞬移等「沒發動」不顯示、不冷卻。

### M5：流浪狗 + 6 種道具效果 + 狀態圖示
1. `WanderingNpc`、`Dog`（10 秒後出現、邊緣點對稱生成）、`ItemBox`。
2. 6 個 `ItemEffect` + `FloatingText`；視野縮小使用單側鏡頭倍率；HUD 狀態圖示列（含 +5 秒／瞬移短暫圖示）。
- **試玩清單**：
  1. 開局約 10 秒 → 兩隻狗從地圖邊緣出現並亂跑，撞牆會轉向、不會卡死。
  2. 碰到狗 → 狗消失、附近掉出道具箱；5 秒後狗在邊緣重生。
  3. 撿道具箱 → 頭上顯示效果名稱、HUD 出現對應圖示與剩餘秒數；多撿幾次確認 6 種都看得到。
  4. 視野縮小 → 只有受影響側的鏡頭放大至 2×，3 秒後恢復，HUD 尺寸維持。
  5. 瞬移道具 → 跳到對手身上（對手持殼且冷卻好時會搶到）；+5 秒 → 秒數立刻 +5。
  6. 持殼時撿到減速 → 速度不變（照舊作）；加速技能與道具加速同時 → 更快且道具效果不會被技能蓋掉。

M5 自測（2026-12-08）：`mingw32-make clean` 後一般版與除錯版全量各 0 個編譯警告。截圖在 `build/m5/`，§5 [M5] 各項結果寫在該項後面。實作補充與小調整：
- **`WanderingNpc`**（抽象）：`update()` = `think(dt)`（純虛擬，決定方向）→ `moveStep(dt)`（整步能站才移動）→ 撞牆呼叫 `onBlocked()`（預設 `chooseFreeDirection()`：12 個隨機方向、前方 24／90 px 都可站才採用，否則反向）；`onTouchPlayer()` 純虛擬、`isPresent()` 虛擬。M6 的 `DormSupervisor` 覆寫 `think`（追人、`wallCooldown`）、`onBlocked`、`onTouchPlayer`，以及 M6 改成 `virtual` 的 `canStandAt()`（加上「在 `npc_area` 內」，見 M5 程式審查 🟡1）。
- **`Dog`**：`appearAt()`／`hasAppeared()`；消失中自己倒數 5 秒、呼叫 `CrownGame::randomDogSpot()` 重生。連續撞牆（期間沒有任何移動）4 次就重生。開局 10 秒的「Dog1 邊緣點 + Dog2 點對稱」由 `CrownGame::releaseDogs()` 安排；用 `--set dogpos=` 已放出的狗不重放。
- **可站判斷**：新增 `CrownGame::isAreaBlocked(rect)`（地圖牆＋世界外框＋木牆），玩家的 `isBlocked()` 改為呼叫它；狗與道具箱落點共用。§3.1 原寫 `CrownMap::randomEdgePoint(random)` 與 `findFreeSpot(pos, isBlockedFn)`：實作為 `CrownMap::randomEdgePoint(Random&)` 只負責「邊上隨機一點」，重試 20 次與檢查木牆放在 `CrownGame::randomDogSpot()`；`findFreeSpot` 放在 `CrownGame`（要查木牆，不用傳函式物件，較好講解）。
- **道具**：`ItemEffect::create(type)` 是唯一 `switch`，`createRandom()` 只呼叫它；`ItemBox` 用 `unique_ptr<ItemEffect>` 持有效果，撿起時 `takeEffect()` → `apply(picker, opponent, game)`。兩人同時在 40 px 內 → 較近者撿到（同殼）。效果名稱漂浮在撿到者頭上（好事綠字、壞事紅字）；未撿前 0.5 秒箱子半透明並上下浮動。
- **視野縮小**：`CrownGame::drawGame()` 對身上有 `Blind` 的玩家，該側鏡頭倍率 ×2；HUD 在恢復螢幕座標後才畫，大小不變。
- **HUD 狀態列**：技能圖示下一排，36 px 小圖示，順序暈眩、加速、減速、視野、隱形（隱形沿用 Bob 大招圖），下方一位小數剩餘秒數；`+5 秒`、瞬移由 `CrownGame::flashHudIcon()` 交給 `CrownHud` 閃 1.5 秒（不顯示秒數）。P1 由左往右、P2 由右往左排。同種效果多個來源只顯示一個圖示、秒數取最長（`effectRemaining()`）。
- **音效延到 M6**：狗叫、撿道具、瞬移音效依 M6 第 3 步「所有音效」一起接（M5 不播）。瞬移道具「對手在空中改用落地點」也等 M6 有空中狀態再加（程式已留註解）。
- **M4 試玩回饋修正**：① 被 Roachy 吸附中不能操作（含技能鍵，`CrownPlayer::updateControl()` 在 `pulled` 時 return）；② Roachy 範圍圈、Mystery 原點標記改畫在最上層；③ `CooldownIcon`（共用，只改繪製、公開介面不變）冷卻秒數改成白色大字（同字型放大 1.6 倍），按鍵提示改成角上深色小方塊＋黃色小字，兩者不再混淆；④ 開局附近的紅色「]」是**草地底圖 `background.png` 本身的一小塊紅色像素**（世界約 (1224–1247, 1016–1047)，舊作原圖就有，全圖只有這一處紅色），已把這 384 個像素改成左側相鄰的草地顏色（素材小修，不影響其他地方）；⑤ `PI` 自訂常數改用 `ALLEGRO_PI`。

### M6：舍監 NPC + 跳下高台掉殼 + BGM／音效 + 收尾
1. `DormSupervisor`（追最近玩家、7 秒忽略）。
2. 跳下高台（跳下帶、空中動畫、掉殼、落地減速）。
3. 搶蝸牛殼 BGM 與所有音效、`EffectSprite`、加速殘影；（可刪）嘲諷表情。
4. §5 全部驗收、清警告。
- **試玩清單**：
  1. 舍監會朝最近的玩家走過來；被碰到 → 暈眩 2 秒、殼不會掉；接下來約 7 秒舍監不會再追你。
  2. 持殼站在紅磚立面上緣按「下」→ 跳下（有空中動畫與影子），殼留在高台邊緣，落地後短暫變慢。
  3. 遊戲中有搶蝸牛殼 BGM；搶奪、加速、狗叫、撿道具、瞬移、勝利都有音效；暫停選單的音效音量有作用。
  4. Bob 瞬移有光效、Mystery 原點有標記、加速有殘影；按 H／`/` 頭上出現嘲諷表情（若未刪）。
  5. 4 角色各完整玩一場，全程順暢（約 60 FPS），兩人同時按多鍵不吃鍵。

M6 自測（2026-12-08）：刪除 `build/obj`、`build/debug/obj` 後一般版與除錯版全量各 0 個編譯警告。截圖在 `build/m6/`，§5 [M6] 各項結果寫在該項後面；另有 `bobglow_22`（Bob 瞬移起點與終點兩圈青色光，對手側看不到）、`mysglow_8`（Mystery 衝刺起點紫色光＋原點標記）、`ghost.png`（加速時身後藍色殘影）、`taunt.png`（P1、P2 頭右上方「HAHA」表情）、`npcmap`（全圖，舍監在 `npc_area` 內）。實作補充與小調整：
- **M5 程式審查 🟡1**：`WanderingNpc::canStandAt()` 改 `virtual`，`DormSupervisor` 覆寫成「基底可站 && 腳底在 `npc_area` 內」，走到範圍邊界就和撞牆一樣走 `onBlocked()`（換方向 + 1 秒不追人）。`CrownGame` 新增公開 `player(index)`（1／2）給舍監找人。
- **`DormSupervisor`**：開局放在 `npc_area` 中心（被擋則找最近空位）；`think()` 先找「在 `npc_area` 內（腳底點）、不在忽略名單」的最近玩家並直線追，沒有目標就每 3 ×（0.5～1.5）秒隨機換方向。**整個舍監都限制在 `npc_area` 內**（舊作追人時改用整張地圖範圍；這裡目標本來就必須在範圍內，限制在範圍內較好講解，也避免舍監跑上高台或草地），屬小調整。碰撞判定在 `CrownGame::handleSupervisor()`：玩家沒暈眩、不在空中、`supervisor.canTouch(player)`（自身 3 秒冷卻、7 秒忽略名單）且腳底框重疊 → `onTouchPlayer()`：暈眩 2 秒（不掉殼）、打擊音效。
- **跳下高台**：`CrownMap` 新增 `ledgeAt(feet)`、`supervisorArea()`（`Ledge` 改成公開 struct）；`--debug-draw` 多畫舍監範圍（橘框）與舍監腳底框。`CrownPlayer` 在地上、可操作、按住下且腳底在跳下帶 → `startJump()`：持殼就 `shell().drop()` 在起跳點（殼中心比腳底高 25 px，整顆留在高台上）；空中 0.4 秒只跑 `updateJump()`（暈眩中也照常落下），腳底 y 線性移到 `landY`，畫圖時才加上拋物線高度（最高 60 px）並在地上畫影子；落地加 `SlowDown`（1.5 秒、÷2、來源 `"ledge"`）。空中：`canTouchShell()`／新增 `canTouchObjects()` 為 false，所以不撿殼、不被搶、不碰狗與道具、不被舍監與木牆碰到；`resolveStuck()` 也跳過（腳底正穿過紅磚立面）。`isAirborne()`、`landingPoint()` 公開給 `TeleportEffect`。
- **瞬移道具**：對手在空中時改用 `opponent.landingPoint()`（M5 延後項）。
- **音效（皆經 `AudioManager::playSfx()`，受設定／暫停選單音效音量影響；BGM 用 `playBgm()` 受 BGM 音量影響）**：BGM `crown_game.ogg`（`onEnter()`）；搶奪、木牆撞暈、舍監打擊 → `punch.wav`；加速 → `skill_boost.wav`；狗被碰到 → `dog_bark.wav`；撿道具 → `select.wav`（舊作 Mixkit modern technology select）；瞬移道具、Bob 瞬移、Mystery 開始回程 → `click_scifi.wav`（舊作 Mixkit sci-fi click）；勝利橫幅與嘲諷 → `taunt.wav`（舊作 Mixkit cartoon voice laugh，舊作勝利笑聲與嘲諷是同一個檔）；走路 → `footstep.wav`（每 0.35 秒、音量 ×0.4）。§3.12 表中的 `boost.wav`、`win_laugh.wav`、`item_pickup.wav`、`teleport.wav` 是舊檔名，實際以 main 匯入的檔名為準（內容以 md5 確認相同）。
- **素材修正**：`click_scifi.wav`、`punch.wav`、`skill_boost.wav` 原本是 24-bit PCM（`WAVE_FORMAT_EXTENSIBLE`），Allegro 5.2.11 的 `al_load_sample()` 載入失敗（會靜音）。用 ffmpeg 轉成 16-bit PCM（取樣率、聲道、長度不變），以小程式逐一確認 8 個 sfx 與 BGM 都能載入。
- **`EffectSprite`**：一次性光圈（0.4 秒擴大淡出）。舊作 `image/teleport.png` 實際是「傳送板」圖案、不適合當光效，所以用圖形函式畫（青色＝瞬移、紫色＝Mystery）；用在 Bob 瞬移起點／終點、瞬移道具起點／終點、Mystery 衝刺起點與回程抵達。**Mystery 原點標記維持由技能自己畫**（存在時間由技能決定，不是固定長度），§3.1 原寫的「衝刺原點標記用 `EffectSprite`」改為「衝刺起點光」。
- **M5 程式審查 🟢3**：`FloatingText`、`EffectSprite` 記住 `ownerIndex`，`CrownGame::isHiddenFrom()`：Bob 在隱形段時，他造成的文字與光效不在對手那側畫。
- **加速殘影**：`BoostSkill` 使用中且在移動時，每 0.05 秒記下位置與目前影格，藍色半透明 0.3 秒淡出（`TopDownCharacter::currentFrame()` 改為 protected）。
- **嘲諷表情（H／`/`）**：頭右上方 `taunt_emotes.png` 1.2 秒（前 0.15 秒彈出）＋笑聲，冷卻 2 秒；純裝飾。
- **技能拿到世界**：`BobStealthSkill`、`MysteryDashSkill` 建構時多收 `CrownGame&`（同 `RoachPullSkill`），用來放光效與播音效；`CrownPlayer` 改存 `CrownGame&`。共用 `.h`（`src/core|entities|scenes|ui`）都沒有改。
- **proposal §5 對照**（proposal 現行章節為 §3「搶蝸牛殼」）：校園地圖（小屋、湖與橋、宿舍屋頂、禮堂）✔ M2；碰到持有者搶走 ✔ M3；累積持有秒數獲勝 ✔ M3；共通加速 ✔ M4；四角色大招（木牆暈眩、蓄力吸人／搶殼／暈眩、隱形＋兩次瞬移、衝刺標記＋回原點）✔ M4；狗掉道具箱、6 種效果 ✔ M5；高維園追玩家、碰到暈眩 ✔ M6；左右分割畫面 ✔ M2；BGM 與音效、ESC 暫停 ✔ M6／M1。§1 目標中的「跳下高台會掉蝸牛殼」✔ M6。
- **刪減**：§6 刪減清單一項都沒砍（嘲諷、殘影、腳步聲、`EffectSprite`、`FloatingText`、倒數、草地背景皆保留）。

## 5. 驗收方式
共用前置：`build/game.exe --screenshot crown <幀數> <檔名> --seed 1 --set countdown=0`，以下只寫額外參數。座標皆為**世界座標**，以 `assets/data/crown_campus.txt` 與 `crown_rooftop.txt`（換算後）為準，幾何見 §3.3。
> 2026-12-08 依 005 改為校園地圖座標。M3 之後的案例只先校對幾何（測試點皆確認腳底框不與牆重疊、路線無阻擋），行為在各里程碑實測。常用測試點：**中央草地** `(1200,1000)` 往右 600 px 內無障礙；**屋頂下層** `(500,2000)`～`(1100,2000)` 在舍監範圍內；**跳下帶** `(983,1705)`。
- [x] [每個里程碑] `mingw32-make` 0 warning；新增檔案只有 `.cpp/.h`、素材、`assets/data/crown_campus.txt`、`crown_rooftop.txt`。**實測**（M6）刪除 `build/obj`、`build/debug/obj` 後一般版與 `DEBUG=1` 全量各 0 warning；M6 新增檔案只有 `DormSupervisor`、`EffectSprite` 兩組 `.h/.cpp`。
- [x] [M2] **地圖**：`5 map.png --debug-draw --set view=map` → 一整片草地上有左上小屋、右上湖橋、左下屋頂（白框 1536×800，約佔全圖寬 37.5%）、右下禮堂；綠框只在地圖外緣以內的地標實體與屋頂牆上，青框是高台，黃帶在紅磚立面上緣。
- [x] [M2] **出生構圖**：`30 start.png`（不設位置）→ P1、P2 在各自畫面中央附近，P1 右緣見殼左半、P2 左緣見殼右半；`20 start_move.png --input "5:P1_RIGHT:down"` → 左側看到整顆殼、右側仍見右半。
- [x] [M2] **碰撞與滑牆**：`120 c.png --debug-draw --set p1pos=983,2050 --input "1:P1_UP:down;1:P1_RIGHT:down;60:P1_RIGHT:up"` → P1 經南側入口進入下層、停在立面下緣（y 約 1909，立面底 1877.9 + 腳底框高 28），沿立面滑到 x 約 1192，沒有進牆。
- [x] [M2] **樓梯**：`120 st.png --debug-draw --set p1pos=567,2000 --set p2pos=1413,2000 --input "1:P1_UP:down;1:P2_UP:down"` → 兩人從左右樓梯上到高台（實測 y 1470，在青框內）。反向 `90 std.png --debug-draw --set p1pos=567,1533 --set p2pos=1413,1533 --input "1:P1_DOWN:down;1:P2_DOWN:down"` → 兩人回到下層 y 1983。
- [x] [M2] **屋頂入口**：`80 gate.png --debug-draw --set p1pos=983,2214 --set p2pos=1100,2214 --input "1:P1_UP:down;1:P2_UP:down"` → P1 由草地穿過入口停在立面前 y 1909；P2 在入口外被南牆擋住（y 2174）。
- [x] [M2] **湖橋**：`240 bridge.png --debug-draw --set p1pos=2780,470 --set p2pos=3900,470 --input "1:P1_RIGHT:down;1:P2_LEFT:down"` → 兩人各自過橋（P1 到 x 3980、P2 到 x 2700）。`80 shore.png --debug-draw --set p1pos=3300,760 --set p2pos=3200,760 --input "1:P1_UP:down;1:P2_UP:down;1:P2_LEFT:down"` → P1 停在岸邊 y 720；P2 沿岸往左滑（x 約 2917）。
- [x] [M2] **地標碰撞**：`240 lr.png --debug-draw --input "1:P1_LEFT:down;1:P2_RIGHT:down"` → P1 從出生點往左撞石頭停在 x 1038。`60 hayflag.png --debug-draw --set p1pos=455,880 --set p2pos=3180,1420 --input "1:P1_UP:down;1:P2_UP:down"` → P1 穿過草垛、停在木材堆前 y 645；P2 停在旗幟前 y 1390。
- [x] [M2] **地圖邊緣**：`260 ud.png --debug-draw --set p1pos=2100,1148 --input "1:P1_UP:down;1:P2_DOWN:down"` → P1 到上緣 y 28、P2 到下緣；`400 corner.png --debug-draw --set p1pos=60,1192 --input "1:P1_LEFT:down;1:P1_DOWN:down"` → P1 到左下角 (25,2297)；`60 right.png --debug-draw --set p2pos=3900,1192 --input "1:P2_RIGHT:down"` → P2 到右緣 x 4070。
- [x] [M2] **遮擋**：`3 o_tree.png --set p1pos=2670,1290 --set p2pos=2700,1400`、`3 o_house.png --set p1pos=1050,365 --set p2pos=900,895`、`3 o_aud.png --set p1pos=3400,1785 --set p2pos=3330,1925` → 在樹、小屋、禮堂、圍欄後面的角色被地標蓋住，前面的角色畫在地標上。
- [x] [M2] **鏡頭**：`30 cam.png --set p1pos=600,2000 --set p2pos=3800,500` → 左右各跟隨自己的玩家（屋頂下層、湖橋右端）。改用 `--set p1pos=2000,1192 --set p2pos=2100,1192` → 兩側皆看到兩人，比例維持 1×。
- [x] [M3] **撿殼**：`10 pick.png --set p1pos=2048,1188` → 殼在 P1 頭上，HUD P1 秒數 > 0。
- [x] [M3] **搶奪與冷卻**：`240 steal.png --set holder=1 --set p1pos=1500,1000 --set p2pos=1550,1000 --shot-at 10,100` → `steal_10`：殼在 P2 頭上、P1 頭上有暈眩星星（HUD 暈眩圖示屬 M5 狀態列，M3 不檢查）；`steal_100`：兩人仍重疊、殼仍在 P2（冷卻中且 P1 暈眩中）；`steal.png`（第 240 幀，冷卻與暈眩都已結束）：殼回到 P1 頭上、P2 暈眩。
- [x] [M3] **勝利**：`200 win.png --set holder=1 --set p1time=29.5 --shot-at 60` → `win_60` 出現「P1 搶到入住憑證！」；`win.png` 為 `ResultScene`、P1 獲勝與雙方秒數。
- [x] [M5] **+5 秒**：`80 tb.png --set p1time=26 --set p1pos=1200,1000 --set spawnitem=4@1200,1000` → 第 30 幀後撿到，最終畫面為勝利橫幅或結算。**實測** `tb.png` 為「P1 搶到入住憑證！」橫幅、P1 30.0、頭上「+5 秒！」、狀態列時鐘圖示。
- [x] ~~[M6] **跳下高台**~~（**計畫 008 移除**，2026-12-09；以下為當時紀錄）：`90 jump.png --debug-draw --set holder=1 --set p1pos=983,1705 --input "1:P1_DOWN:down" --shot-at 12` → `jump_12`：P1 在空中且有影子、殼留在約 (983,1705)；`jump.png`：P1 在立面下方（y ≈ 1912 以下）、殼仍在高台邊緣、HUD 有減速圖示。**實測** `jump_12` P1 腳底 (983,1800) 在立面範圍內（空中）、地上有影子、HUD P1 秒數停在 0.0（殼已掉）；殼中心放在 (983,1680)（腳底往上半個殼，整顆留在高台上，被空中的 P1 圖片遮住）；`jump_24` 快落地、影子清楚、殼在高台邊緣；`jump.png` P1 (983,1940)（仍按著下，落地後減速往下走）、殼在高台邊緣、狀態列減速「0.4」。另：起點附近的舍監在落地後碰到 P1，所以最終畫面 P1 也有暈眩（屬正常規則）。
- [x] [M4] **加速**：`90 boost.png --debug-draw --set p1pos=1200,1000 --input "1:P1_RIGHT:down;30:P1_A1:tap" --shot-at 30` → `boost_30` 的 x 約 1345；`boost.png` 的 x 約 1795（第 30–90 幀 ×1.5），HUD 加速圖示冷卻中。**實測** `boost_30` x 1350、`boost.png` x 1798，加速圖示冷卻扇形剩約 5/6、顯示「5」。
- [x] [M5] **加速不蓋掉道具**：`150 stack.png --set p1pos=1200,1000 --set spawnitem=1@1200,1000 --input "40:P1_A1:tap"` → 第 150 幀 HUD 仍顯示道具加速圖示（道具約第 31 幀撿到、第 ~331 幀到期，第 150 幀剩約 3.0 秒）。**實測** 狀態列加速圖示「3.0」、加速技能圖示冷卻「5」。補測 `slowhold`（P1 持殼、P2 未持殼，各撿減速後同時往右 60 幀）：P1 走 259 px（只有持殼 ×0.85）、P2 走 203 px（÷1.5）。
- [x] [M4] **Student 木牆**：`--p1 student 200 wood.png --debug-draw --set p1pos=1200,1000 --set p2pos=1700,1000 --input "1:P1_RIGHT:tap;5:P1_A2:tap;10:P2_LEFT:down" --shot-at 6,90` → 木牆中心約 (1355,1000) 橫放（x 1205–1505、y 970–1030）；P1 腳底框不與木牆重疊（依 §3.7 推出順序在 x 約 1173）、之後可自由移動；P2 停在木牆右側並暈眩；第 200 幀 P2 繼續推牆但不再暈眩（只觸發一次）。**實測** `wood_6` P1 (1173,1000)；`wood_90` P2 停在 x 1530 且頭上有暈眩星星；`wood.png` P2 仍在 1530、無星星。補測：`woodx`（第 10–30 幀 P1 往上走）P1 到 (1173,955) 可自由移動，第 330 幀牆已消失、大招圖示冷卻「10」；`woodon`（`--set holder=2 --set p2pos=1400,1010`，牆直接放在持殼的 P2 身上）P2 被推到 (1400,970) 並暈眩，頭上由下而上為殼 → 星星 → P2 標記；`woodback`（第 30 幀再按 G）牆提早收回、開始冷卻；`woodfail`（`p1pos=983,2000` 面向上，牆會壓到紅磚立面）沒有放出牆、不冷卻。
- [x] [M4] **Roachy（持殼）**：`--p1 roachy 80 roach.png --set holder=2 --set p1pos=1200,1000 --set p2pos=1400,1000 --input "1:P1_A2:tap" --shot-at 30` → `roach_30` 有黃色範圍圈；`roach.png`：P2 在 P1 旁暈眩、殼在 P1 頭上。**實測**符合（大招圖示冷卻「9」）。補測 `roachout`（P2 在 1500，距離 300 > 250）→ 沒事，殼仍在 P2。
- [x] [M4] **Roachy（未持殼）**：同上但不設 `holder` → P2 暈眩但位置不變（x 仍約 1400）。**實測** `roachf` P2 (1400,1000) 有暈眩星星。
- [x] [M6] **Roachy（蓄力被打斷）**：舍監只在屋頂下層活動，改在下層測：`--p1 roachy 80 roachn.png --set holder=2 --set p1pos=500,2000 --set p2pos=700,2000 --set npcpos=500,2000 --input "1:P1_A2:tap"` → P1 被舍監暈眩，第 80 幀 P2 未被吸、殼仍在 P2。（M4 先用 P2 Student 木牆暈眩代替舍監驗證：`--p1 roachy --p2 student 80 roachn.png --set holder=2 --set p1pos=1400,1000 --set p2pos=1560,1000 --input "1:P2_LEFT:tap;3:P1_A2:tap;10:P2_A2:tap"` → 殼仍在 P2，通過。）**實測**（M6）`roachn.png`：P1 暈眩剩 0.7（第 2 幀被舍監碰到）、大招已冷卻「9」（蓄力有發動）、P2 仍持殼 1.3 秒且沒被吸。補測 `roachn2`（`p2pos=300,2000`、`npcpos=650,2000`，讓舍監走過來時 P1 已在蓄力）：`roachn2_20` 黃色範圍圈；`roachn2_45` 舍監碰到 P1 → 暈眩、範圍圈消失；最終 P2 仍持殼、位置不變。
- [x] [M4] **Bob**：`--p1 bob 70 bob.png --set p1pos=1200,1000 --set p2pos=1400,1000 --input "1:P1_RIGHT:tap;5:P1_A2:tap;20:P1_A2:tap;40:P1_A2:tap;60:P1_A2:tap" --shot-at 10,40` → 第 10 幀己方半透明、對手側看不到 Bob，第 40 幀兩側可見（0.5 秒交替）。另加 --debug-draw 檢查最終 x 約 1445（兩次 ×120，第三次無效）。**實測**（加 `--set holder=1` 一起檢查殼）`bob_10` 左側 Bob、殼、P1 標記半透明，右側完全看不到；`bob_40` 兩側都正常顯示（此時 Bob 瞬移到 P2 身旁，殼被 P2 搶走，屬正常規則）。`bobd2`（`p2pos=1400,1100` 避免座標文字重疊）最終 (1445,1000)。補測 `bobwall`（`p1pos=983,1960` 面向上）第一次瞬移目標在紅磚立面內 → 縮短到 (983,1915)，第二次前方完全被擋 → 不移動、不消耗；`bobstun`（P2 Student 木牆在第 10 幀暈眩 Bob）→ Bob 立刻兩側都可見。
- [x] [M4] **Mystery（不回程）**：`--p1 mystery 400 mys.png --debug-draw --set p1pos=1200,1000 --input "1:P1_RIGHT:tap;5:P1_A2:tap" --shot-at 40` → `mys_40` x 約 1505（±10）且原點 (1205,1000) 有標記；`mys.png`（第 400 幀，標記已於約第 335 幀到期）x 仍約 1505、標記消失、HUD 大招冷卻中（約剩 8.9 秒）。**實測** `mys_40` (1505,1000)、原點紫色標記；`mys.png` (1505,1000)、無標記、大招圖示「9」。
- [x] [M4] **Mystery（手動回程）**：`--p1 mystery 150 mysr.png --debug-draw --set p1pos=1200,1000 --input "1:P1_RIGHT:tap;5:P1_A2:tap;100:P1_A2:tap"` → x 約 1205、標記消失、HUD 大招冷卻中。**實測** (1205,1000)、無標記、「10」。
- [x] [M4] **Mystery（回程穿牆不卡住）**：`--p1 mystery 330 mysx.png --debug-draw --set p1pos=1000,1650 --input "1:P1_RIGHT:tap;5:P1_A2:tap;40:P1_RIGHT:down;62:P1_RIGHT:up;63:P1_DOWN:down;143:P1_DOWN:up;150:P1_A2:tap" --shot-at 145,160` → `mysx_145`：P1 已經由右樓梯走到下層約 (1413,2050)；`mysx_160`：P1 位在紅磚立面／樓梯柱的牆框內或正在穿越（回程中，沒有被推回）；`mysx.png`：P1 回到原點約 (1005,1650)，腳底框不與牆重疊。（幾何已確認：y 1650 從 x 1000 到 1413、x 1413 從 y 1650 到 2075 皆無牆）**實測** `mysx_145` (1415,2050)；`mysx_160` (1236,1875) 在紅磚立面框內、正在回程；`mysx.png` (1005,1650)、腳底框不與牆重疊、大招冷卻中。
- [x] [M4] **Mystery 撞牆**：`--p1 mystery 40 mysw.png --debug-draw --set p1pos=700,1950 --input "1:P1_DOWN:tap;5:P1_A2:tap"` → 停在下方女兒牆前（腳底 y 約 2077 以內），沒有進牆。**實測** (700,2074)，標記留在原點並開始倒數。
- [x] [M5] **狗**：`360 dog.png --set p1pos=1200,1000 --set dogpos=0,1200,1000 --shot-at 30` → `dog_30`：狗 0 消失、附近有道具箱；`dog.png`（第 360 幀）：狗 0 已在地圖邊緣重生。**實測** `dog_30` 狗不見、道具箱在 P1 腳邊（半被腳擋住）；重生改用全圖確認：`dogmap_302`（加 `--set view=map --debug-draw`）狗在右緣約 (4016,576)（世界外框向內 80 px）。
- [x] [M5] **狗首次出現**：`700 dog0.png --set view=map --shot-at 300,590`（不設 `dogdelay`）→ `dog0_300`、`dog0_590`（約 9.8 秒）沒有狗；`dog0.png` 有兩隻狗（第 600 幀出現時位置對地圖中心 (2048,1148.5) 點對稱，且不在地標碰撞框內）。**實測**（加 `--debug-draw`，第 601 幀）`dog0_300`、`dog0_590` 無狗；`dog0_601` Dog1 在上緣約 (1168,80)、Dog2 在約 (2928,2217)，兩者對 (2048,1148.5) 點對稱、都在草地上。
- [x] [M5] **6 種道具**：`60 it<N>.png --set p1pos=1200,1000 --set p2pos=1800,1000 --set spawnitem=<N>@1200,1000`（N=0..5）→ 分別看到：P2 半側鏡頭放大至 2×、加速圖示、減速圖示、P1 暈眩、P1 秒數 = 5.0、P1 跳到 (1800,1000)；頭上漂浮文字正確。**實測**（改 `p2pos=1800,1100` 避免座標字重疊，加 `--debug-draw --shot-at 32`）六張依序：右半鏡頭 2× 且 P2 狀態列視野「2.9」、「對手視野縮小！」；「加速！」+ 加速「4.9」；「減速！」紅字 + 減速「5.0」；「暈眩！」+ 星星 + 暈眩「1.5」；「+5 秒！」、P1 5.0 / 30.0、時鐘圖示；「瞬移！」、P1 在 (1800,1100) 與 P2 重疊（被 P2 圖片蓋住）、瞬移圖示。
- [x] [M6] **瞬移道具不卡牆**：`40 tp.png --debug-draw --set p1pos=1200,1000 --set p2pos=983,1705 --set spawnitem=5@1200,980 --input "20:P2_DOWN:down"` → 第 30 幀左右撿到時 P2 在空中，P1 被放在 P2 落地點 (983,1912) 附近，腳底框不與任何牆重疊。**實測**（加 `--shot-at 32`）`tp_32`：P2 在空中 (983,1809)，P1 在 (983,1912)，兩處瞬移光圈、頭上「瞬移！」、狀態列瞬移圖示；`tp.png` P1 仍在 (983,1912)，腳底框 y 1884–1912 在立面底 1877.9 之下、沒有重疊。
- [x] [M2] **卡牆保險**：`5 stuck.png --debug-draw --set p1pos=983,1794`（紅磚立面牆內，世界 y 1708.6–1877.9）→ P1 被推到高台上 (983,1706)，腳底框未重疊。`40 stuckm.png --debug-draw --set p1pos=983,1794 --input "6:P1_LEFT:down"` → 角色能正常往左移動（x 808）。
- [x] [M6] **舍監**：`30 npc.png --set holder=1 --set p1pos=500,2000 --set npcpos=500,2000` → P1 暈眩、殼仍在 P1；`--shot-at 300`（P1 已恢復）P1 沒有再被暈（7 秒忽略）。**實測** `npc.png` P1 頭上暈眩星星、狀態列暈眩「1.5」、殼仍在 P1 頭上（0.5 秒）；第 300 幀（另跑 `300 npc300.png --debug-draw`）舍監腳底框貼著 P1，但 P1 沒有暈眩、殼仍在 P1（5.0 秒）。
- [x] [M6] **舍監追人**：`120 chase.png --debug-draw --set p1pos=500,2000 --set npcpos=1100,2000 --set p2pos=3500,1192` → 舍監往 P1 方向靠近（x 明顯小於 1100）。**實測**舍監約在 x 800（2 秒 × 150 px/s 直線靠近）。補測 `npcmap`（全圖第 600 幀）舍監在橘框（`npc_area`）內遊走。
- [x] [M3] **暫停**：`60 pause.png --set holder=1 --input "5:ESC:tap" --shot-at 6` → `pause_6` 與 `pause.png` 的 P1 秒數相同。
- [x] [M3] **HUD（基本）**：任一截圖中頭像、名字、持有秒數條、用時清楚。
- [x] [M4] **HUD（冷卻）**：`CooldownIcon` 冷卻扇形與剩餘秒數正確、使用中有亮框。**實測** `boost.png` 放大檢查：暗色扇形從 12 點鐘順時針蓋住 5/6、中央「5」；`wood_6`、`bob_10`、`mysw` 等使用中的大招圖示有黃色粗框；四角色圖示（木牆、吸人、隱形、衝刺）皆正確，按鍵提示 P1 F／G、P2 ,／.。
- [x] [M5] **HUD（狀態列）**：暈眩、加速、減速、視野、隱形圖示附剩餘秒數；+5 秒／瞬移顯示 1.5 秒。**實測** `hud.png`（P1 Bob 同幀撿減速、暈眩、+5 秒，P2 撿視野，P1 按加速）P1 狀態列：暈眩 1.4、加速 0.4、減速 4.9、視野 2.9、時鐘；左半鏡頭 2×、HUD 尺寸不變（Bob 被暈眩 → 隱形清除，符合 §3.7）。`hudinv.png`（Bob 隱形 + 瞬移道具）：隱形「4.4」＋瞬移圖示。已知：同一幀撿多個道具時漂浮文字會疊在一起（正常遊戲一次只會掉一個）。
- [x] [M5] **吸附中不能操作**（M4 程式審查 🟡1）：`--p1 roachy --p2 mystery 120 pulldash.png --debug-draw --set holder=2 --set p1pos=1200,1000 --set p2pos=1440,1000 --input "1:P2_RIGHT:tap;3:P1_A2:tap;64:P2_A2:tap" --shot-at 66` → P2 沒有大招姿勢與衝刺標記、大招不冷卻；最後殼在 P1、P2 暈眩。**實測**符合。
- [x] [M5] **技能圖畫在最上層**：`--p1 roachy 30 roachtop.png --set p1pos=1000,1000 --input "1:P1_A2:tap"` → 黃色範圍圈蓋在圍欄與石頭之上；`--p1 mystery 40 mystop.png --set p1pos=1000,895 --input "1:P1_UP:tap;5:P1_A2:tap"` → 紫色原點標記畫在圍欄之上。**實測**符合。
- [x] [M5] **冷卻秒數與按鍵提示分得開**：`stack.png`、`hud.png` 放大檢查：中央白色大字秒數（「5」「6」），按鍵 F／G 在右下角深色小方塊內，字小、黃色。
- [ ] [M6] **實機（組員 A）**：4 角色各玩一場，60 FPS 順暢、音效（搶奪、加速、狗叫、撿道具、瞬移、勝利）與 BGM 正常、兩人同時按多鍵不吃鍵。
- [x] [M6] 比對 proposal §5 每一條都有對應實作。**實測**見 M6 實作補充「proposal §5 對照」。

## 6. 風險、刪減順序與待決問題
- **R1 角色美術**：已確認（2026-11-22，`Conan`=Student、`Angel`=Roachy、`Heiji`=Bob、`Kid`=Mystery）。
- **R2 視野縮小**：驗收中招者的半側倍率、地圖邊界與 HUD 尺寸。
- **R3 Bob 隱形**：以兩側畫面驗收角色和隨身標記同步隱藏。
- **R4 地圖座標手抄**：靠 `--debug-draw` 校正；`rooftop.png` 是整張圖，角色走到矮牆「後面」時仍畫在牆前（遮擋不正確），先接受。
- **R5 大圖**：`assets/images/maps/campus/background.png` 4096×2304，部分舊顯示卡材質上限 4096 剛好可用；載入失敗就改純色草地。
- **R6 共用介面**：依賴 001 v2 介面（§3.0）；本計畫新增 ★ `src/ui/CooldownIcon`，PR 中標註。若實作時發現仍需改 `Character`／`Skill`，先改計畫再動手。
- **R7 `CrownGame` 過大**：以每種互動一個 private 函式、數值集中 `CrownConfig`、狗／舍監共用 `WanderingNpc` 控制。
- **R8 時程**：組員 A 已安排本計畫由 AI 在背景完成、003 由組員 A 親自做；兩者並行，互不阻塞。
- **刪減順序**（時間不夠時由上往下砍；M2、M3 與 proposal §5 明列的功能不砍）：
  1. 嘲諷表情
  2. 加速殘影
  3. 腳步聲
  4. `EffectSprite`（瞬移光、衝刺標記改成畫簡單圓形）
  5. `FloatingText`（改成只有 HUD 圖示）
  6. 開場倒數
  7. 草地背景（改純色）
- 待決：持殼 ×0.85、落地減速等，Demo 前依試玩調整（輕量流程）。

## 7. Demo 解說重點
- **多型一：技能**：「每個角色的大招是 `Skill` 的子類別，按 G 只呼叫 `skill->tryActivate()`；冷卻何時開始由子類別自己決定（木牆等牆消失、Bob 等隱形結束）。被暈眩時基底會通知每個技能 `onOwnerStunned()`，Roachy 的蓄力就是在這裡被中斷。」
- **多型二：道具**：「道具箱裡放一個 `ItemEffect` 指標，撿到時呼叫 `apply()`；6 種效果是 6 個子類別。」
- **多型三：NPC**：「狗和舍監都繼承 `WanderingNpc`，共用『走一步、撞牆換方向』；狗覆寫成隨機亂跑、碰到掉道具，舍監覆寫成追最近的玩家、碰到讓人暈眩。」
- **繼承鏈**：「`CrownPlayer → TopDownCharacter → Character → GameObject`：暈眩與狀態效果在 `Character`，4 方向走路在 `TopDownCharacter`，持殼與跳高台在 `CrownPlayer`。」
- **狀態效果疊加**：「效果記錄『種類＋來源』，加速技能和道具加速相乘；持殼時道具減速不生效，這是照舊作的平衡。」
- **介面**：「`CrownGame` 實作 `TopDownWorld::isBlocked()`，角色移動時問世界能不能走，地圖牆和木牆都在這裡判斷。」
- **碰撞**：「腳底小矩形 AABB，X、Y 分開移動所以能沿牆滑；衝刺每 8px 檢查一次避免穿牆；任何瞬移之後若卡在牆裡，會往 8 個方向找最近的空位。Bob 瞬移是位移技，只檢查目標點，所以能越過木牆這種薄牆，但保證不會卡進牆。」
- **高低差**：「高台是一個矩形、紅磚立面是牆；站在立面上緣按下就跳下，蝸牛殼掉在原地。」
- **雙視角**：「每幀更新一場遊戲，用兩個不同的鏡頭各畫一次，再各自裁在左半和右半。」
- **視野縮小**：「只把中招者的鏡頭放大，使那一側看見的地圖範圍縮小，HUD 保持原本大小。」
- **資料驅動**：「牆、高台、出生點在 `crown_rooftop.txt`，數值在 `CrownConfig`，調平衡不用改邏輯。」
- **與舊作的關係**：「玩法、數值與素材來自組員 A 自己的 Cocos 舊作（助教已同意），程式用 C++ 重新設計，沿用舊作的左右鏡頭，調整處在計畫標明。」

---

## 審查紀錄
<!-- 每一輪審查貼在這裡，格式見 docs/templates/review_template.md。撰寫 AI 修改後在每條意見下方回覆處理方式。 -->

### 第 1 輪審查

| 欄位 | 內容 |
|---|---|
| 審查者 | Claude 獨立子代理 |
| 日期 | 2026-11-22 |
| 判定 | 需修改 |

> 審查依據：`AGENTS.md`、`docs/workflow.md`、`docs/proposal/proposal.md`（含 main 更新）、`docs/design/crown.md`、計畫 001；並逐項對照舊作 `GameManager.ts`、`Crown.ts`、`SkillConfig.ts`、`Item.ts`、`Dog.ts`、`NpcController.ts`、`PlayerController.ts`、`FloorTrigger.ts`、`maps/rooftop.tmx`。
>
> **抽查結果正確的項目**：勝利 30 秒；撿殼 60／搶奪 80；被搶暈眩 3 秒、搶奪冷卻 3.5 秒；基本速度 300；持殼 ×0.85；加速 ×1.5／1 秒／冷卻 6 秒；大招冷卻 10 秒；木牆距離 150、持續 5 秒、暈眩 1.5 秒、再按收回、消失後才冷卻；Roachy 半徑 250、蓄力 1 秒、暈眩 2 秒、吸速 1200、按下即冷卻、蓄力時自身加速；Bob 120px／5 秒／2 次；Mystery 300px／0.5 秒／回程 1500、每步 8px 檢查牆；衝刺積分約 1.27 倍（4/π），新公式積分剛好 = D；狗速度 150、重生 5 秒、道具出現在 100px 內、6 種等機率；道具 0.5 秒後可撿；6 種效果的對象與數值；道具箱外觀 6 種共用同一張貼圖（`Single_Game.fire` 的 `itemTextures` 全是同一個 uuid）；舍監速度 150、暈眩 2 秒、自身冷卻 3 秒、同一玩家 7 秒內不再觸發、換方向 1.5–4.5 秒、不掉殼；跳下減速 ×0.5／1.5 秒；`rooftop.tmx` 是 64×36×32 = 2048×1152，`triggers` 有 16 個牆框，與 §3.3 一致；§3.11 列的來源檔都存在。

#### 檢查清單
- [x] 規則：只用 Allegro + C++、有 OOP（`Skill`／`ItemEffect` 多型清楚）、無抄襲風險（助教已同意沿用舊作，程式重寫、不解析 tmx、不寫轉換腳本）
- [x] 與 proposal 一致（§4 大招、§5 每一條都有對應實作；分割畫面改成共用鏡頭，符合 §5「雙人共用畫面」）
- [ ] 時程可行、沒有過度設計（類別多但都小，可接受；與 003 的先後順序要寫清楚，見 🟡4）
- [x] 檔案放在正確資料夾、命名符合 `AGENTS.md`（全部在 `src/games/crown/`，素材 snake_case）
- [ ] 不會破壞對方負責的模組；共用介面變更已說明（依賴 001 尚未提供的掛勾，見 🟡3）
- [x] 組員能在 Demo 時解釋（§7 很好）
- [ ] 驗收方式具體可檢查（有座標錯誤，見 🔴2）

#### 意見
1. 🔴 **玩家可能卡在牆裡出不來**（§3.6 Mystery、§3.7 `TeleportEffect`）。
   - Mystery 回程「穿牆」，又規定「回程中被暈眩就取消」。如果在穿牆途中被暈（例如撞上舍監，或對手的道具），角色會停在牆框裡；之後 `isBlocked()` 每一步都是 true，就永遠走不動。舊作靠 `pushOutOfObstacles()` 每幀把人推出來，本計畫沒有對應的機制。
   - `TeleportEffect`「位置設成對手位置」：如果對手正在跳下高台（空中、腳底在紅磚立面範圍內），撿道具的人會被放進立面牆裡。
   - 改法（寫進 §3.6、§3.7）：(a) 回程不能被暈眩打斷，或被打斷時直接回到原點標記；(b) 瞬移道具在對手空中時改用對手的落地點；(c) 在 `CrownPlayer` 加一個通用的保險：「若腳底框目前和牆重疊，就用 Bob 瞬移的同一套搜尋找最近的可站點」，並加一條驗收：對手空中時撿到瞬移道具，不會卡牆。
   - **回覆**：已修改：(a) Mystery 回程改為不可中斷：暈眩計時照算，但位移持續到原點才停（§3.7「與舊作不同處」）；(b) `TeleportEffect` 在對手空中時改用對手的落地點（§3.7 道具表）；(c) 新增通用卡牆保險 `CrownPlayer::resolveStuck()`，每幀更新後若腳底框與牆重疊，就在 8 個方向依 8–400px 找最近可站點（§3.4、§3.9 第 5 步）。驗收加「瞬移道具不卡牆」與「卡牆保險」兩項。
2. 🔴 **驗收指令有錯，照做會誤判失敗**（§5）。
   - 「碰撞」項的 `--set p1pos=1150,1700` 標的是「立面正下方」，但 §3.10 規定 `p1pos` 是**世界座標（原圖 ×2）**。紅磚立面在原圖 x 715–1438，等於世界座標 x 1430–2876；世界 x 1150 是原圖 575，在立面左邊的樓梯區，不在下方。應改為 `p1pos=2300,1700`（原圖 1150, 850）。
   - 「Mystery」項沒有指定面向和位置。角色預設朝下，出生點 `spawn_p1` 在原圖 y 820，離下方牆（y 908）只有 176 世界像素，衝刺 300px 一定撞牆，「位移約 300px」不會成立。請在指令中先 `1:P1_RIGHT:tap` 設定面向，並給一個右側淨空 ≥ 320px 的 `p1pos`（例如世界 `1000,1700`，請用 `--debug-draw` 確認）。
   - 請整份檢查：其他用到 `p1pos`／`npcpos`／`spawnitem` 的項目都改成具體的世界座標，不要再出現 `<殼旁>`、`<P1 位置>` 這類待填欄位（見 🟡6）。
   - **回覆**：已修改（§5 全面改寫）：碰撞改為 `p1pos=2300,1700`，並寫出預期停止的 y；Mystery 先 `1:P1_RIGHT:tap` 設定面向，位置 `1000,1700`（右側淨空），另加一條撞牆測試；所有 `p1pos`、`npcpos`、`spawnitem` 都改成具體世界座標。§3.3 地圖資料旁加註世界座標；也註明若地圖校正後座標改變，§5 要同步更新。
3. 🟡 **對 001 共用介面的隱含依賴要明列**（§3.1 開頭、R6）。本計畫需要：`Skill::onOwnerStunned()`（暈眩時中斷衝刺／隱形／蓄力）、`Skill::draw()`（蓄力圈、原點標記）、由子類別決定冷卻起算的 `startCooldown()`、持殼 ×0.85 的速度掛勾，以及同種狀態效果的疊加規則（加速技能 1 秒不能蓋掉道具加速 5 秒；落地減速 1.5 秒不能蓋掉道具減速 5 秒）。這些在 001 目前的草案中都沒有（已在 001 第 1 輪 🔴1、🔴2 提出）。請在本計畫列出依賴清單，並把 R6 的「目前判斷不需要」改成「依賴 001 第 1 輪修正後的介面」。
   - **回覆**：已修改：新增 §3.0「依賴 001（v2）的共用介面」，列出 `Skill` 與 `Character` 的掛勾、效果疊加規則、`MiniGame`／`GameResult`、除錯參數；R6 改成「依賴 001 v2 介面」，並標註本計畫新增 ★ `src/ui/CooldownIcon`。
4. 🟡 **和對打 003 的先後順序**（R8）：半成品影片（12/14，由組員 B 錄）要拍對打的走動／攻擊／死亡，proposal §14 也把對打核心排在 11/30 前、搶蝸牛殼核心排在 12/1 以後。請在 §1 或 R8 寫明：002 在 003 的核心完成後才開始，或 002 只先做步驟 1–6。也請列出步驟 7–11 的刪減順序（例如：嘲諷 → 加速殘影 → 腳步聲 → `EffectSprite` 改用文字），時間不夠時可以照著砍。
   - **回覆**：部分修改：依組員 A 裁示，本計畫由 AI 現在完成、003 由組員 A 之後親自做，兩者並行，所以不改成「003 完成後才開始」（§1「開發安排」、R8）。已採納「刪減順序」（§6），並依組員 A 追加要求把實作切成 M2–M6 五個可試玩里程碑，每個都附試玩清單（§4）。
5. 🟡 **與舊作規則不同的地方要標明是刻意的改動**（§3.6、§3.7；Demo 時講「重寫」，數值卻寫「舊作」，容易被追問）。
   - **Roachy**：舊作 `triggerAngelEffect()` 是「對手持殼 → 吸過來；對手沒持殼 → 只暈 2 秒不吸」，吸到距離 < 80 時**直接搶殼並讓對手暈 3 秒**（不受搶奪冷卻限制）；而且蓄力中自己被暈眩，計時**仍會繼續**。本計畫改成「一律吸過來並暈 2 秒」「被暈就失效」，符合 proposal §4 的文字。但請寫清楚吸到之後要不要直接搶殼：建議照舊作，吸到時直接搶，否則可能因搶奪冷卻而白吸，玩家會覺得是 bug。
   - **Mystery**：舊作**沒有自動回程**。原點標記 5 秒（`DASH_MARK_DURATION`）內沒按就消失、人留在衝刺終點、開始冷卻。「3 秒後自動回」是依 proposal §4 新增的，表格請標「新設計」。
   - **Bob**：舊作隱形期間每 0.5 秒在「完全可見」和「對手看不到」之間切換，並不是「對手畫面完全看不到」（§3.6 的描述不正確）。共用畫面可以直接沿用 0.5 秒交替的節奏，比 15%／每秒閃 0.1 秒更接近舊作手感。
   - **舍監**：舊作 `NpcController.updateChaseDirection()` 會**追最近的玩家**（玩家在區域內、且不在 7 秒忽略名單中時），不是純粹隨機走。本計畫刪掉了追人，舍監威脅會變很小。建議保留簡單版的追人：方向 = 指向最近玩家的單位向量，約 10 行，也能多一個「AI 移動」的評分點（proposal §11「NPC/狗 AI 遊走」）。若不做，請在 §2「不做」寫明。
   - **狗**：舊作開局 10 秒後才出現、每 10 秒換方向、重生在地圖邊緣隨機點；本計畫改成 2–4 秒換方向、在 `dog_spawn` 重生，屬於新設計，表格請註明。道具撿取距離舊作是 40，本計畫寫 50，也請註明。
   - **持殼減速**：舊作持殼 ×0.85 時**不再套用**道具減速（`handleMovement()` 用 `if (hasCrown) … else if (itemSlow)`）。本計畫要寫明兩者是否疊加。
   - **回覆**：已修改（§3.7，依組員 A「以舊作行為為準」的裁示）：Roachy 改照舊作，對手持殼才吸，吸到 < 80 直接搶殼（對手暈 3 秒、搶奪冷卻 3.5）；對手沒持殼只暈 2 秒；蓄力中被暈眩依組員 A 裁示中斷。Mystery 再查 `PlayerController.ts`：舊作是「標記 5 秒內再按 G 以 dashReturnSpeed 1500 回程、最後 50px 減速；到期則不回程；冷卻從開始回程起算」。本計畫照此實作，另外依 proposal §4「自動回到原位」把「到期不回程」改成「到期自動回程」，標【新設計】並寫理由。Bob 改成舊作的 0.5 秒交替，並更正對舊作的描述。舍監照舊作追最近玩家（區域內、不在忽略名單、撞牆後 1 秒不追）。狗照舊作：開局 10 秒出現、每 10 秒換向、邊緣隨機點生成（Dog2 點對稱）、邊緣重生、卡住 4 次重生。道具撿取距離改回 40。持殼 ×0.85 時不套用道具減速（照舊作），並寫明落地減速照常套用。其餘不同處都在「與舊作不同處」清單標【新設計】。
6. 🟡 **驗收細節**：
   - 「搶奪」項的 `--shot-at 240`：照規則，第 ~211 幀冷卻結束、P1 的暈眩也已解除，兩人仍重疊，殼會被 P1 搶回。請把預期寫成「殼回到 P1 頭上、P2 暈眩」。
   - 「Roachy」項的「第 70 幀已吸到」太剛好（蓄力 60 幀 + 吸附約 6 幀）。建議改成第 80 幀，並寫明 tap 發生在第 1 幀。
   - 「Student 木牆」要寫完整指令（面向、雙方座標、P2 的輸入）。
   - 「跳下高台」要給跳下帶上的具體座標。
   - **回覆**：已修改（§5）：搶奪的第 240 幀改為預期「殼回到 P1、P2 暈眩」；Roachy 改為第 1 幀 tap、第 80 幀檢查；Student 木牆、跳下高台都寫出完整指令與座標。
7. 🟡 **「撞到木牆會暈眩」的判定方式沒有寫**（§3.6 Student、§3.1 `WoodWall`）。`TopDownWorld::isBlocked()` 是 `const`，只回答能不能走，不能拿來觸發暈眩。請寫明判定方式，例如每幀在 `CrownGame::handleWoodWalls()` 檢查「對手腳底框往四周擴大 2px 後是否和木牆重疊，且該牆尚未觸發」。也請寫明木牆擋不擋放置者自己，以及斜向移動時面向怎麼決定（木牆要橫放還是直放）。
   - **回覆**：已修改（§3.7 木牆列）：由 `CrownGame::handleWoodWalls()` 每幀檢查「對手腳底框四周擴大 2px 後與木牆重疊、且該牆未觸發」→ 暈眩 1.5 秒並標記；放置者與對手都會被擋（同舊作，木牆是障礙物）；面向問題照舊作處理：木牆一律橫放，放在 `pos + facing()×150`（facing 可為斜向）。
8. 🟡 **`Dog` 與 `DormSupervisor` 的遊走邏輯重複**：兩者都是「隨機方向 + 定時換向 + 撞牆換向 + 碰到玩家觸發」。proposal §10 也寫了 `GameObject → … NPC`。建議抽出 `WanderingNpc : GameObject`（放在 `src/games/crown/`），提供 `wanderUpdate()` 與純虛擬的 `onTouchPlayer(CrownPlayer&)`，狗和舍監各自覆寫。程式碼更少，也多一個繼承與多型的展示點。
   - **回覆**：已修改：新增抽象類別 `WanderingNpc : GameObject`（`moveStep`、`chooseFreeDirection`、純虛擬 `think()` 與 `onTouchPlayer()`），`Dog` 與 `DormSupervisor` 繼承它（§3.1、§3.2、§7「多型三」）。
9. 🟢 R1 已解決（`Conan`=Student、`Angel`=Roachy、`Heiji`=Bob、`Kid`=Mystery 已確認，不用 `Kazuha`），請刪掉或改成「已確認」。§3.11 的 `CREDITS.md` 中，地圖／角色／狗／舍監／道具的繪者可直接填「吳是悅（已同意沿用，無限制）」，`rooftop.png` 是否含 AI 生成圖塊仍需確認。
   - **回覆**：已修改：R1 改為「已確認」；§3.12 的 CREDITS 繪者填「吳是悅（已同意沿用，無限制）」，`rooftop.png` 是否含 AI 生成圖塊仍標「待確認」。
10. 🟢 `VisionFog`：寫明遮罩 bitmap 只在建構時建立一次，挖洞後要用 `al_set_blender(ALLEGRO_ADD, ALLEGRO_ONE, ALLEGRO_INVERSE_ALPHA)` 把混色模式恢復成預設，並用 `al_set_target_bitmap` 切回 backbuffer，否則之後的 HUD 會畫錯。
   - **回覆**：已修改（§3.8）：寫明遮罩 bitmap 只在建構時建立一次，挖洞後用 `al_set_blender(ALLEGRO_ADD, ALLEGRO_ONE, ALLEGRO_INVERSE_ALPHA)` 恢復預設混色，並用 `al_set_target_backbuffer` 切回。
11. 🟢 HUD 的「角色頭像」沒有寫來源。建議直接寫用 `walk_down_0` 裁上半部，避免實作時再去找素材。
   - **回覆**：已修改（§3.10）：頭像 = `walk_down_0` 上半部裁切。
12. 🟢 §3.5「暈眩中、空中的玩家不能撿也不能搶」比舊作嚴格（舊作被暈的人仍可以碰別人搶殼）。這樣比較合理，標註「刻意改動」即可。
   - **回覆**：已修改（§3.6 表格）：標註為【新設計】並寫理由。

### 第 2 輪審查

| 欄位 | 內容 |
|---|---|
| 審查者 | Claude 獨立子代理（第 2 輪） |
| 日期 | 2026-11-22 |
| 判定 | 需修改 |

> 審查依據：`AGENTS.md`、`docs/workflow.md`、`docs/rules/project_rule.md`、`docs/proposal/proposal.md`、`docs/design/crown.md`、`Plan.md`、計畫 001 v2；抽查舊作 `PlayerController.ts`（`placeWall`、`isReturning`、`pushOutOfObstacles`）、`Crown.ts`。§5 每一條驗收都依 §3.3 的草稿座標與 60 FPS 幀數重算過一次。
> **組員 A 新裁示（2026-11-22，main 的 proposal §4 已改）**：Mystery 大招**照舊作**——衝刺 300px 並標記原點，5 秒內再按一次大招鍵以 1500 px/s 回原點，**逾時則留在原地、不回程**。本計畫的「到期自動回程」新設計不再採用（見 🔴1）。

#### 第 1 輪 🔴 逐條確認
| 第 1 輪 | 結果 | 本文對應位置 |
|---|---|---|
| 🔴1 玩家可能卡在牆裡 | ⚠️ 部分解決 | (a) Mystery 回程不可中斷（§3.7）、(b) `TeleportEffect` 對手在空中改用落地點（§3.7）、(c) 通用 `resolveStuck()`（§3.4、§3.9 第 5 步）都已寫進本文，驗收也加了 `tp`、`stuck` 兩項。但 (a) 與 (c) 組合後產生新的卡死情形，且木牆會卡住放置者，見本輪 🔴2、🔴3。 |
| 🔴2 驗收指令座標錯誤 | ✅ 大致解決 | 碰撞改 `p1pos=2300,1700`、預期 y≈1516（立面底 1488 + 28，重算正確）；Mystery 先 tap 右設定面向、位置 1000,1700；所有座標改成具體世界座標。仍有幾條數字或幀數不一致，列在本輪 🟡2–🟡4（不影響架構，屬修正驗收文字）。 |

第 1 輪 🟡／🟢 的回覆均可在本文找到對應修改（§3.0 依賴清單、`WanderingNpc`、舍監追人、狗照舊作、撿取距離 40、持殼不吃道具減速、木牆判定 `handleWoodWalls()`、`VisionFog` 恢復混色與目標、頭像來源、刪減順序、M2–M6 里程碑）。001 v2 §3.3 的介面與本計畫 §3.0 逐項比對一致。

#### 檢查清單
- [x] 規則：只用 Allegro + C++、有 OOP（`Skill`／`ItemEffect`／`WanderingNpc` 三組多型）、無抄襲風險
- [ ] 與 proposal 一致（Mystery 大招需依組員 A 新裁示改回舊作，見 🔴1）
- [x] 時程可行、沒有過度設計（有刪減順序；里程碑切法合理）
- [x] 檔案放在正確資料夾、命名符合 `AGENTS.md`（`CooldownIcon` 放 `src/ui/` 並標 ★）
- [x] 不會破壞對方負責的模組；共用介面變更已說明
- [x] 組員能在 Demo 時解釋（§7）
- [ ] 驗收方式具體可檢查（有會卡住或誤判的項目，見 🔴3、🟡1–🟡4）

#### 里程碑（M2–M6）確認
- 依賴順序正確：M2 地圖／移動／鏡頭 → M3 殼與勝負（最小可玩）→ M4 技能（Roachy 搶殼依賴 M3）→ M5 狗與道具 → M6 舍監、跳下高台、音效。需要「空中」狀態的驗收（`tp` 瞬移落地點、`jump`）與需要舍監的驗收（Roachy 被打斷）都正確標在 M6。
- 每個里程碑結束都能編譯並開來玩；試玩清單都是「做什麼 → 看到什麼」的具體描述。
- 例外：M3 的 HUD 驗收要求 M4／M5 才做的東西（🟡1）。

#### 意見
1. 🔴 **Mystery 大招要改回舊作行為**（組員 A 2026-11-22 新裁示；§1、§3.7 技能表與「與舊作不同處」、§4 M4 試玩清單 5、§5 Mystery 驗收、§6 待決）。
   - §3.7 技能表改為：衝刺 300px 並留標記 5 秒；**標記期間再按大招 → 以 1500 px/s 回原點（最後 50px 減速）；5 秒到期 → 標記消失、人留在原地不回程**；冷卻從開始回程起算，**未回程時從標記到期起算**（請對照舊作 `PlayerController.ts` 確認到期時的冷卻起點後寫明）。
   - 刪掉「與舊作不同處」的「【新設計】Mystery 自動回程」一條；§6「待決」裡的「Mystery 自動回程時間」一併刪除。
   - §5 Mystery 驗收改成兩條，例如：(a) 不按第二次：`--p1 mystery 400 mys.png … --input "1:P1_RIGHT:tap;5:P1_A2:tap" --shot-at 40` → `mys_40` x≈1305 且有標記；`mys.png`（第 400 幀，標記已到期）x 仍≈1305、標記消失、大招冷卻中。(b) 手動回程：`--input "1:P1_RIGHT:tap;5:P1_A2:tap;100:P1_A2:tap"`，`150` 幀 → x≈1005、HUD 大招冷卻中。
   - M4 試玩清單 5 改成「再按 G → 回到標記處；5 秒內不按 → 留在原地、標記消失」。
   - 此 worktree 的 `docs/proposal/proposal.md` §4 仍是舊文字（「自動回到原位」），請先把 main 合併進本分支，§1「原則」的對照依據才一致。
   - **回覆**：已修改（已合併 main）：§3.7 Mystery 改回舊作——標記 5 秒內再按大招以 1500 px/s 回程（最後 50px 減速），逾時標記消失、留在原地；冷卻從開始回程起算，未回程則從標記到期起算（已對照舊作 `dashMarkTimer` 到期時設 `dashCooldownTimer`）。刪除「自動回程」新設計與 §6 待決中的對應文字；§5 拆成「不回程」「手動回程」兩條；M4 試玩清單 5 同步。
2. 🔴 **回程穿牆 × 每幀 `resolveStuck()` 會讓 Mystery 永遠卡住**（§3.4、§3.7、§3.9 第 5 步）。衝刺後玩家在標記期間可自由走動（例如走樓梯下樓），回程是「直線回原點、會穿牆」；但 §3.9 第 5 步每幀對兩名玩家呼叫 `resolveStuck()`。回程中進入紅磚立面（世界厚約 278px）時，每幀前進 25px、立刻被 `resolveStuck()` 推回最近的牆外（多半是來的那一側），下一幀再進、再被推出……回程永遠到不了原點；而回程又「不可中斷」，玩家將一直無法操作。舊作也是如此處理：`PlayerController.update()` 在 `isReturning` 時提早 `return`，**不呼叫** `pushOutOfObstacles()`。
   - 改法：`resolveStuck()` 在「回程中」跳過（例如 `CrownPlayer` 提供 `isPassingThroughWalls()`，由 `MysteryDashSkill::isActive()`／回程旗標決定）；抵達原點後恢復。並在 §5 加一條驗收：衝刺後往下走到立面下方再按回程，最終回到原點、腳底框不與牆重疊。
   - **回覆**：已修改（§3.4）：新增 `CrownPlayer::isPassingThroughWalls()`，Mystery 回程中跳過 `resolveStuck()`（同舊作 `isReturning` 時提早 return），抵達原點後恢復；§5 新增「回程穿牆不卡住」驗收（從高台衝刺、走樓梯到下層、再回程穿過紅磚立面／樓梯柱）。
3. 🔴 **木牆會卡住放置者，M4 木牆驗收照寫會失敗**（§3.7 Student 列、§5 Student 木牆）。木牆 300×60 放在 `pos + facing()×150` 且「一律橫放」：面向左右時，木牆最靠近玩家的一端正好在玩家腳底中心（x 方向 150 − 150 = 0），與放置者腳底框（±25）重疊 25px。依現在的文字只有兩種結果：(a)「與其他物件重疊 → 放置失敗」若包含放置者，則面向左右時**永遠放不出來**，§5 驗收（P1 面向右、預期木牆中心 1155）失敗；(b) 若不包含，放置者腳底框一開始就在 `isBlocked()` 的木牆裡，軸分離移動每一步都被擋，放置者 5 秒動不了（`resolveStuck()` 只寫「牆」，不確定是否含木牆）。舊作 `placeWall()` 只檢查地圖障礙物；木牆在 `Obstacles` 底下，所以放置者是靠每幀 `pushOutOfObstacles()` 被推出去的。
   - 改法（擇一寫進 §3.7）：(i) 照舊作：放置檢查不含放置者，`resolveStuck()` 的「牆」明確包含木牆，放置者下一幀被推出；或 (ii) 放置時若與放置者重疊，把木牆沿面向再往外推到不重疊為止。並更新 §5 木牆驗收的預期位置（P1 位置或木牆中心）。
   - **回覆**：已修改（§3.4、§3.7 木牆列、§5）：採 (i) 照舊作：放置只檢查地圖牆、不含放置者；`resolveStuck()` 的「牆」明確定義為 `isBlocked()` 會擋的一切（地圖牆＋木牆），放置者下一幀被推出約 32px。§5 木牆驗收補上 P1 被推到 x≈968 的預期；M4 試玩清單同步說明。
4. 🟡1 **M3 的 HUD 驗收要求後面里程碑的功能**（§4 M3、§5）。M3 的 `CrownHud` 只有頭像、秒數條、用時，但標 [M3] 的「搶奪與冷卻」要求「HUD 暈眩圖示」，「HUD」項要求「冷卻扇形」（M4 `CooldownIcon`）與「狀態圖示剩餘秒數」（M5 狀態列）。照里程碑規則，AI 在 M3 會跑不過自己的驗收。建議：M3 版本只檢查暈眩星星；「HUD」項拆成 M3（秒數條）／M4（冷卻扇形）／M5（狀態圖示），或把暈眩圖示提前到 M3。
   - **回覆**：已修改（§5）：「HUD」拆成 M3（頭像、秒數條、用時）／M4（冷卻扇形）／M5（狀態列）三條；M3 的「搶奪與冷卻」只檢查暈眩星星。
5. 🟡2 **卡牆保險驗收的座標不在牆內**（§5 [M2] stuck）。立面牆在世界 y 1210–1488；`p1pos=2300,1550` 的腳底框 y 為 1522–1550，在立面**下方**、本來就沒有重疊，這條驗收不會測到任何東西。請改成牆內座標，例如 `p1pos=2300,1350`。
   - **回覆**：已修改（§5）：卡牆保險改為 `p1pos=2300,1350`（紅磚立面牆內）。
6. 🟡3 **`--shot-at` 幀數大於總幀數**（§5 [M5] 狗、狗首次出現）。`30 dog.png … --shot-at 340`、`300 dog0.png … --shot-at 590` 都在程式結束後才要存檔，001 §3.6 的「存完最後一幀即結束」會讓它們存不到。請把總幀數改成最大值，例如狗：`360 dog.png --shot-at 30`（第 30 幀狗消失、道具箱出現；第 360 幀已在邊緣重生）；首次出現：`700 dog0.png --set zoom=0.38 --shot-at 300,590`。
   - **回覆**：已修改（§5）：狗改為 `360 dog.png --shot-at 30`；首次出現改為 `700 dog0.png --shot-at 300,590`。
7. 🟡4 **其他驗收數字微調**：
   - 「加速不蓋掉道具」：道具 0.5 秒後才能撿（約第 31 幀撿到），5 秒到第 ~331 幀，第 150 幀剩約 **3.0 秒**而不是 2.5 秒。
   - 「搶奪與冷卻」：`--set holder=1` 直接給殼時**不可**啟動搶奪冷卻，否則第 1 幀 P2 搶不到、`steal_10` 失敗。舊作 `Crown.pickUp()` 撿取不設冷卻、只有搶奪設 3.5 秒；請在 §3.6 或 §3.11 寫明「撿取與 `holder=` 不啟動冷卻」。
   - 「舍監」的 `--shot-at 300` 寫「P1 仍在舍監旁」不保證成立（舍監忽略 P1 後會去追 P2，P2 出生點在 `npc_area` 內）；預期只需寫「P1 沒有再被暈」。
   - **回覆**：已修改：「加速不蓋掉道具」改為剩約 3.0 秒並寫出計算；§3.6 表格新增「撿起地上的殼、`--set holder=` 不啟動搶奪冷卻」（同舊作 `Crown.pickUp()`）；舍監驗收改為只寫「P1 沒有再被暈」。
8. 🟢 Bob 隱形時 HUD 狀態列要顯示「隱形」，但 §3.7 沒寫 `BobStealthSkill` 是否呼叫 `addEffect(Invisible, …)`；建議寫明用 `Invisible` 效果（來源 `"bob"`），HUD 與 `TopDownCharacter` 的透明度都讀它，避免兩處各自判斷。
   - **回覆**：已修改（§3.7 Bob 列）：`BobStealthSkill` 呼叫 `addEffect(Invisible, 5, 1, "bob")`，HUD 圖示與 `TopDownCharacter` 透明度都只讀這個效果（透明度依剩餘時間每 0.5 秒交替）；被暈眩時 `clearEffect(Invisible, "bob")`。

### 第 3 輪審查

| 欄位 | 內容 |
|---|---|
| 審查者 | Claude 獨立子代理（第 3 輪） |
| 日期 | 2026-11-22 |
| 判定 | 通過 |

> 審查依據：`AGENTS.md`、`docs/workflow.md`、`docs/proposal/proposal.md`（§4 Mystery 已是「逾時則留在原地」）、`docs/design/crown.md`、計畫 001（已核准）§3.3 `Skill`／`Character` 介面；抽查舊作 `PlayerController.ts`（`dashMarkTimer`、`isReturning`、`stun()`、大招按鍵處理）。§5 中與本輪修改相關的驗收（Mystery 三條、木牆、卡牆保險）依 §3.3 草稿座標與 60 FPS 重算。

#### 第 2 輪 🔴 逐條確認
| 第 2 輪 | 結果 | 本文對應位置 |
|---|---|---|
| 🔴1 Mystery 改回舊作 | ✅ 已解決 | §3.7 技能表：標記 5 秒內再按 → 1500 px/s 回程（最後 50px 減速）；逾時標記消失、留在原地；冷卻「開始回程時／未回程則標記到期時」，與舊作 `dashMarkTimer` 到期設 `dashCooldownTimer`、按下回程時設冷卻一致。「與舊作不同處」已無自動回程；§6 待決已刪；§4 M4 試玩 5、§5「不回程」「手動回程」同步；全文搜尋無殘留「自動回程」。不回程驗收：衝刺第 5–35 幀、標記到第 ~335 幀、第 400 幀冷卻剩 10 − 65/60 ≈ 8.9 秒，數字自洽。 |
| 🔴2 回程 × `resolveStuck()` | ✅ 已解決 | §3.4 新增例外段：`isPassingThroughWalls()` 為真（回程中）跳過 `resolveStuck()`，與舊作 `isReturning` 提早 return 相同；抵達原點後恢復，原點被木牆佔住時由恢復後的保險推出。§5 新增「回程穿牆不卡住」：重算第 280 幀從約 (1260,1600) 回程至 (1605,1100)，距離約 607px、每幀 25px，第 295 幀約在 (1473,1291)，確實在紅磚立面框（世界 x 1430–2876、y 1210–1488）內；約第 306–310 幀抵達，早於第 330 幀；標記期限（第 ~335 幀）也晚於第 280 幀。驗收可行。 |
| 🔴3 木牆卡住放置者 | ✅ 已解決 | 採第 2 輪改法 (i)：§3.7 木牆列寫明放置只檢查地圖牆、放置者與對手都被擋、面向左右時放置者下一幀被 `resolveStuck()` 推出；§3.4 把「牆」明確定義為 `isBlocked()` 會擋的一切（地圖牆＋木牆）。放置在第 2 步、推出在同一幀第 5 步，放置者不會有任何一幀被軸分離移動卡住。§5、M4 試玩 2 已同步。 |

**與 001 介面一致性**：`tryActivate()`／`protected canActivate()`（預設冷卻好且未暈眩）讓 Mystery 標記期間（尚未開始冷卻）可再按觸發回程；`protected startCooldown()` 支援四種冷卻起點；`onOwnerStunned()` 可中斷 Roachy 蓄力、Bob 隱形，並讓 Mystery 回程中忽略；`clearEffect(type, source)`、`StatusType::Invisible`、`effectProduct(type, skipSource)`、`isBlocked(feet, who)`、暈眩中仍呼叫 `updateControl()` 都存在於 001。002 不需修改共用 `.h`。

#### 檢查清單
- [x] 規則：只用 Allegro + C++、有 OOP（`Skill`／`ItemEffect`／`WanderingNpc` 三組多型）、無抄襲風險
- [x] 與 proposal 一致（§4 Mystery 與 proposal 新文字一致；§5 每項有對應）
- [x] 時程可行、沒有過度設計（M2–M6 可試玩里程碑 + 刪減順序）
- [x] 檔案放在正確資料夾、命名符合 `AGENTS.md`（素材路徑實作時對齊 main，見 🟢3）
- [x] 不會破壞對方負責的模組；共用介面變更已說明（只新增 ★ `src/ui/CooldownIcon`）
- [x] 組員能在 Demo 時解釋（§7）
- [x] 驗收方式具體可檢查（下列 🟡 為細節，實作時順手修即可）

#### 意見
1. 🟡 **Mystery 衝刺撞牆／衝刺中被暈的標記行為與舊作不同，未標【新設計】**（§3.7）。舊作衝刺撞牆時 `if (!hitWall) dashMarkTimer = …` 不設倒數；衝刺中被暈時 `stun()` 只停衝刺、也不設倒數——兩者都會讓標記「永久存在、冷卻永不開始直到回程」，屬舊作 bug。本計畫的「撞牆即停、標記照常 5 秒倒數」較合理，但依「與舊作不同處以舊作為準、刻意改動要標明」，請在「與舊作不同處」補一行【新設計】（修正舊作撞牆／被暈後標記不倒數的問題）。另寫明「衝刺中、回程中再按大招無效」（同舊作 `if (isDashing || isReturning) return`）。不影響架構與驗收。
   - **回覆（M4）**　§3.7「與舊作不同處」已補【新設計】一行，並寫明衝刺中、回程中再按大招無效；`MysteryDashSkill::activate()` 在 Dashing／Returning 狀態回傳 false。
2. 🟡 **木牆推出方向有平手，驗收預期可能不唯一**（§3.4、§5 Student 木牆）。第 1 幀 tap 右後 P1 x≈1005，木牆 x 1005–1305；若木牆碰撞框 y 以 `pos.y` 為中心（±30），在距離 32 時「往左」與「往上」兩個方向都可站，`resolveStuck()` 的 8 方向檢查順序決定結果，可能變成 (1005,≈1668) 而非 x≈968。另照算法往左應約 x≈973（1005 − 32）。建議實作時二擇一：(a) 規定 8 方向順序（例如優先「面向的反方向」），或 (b) 驗收改寫為「P1 腳底框不與木牆重疊、之後可自由移動」；並寫明木牆碰撞框相對 `pos + facing()×150` 的 y 範圍（`wood.png` 下半部對應哪一段）。
   - **回覆（M4）**　兩者都做：§3.7 寫明碰撞框以放置點為中心 y ±30、圖片底部對齊碰撞框底部，以及 `resolveStuck()` 的固定方向順序（右、左、上、下、四斜向，同距離先找到者優先）；§5 驗收改為「腳底框不與木牆重疊、之後可自由移動」並附實測 x 1173。
3. 🟢 素材路徑以 main 的 `assets/README.md` 為準（§3.12 已註明），實作時同步 §3.3 地圖檔中的 `background`／`outside` 路徑。
4. 🟢 「回程穿牆不卡住」驗收依賴左樓梯的實際位置（x≈1255 附近可上下）；M2 校正地圖後若樓梯座標不同，記得同步該條的 `--input` 幀數與 `mysx_275` 預期位置（§5 開頭已有同步原則）。

### M3 程式審查第 1 輪

| 欄位 | 內容 |
|---|---|
| 審查者 | Claude 獨立子代理（唯讀程式審查） |
| 日期 | 2026-12-08 |
| 審查對象 | commit `f9a2857`（`feat: M3 蝸牛殼搶奪、持有計時與勝負`） |
| 判定 | **通過**（無 🔴；🟡 建議可在 M4 前順手修） |

#### 檢查清單
- [x] 規則：只用 Allegro 5 + C++17 標準庫；`SnailShell : GameObject`、`CrownPlayer` 覆寫 `speedMultiplier()`／`headDecorationHeight()` 展示繼承與多型；無模板相似風險。
- [x] 與 proposal／002 M3 一致：撿殼 60 px、搶奪 80 px、被搶暈 3 秒、搶奪冷卻 3.5 秒（只有搶奪才啟動）、持殼 ×0.85 且略過 `"item"` 減速、暈眩者不能撿／搶、30 秒勝利 → 2 秒橫幅 → `finish()`、開場 3 秒倒數 + `countdown=0`、基本 HUD（頭像、名字、秒數條、閃爍小殼、mm:ss）。§3.11 的 `holder`／`p1time`／`p2time` 皆實作。
- [x] 沒有過度設計：三段 `Phase` enum + 每種互動一個 private 函式，對應 §3.9 更新順序。
- [x] 檔案位置與命名符合 `AGENTS.md`（新增 `SnailShell`、`CrownHud` 皆在 `src/games/crown/`，`#pragma once`，無 `using namespace`）。
- [x] 未改共用介面：`git diff aea3976 f9a2857 -- src/core src/entities src/ui src/scenes src/games/knitting src/games/fighting` 為空；`TopDownCharacter` 新增的 `headTopY()`／`alphaValue()`／`headDecorationHeight()` 在 crown 資料夾內。移除的 1／2 結算測試鍵只存在於 `CrownGame::updateGame`，`src/` 內已無其他 `ALLEGRO_KEY_1/2` 使用者；`InputManager` 的數字鍵除錯解析仍保留，不影響其他小遊戲與 `MiniGame` 暫停／Restart／結算流程。
- [x] 組員能在 Demo 解釋：殼的持有狀態只由 `SnailShell::giveTo()`／`drop()` 改，玩家端旗標同步；勝負判定只在 `updateHoldTime()`，進 `WinBanner` 後不再跑 `updatePlaying()`，所以只觸發一次。
- [x] 驗收可重現：`mingw32-make`（clean 後全量）與 `mingw32-make DEBUG=1`（刪除 crown 物件檔後重編）皆 0 warning；截圖實測見下。

**正確性逐項確認**
- 搶奪冷卻：`handleShell()`（`CrownGame.cpp:117`）在 `!shell.canBeStolen()` 時直接 return；撿起與 `holder=` 不呼叫 `startStealCooldown()`，符合 §3.6。
- 暈眩者不能撿／搶：撿殼與搶殼都檢查 `canTouchShell()`（= `!isStunned()`）；被搶者 `stun(3)` 後 3 秒內也無法立刻搶回，3.5 秒冷卻後才可。
- 持殼速度：`CrownPlayer.cpp:49` 實作與 §3.4 一致；作者 `speed.png` 實測 259/305 ≈ 0.85。
- 勝利只觸發一次：`startWinBanner()` 改 phase，`WinBanner` 只倒數 `bannerTimer`，`finish()` 本身也有 `finished` 防重入。
- Restart：`MiniGame::restart()` 建立全新 `CrownGame`，phase、秒數、殼位置全部重置，無殘留靜態狀態。
- `finish()` 資料：outcome、雙方角色、`elapsedSeconds`（只計 Playing 階段）、雙方持有秒數（上限夾到 30.0），用時由 `ResultScene` 顯示，與 §3.6 修訂一致。
- 指標／生命週期：`SnailShell::holderPlayer` 指向同一個 `CrownGame` 的 `players` 成員；`players` 宣告在 `shell` 之前，解構順序安全；`CrownGame` 由 `unique_ptr` 持有不會被搬移。

**審查者實測截圖**（`build/game.exe --screenshot crown ... --seed 1`，輸出 `build/rv3/`）：
- `240 steal.png --set countdown=0 --set holder=1 --set p1pos=1500,1000 --set p2pos=1550,1000 --shot-at 10,100`：`steal_10` 殼在 P2 頭上、P1 有暈眩圖示、HUD P1 0.0／P2 0.2；`steal.png` 殼回到 P1、P2 暈眩、HUD P1 0.5／P2 3.5。符合。
- `200 win.png --set countdown=0 --set holder=1 --set p1time=29.5 --shot-at 60`：`win_60` 橫幅「P1 搶到入住憑證！」、P1 30.0；`win.png` 為 ResultScene「Snail Scramble - P1 Wins!」，P1 持有秒數 30.0、P2 0.0、用時 0:00。符合。
- `10 pick.png --set countdown=0 --set p1pos=2048,1188`：殼在 P1 頭上，HUD P1 0.2 並閃小殼，P1 標記上移到殼上方。符合。
- `200 cd.png --input "1:P1_RIGHT:down" --shot-at 30,186`（不跳過倒數）：`cd_30` 中央「3」、P1 在出生點未動；`cd_186` 顯示「開始！」。符合。
- `60 g.png --input "1:P1_RIGHT:down;1:P2_UP:down"`（001 §5 原指令）：第 60 幀仍在倒數「3」、兩人未動（見意見 1）。

#### 意見
1. 🟡 **001 §5 的兩條搶蝸牛殼截圖驗收被新的開場倒數影響，照原指令已無法得到預期結果。**
   `docs/plans/001-core-framework.md:344-345` 的 `g.png`（P1 往右、P2 往上）與 `p2.png`（暫停期間沒動）都沒加 `--set countdown=0`；現在前 180 幀不能移動，實測 `g.png` 第 60 幀仍顯示「3」且兩人在出生點。程式行為正確（倒數是 002 §3.6 的新設計），只是回歸測試指令過期。
   - 建議：在 001 §5 這兩條補 `--set countdown=0`，或加註「M3 起搶蝸牛殼截圖一律加 `--set countdown=0`」。
   - **回覆（M4）**　001 §5 的 `g.png`、`p2.png` 已補 `--set countdown=0`，`p.png` 那條加註「需要移動的搶蝸牛殼截圖都加 `--set countdown=0`」。
2. 🟡 **倒數「3、2、1」與「開始！」正好蓋住開局的蝸牛殼。**
   `CrownHud.cpp:118` 把大字放在畫面正中央，而殼開局就在兩個視角的交界中央（`cd_30.png` 只看得到殼的一小角）。試玩清單第 1 項「倒數期間中央草地上有蝸牛殼（兩人畫面內側各見一半）」實際上看不清楚。
   - 建議：`drawCenterText()` 的 y 改成畫面上方約 1/3（例 `Game::SCREEN_H * 0.3f - 行高/2`），勝利橫幅維持置中即可。
   - **回覆（M4）**　已照建議改（`CrownHud.cpp` 的 `COUNTDOWN_Y_RATIO = 0.3`），勝利橫幅不變。`build/m4/cd.png`（不跳過倒數、第 30 幀）「3」在上方，中央的殼兩側各半顆清楚可見。
3. 🟡 **兩人同一幀都進入撿殼範圍時固定由 P1 撿到。**
   `CrownGame.cpp:120-126` 依 `players` 順序走訪，第一個符合就 `giveTo`；兩人從左右同時衝向殼時 P2 永遠吃虧（機率低，但 Demo 有可能被問「同時碰到算誰的」）。
   - 建議：改成「距離較近者優先」（兩人都在範圍內時比距離），或在 §3.6 註明「同幀平手 P1 優先」作為已知取捨。
   - **回覆（M4）**　改為距離較近者撿到（`CrownGame::handleShell()`），§3.6 表格補一列【新設計】。`build/m4/tie.png`（P1 距殼 57、P2 距殼 53，兩人相距 105 > 搶奪距離）→ P2 撿到；`tie2.png`（P1 較近）→ P1 撿到。
4. 🟢 **殼的持有狀態只有一個入口。** `SnailShell::giveTo()`／`drop()` 同步更新雙方 `holdingShell`，`CrownGame` 不會出現「兩人都以為自己持殼」的不一致；Demo 時可用來說明封裝。
5. 🟢 **流程用 `Phase` enum + `switch` 表達，比多個 bool 旗標清楚。** 倒數、遊戲、橫幅三段各自只做該做的事，§3.9 的「倒數中只更新倒數、橫幅中只更新橫幅計時」一目了然。
6. 🟢 **繪製排序擴充得自然。** `drawOrder` 改成 `vector<GameObject*>` 加 `stable_sort`，被持有的殼 `sortY = 持有者 + 0.01` 保證畫在持有者之後；M4/M5 加木牆、狗、道具箱只要放進同一個 vector。
7. 🟢 **005 程式審查第 1 輪 5 條 🟡 都已處理且有回覆。** 湖右端 `block`、缺底圖改純色草地（`CrownMap.cpp:131`，靠 64×64 替代圖尺寸判斷，註解已說明來源）、`CrownConfig::DEFAULT_*` 預設值、資料檔順序註解、先驗關鍵字再載圖。

### M4 程式審查第 1 輪

| 欄位 | 內容 |
|---|---|
| 審查者 | Claude 獨立子代理（唯讀程式審查） |
| 日期 | 2026-12-08 |
| 審查對象 | commit `173bf3a`（`feat: M4 加速與四角色大招、冷卻圖示（新增共用 src/ui/CooldownIcon）`） |
| 判定 | **通過**（無 🔴；🟡 1 條建議在 M5 前順手修） |

#### 檢查清單
- [x] 規則：只用 Allegro 5 + C++17 標準庫；`Skill` 五個子類別（`BoostSkill`、`WoodWallSkill`、`RoachPullSkill`、`BobStealthSkill`、`MysteryDashSkill`）覆寫 `activate()`／`update()`／`onOwnerStunned()`／`isActive()`／`draw()`，多型清楚；`WoodWall : GameObject`；無模板相似風險。
- [x] 與 002 M4 一致：加速 ×1.5／1 秒／冷卻 6 秒（按下起算）；木牆 300×60、中心 = 腳底 + 面向 ×150、橫放、只查地圖牆、5 秒、提早收回、每面牆暈一次、冷卻從牆消失起算；Roachy 蓄力 1 秒＋自我加速、半徑 250、未持殼暈 2 秒、持殼 1200 px/s 吸附、80 px 內直接搶殼並重設搶奪冷卻、被牆擋 0.3 秒放棄、冷卻按下起算；Bob 5 秒、0.5 秒交替、瞬移 120 px ×2、縮短 10 px 不進牆、被暈立即現形但次數保留、冷卻技能結束起算；Mystery 300 px／0.5 秒 sin 曲線（實測剛好 300）、每 8 px 查牆、標記一律倒數 5 秒、回程 1500 px/s 穿牆並跳過 `resolveStuck()`、回程不可中斷、冷卻從回程開始或標記到期起算。
- [x] 沒有過度設計：大招只有 `CrownPlayer` 建構子一個 `switch`（`CrownPlayer.cpp:33-46`），之後一律 `Skill*`；技能內部狀態用 `enum class State` 表達，好講解。
- [x] 檔案位置與命名符合 `AGENTS.md`：新檔在 `src/games/crown/`，共用元件只有 ★ `src/ui/CooldownIcon`；`#pragma once`、無 `using namespace`、常數 `UPPER_SNAKE_CASE`。
- [x] 未改其他共用介面：`git show 173bf3a --stat -- src/core src/entities src/scenes src/ui src/utils src/games/knitting src/games/fighting` 只有新增的 `src/ui/CooldownIcon.h/.cpp`；`Character`／`Skill` 未動。`CooldownIcon` 只依賴 Allegro 與 `UiDraw`，參數是圖片、冷卻比例、剩餘秒數、是否使用中、按鍵字、字型，不認識任何 crown 類別，003 對打 HUD 可直接用。
- [x] 組員能在 Demo 解釋：技能只透過 `CrownPlayer` 的幾個小工具（`canStandAt`／`tryStep`／`pushBy`／`setPulled`／`setSkillMoving`／`setPassingThroughWalls`）動玩家，`TopDownCharacter::canMoveByInput()` 改成虛擬函式讓 `CrownPlayer` 加上鎖定條件，都很直觀。
- [x] 驗收可重現：`mingw32-make clean` 後全量 `mingw32-make` 0 warning；`mingw32-make DEBUG=1` 全量 0 warning。

**正確性逐項確認**
- **冷卻起點**：Boost（`BoostSkill.cpp:19`）、Roachy（`RoachPullSkill.cpp:21`）按下；木牆在 `removeWall()`（`WoodWallSkill.cpp:45`，時間到與提早收回共用）；Bob 在 `skillTimer` 歸零（`BobStealthSkill.cpp:32`）；Mystery 在進入 Returning（`MysteryDashSkill.cpp:35`）或標記到期（`:55`）。放牆失敗、第三次瞬移、衝刺／回程中再按都回傳 false → 不冷卻、不顯示大招姿勢。與 §3.7 表格一致。
- **`onOwnerStunned()`**：由 `Character::stun()` 統一通知。Roachy 蓄力中 → 回 Idle 並清掉 `"roach"` 加速；吸附中 → `stopPull()`（清對手 `pulled`）。Bob → 只清 `Invisible/"bob"`，`skillTimer`、`teleportsLeft` 保留。Mystery 衝刺中 → `endDash()`（標記照常倒數）；回程中刻意不處理（不可中斷）。
- **Roachy 吸附中雙方被暈**：Roachy 被暈 → 停止、不搶殼；對手被暈 → 吸附照常（對手本來就不能動），抵達後 `stun(3)` 取較長者。吸附途中殼離開對手 → 下一幀 `stopPull()`。`pulled` 旗標的四個清除路徑（搶到、殼不見、卡住、Roachy 被暈）都經過 `stopPull()`，不會殘留。搶殼直接 `giveTo()` + `startStealCooldown()`，不受原冷卻限制，符合規格。
- **Bob 隱形單一來源**：可見性只由 `CrownPlayer::isInHiddenPhase()` 讀 `Invisible` 效果剩餘秒數推算（`CrownPlayer.cpp:99-106`），`CrownGame::buildDrawOrder()` 依觀看方決定半透明或略過，角色、頭上殼、星星、P 標記一起處理；`skillTimer` 只管技能時長與瞬移視窗，不影響可見性。瞬移用 `canStandAt()`（含世界邊界與木牆）逐次縮短，找不到不扣次數。
- **Mystery 回程**：`setPassingThroughWalls(true)` 讓 `resolveStuck()` 提早 return（`CrownPlayer.cpp:65`），抵達後 `clearMark()` 關掉，下一次 `resolveStuck()` 會把被木牆佔住的原點推開。回程中被暈不影響位移（`MysteryDashSkill.cpp:117`）。回程直線兩端都在世界內，不會出界。
- **木牆生命週期**：`CrownGame` 用 `vector<unique_ptr<WoodWall>>`，`push_back` 重新配置只搬 `unique_ptr`，`WoodWallSkill::wall` 指向的物件位址不變；牆只會被擁有它的技能 `kill()`，同時把 `wall` 設成 `nullptr`，`removeDeadObjects()` 在同一幀最後才 erase，所以技能不會持有懸空指標。`isBlocked()`／`handleWoodWalls()` 都跳過已 kill 的牆。解構順序（`woodWalls` 先於 `players` 解構）也安全：`WoodWall::placedBy` 參考在解構時不被使用。
- **Restart**：`MiniGame::restart()` 建立全新 `CrownGame`，技能、牆、`pulled`／`skillMoving`／`passingThroughWalls` 全部重建，無靜態狀態。

**審查者實測截圖**（`build/game.exe --screenshot crown ... --seed 1 --set countdown=0`，輸出 `build/rv4/`）：
- `[M4] 加速`：`boost.png` P1 在 (1798,1000)，HUD 加速圖示暗色扇形約 5/6、顯示「5」。符合。
- `[M4] Student 木牆`：`wood_90.png` P1 (1173,1000) 未卡牆、木牆 x 1205–1505、P2 停在 (1530,1000) 頭上有暈眩星星、大招圖示亮框。符合。
- `[M4] Roachy（持殼）`：`roach.png` 殼在 P1 頭上、P2 在旁暈眩、大招圖示「9」。符合。
- `[M4] Bob`（加 `--set holder=1`）：`bob_10.png` 左側 Bob、殼、P1 標記半透明，右側完全看不到 Bob 與殼。符合。
- `[M4] Mystery 回程穿牆`：`mysx_160.png` P1 (1236,1875) 在紅磚立面框內正在回程、原點紫色標記；`mysx.png` 回到 (1005,1650)、腳底框不與牆重疊、大招冷卻中。符合。
- 補測（意見 1）：`--p1 roachy --p2 mystery 100 pulldash.png --debug-draw --set holder=2 --set p1pos=1200,1000 --set p2pos=1440,1000 --input "1:P2_RIGHT:tap;3:P1_A2:tap;64:P2_A2:tap" --shot-at 66,75` → `pulldash_66` 被吸附中的 P2 擺出大招姿勢並在 (1389,1000) 附近留下衝刺標記，代表吸附中仍能發動大招。

#### 意見
1. 🟡 **被 Roachy 吸附中的對手仍可以用技能，與 §3.7「對手不能操作」不符。**
   `CrownPlayer::updateControl()`（`CrownPlayer.cpp:53-54`）讀技能鍵時沒看 `pulled`；`canMoveByInput()` 只擋方向鍵。實測 `pulldash_66` 被吸的 Mystery 能衝刺並留下標記（之後還能按回程穿牆脫離）；同理 Student 可在兩人中間放木牆擋住吸附（0.3 秒後放棄、不搶殼）、Bob 可瞬移拉開距離，等於可以反制原本「必定搶到殼」的大招。
   - 建議：`updateControl()` 在 `TopDownCharacter::updateControl(dt);` 後加 `if (pulled) return;  // 被吸附中不能操作（含技能）`，並在 §5 [M4] 加一條「吸附中按大招無效」的截圖驗收（可直接用上面的 `pulldash` 指令，預期 P2 沒有大招姿勢與標記、最後殼在 P1）。
   - **回覆（M5）**　已照建議修：`CrownPlayer::updateControl()` 在 `pulled` 時 return（方向鍵原本就鎖住，現在連 F／G 技能鍵也無效）。§5 新增「吸附中不能操作」驗收，`build/m5/pulldash_66.png` 被吸的 Mystery 沒有姿勢與標記、大招不冷卻，最後殼在 Roachy。🟢3（§3.1 表格改成 `WoodWallSkill` 計時）、🟢5（`PI` 改用 `ALLEGRO_PI`）一併處理；🟢2 木牆收回顯示姿勢維持現況（收回也是一次按鍵操作）；🟢4 已在 §7 補一句。
2. 🟢 **木牆「提早收回」也會顯示 1 秒大招姿勢。** `WoodWallSkill::activate()` 收回時回傳 true（`WoodWallSkill.cpp:23`），`CrownPlayer` 因此 `showUltPose()`。M4 實作補充寫「沒發動不顯示」，收回算不算發動可自行決定；若不想顯示，可讓 `activate()` 收回後回傳 true 但另用 `isActive()` 判斷，或接受現況並在試玩清單註明。
3. 🟢 **文件小落差：§3.1 表格仍寫 `WoodWall` 有「剩餘時間」。** 實作改由 `WoodWallSkill` 計時（M4 實作補充已說明理由），建議同步修 §3.1 那一列，Demo 時避免被問「表格和程式不一樣」。
4. 🟢 **Bob 瞬移只檢查目標點，可越過厚度 < 120 px 的障礙（木牆 60 px、圍欄）。** 符合 §3.7（只要求「不瞬移進牆」，舊作同樣行為），但 Demo 時可能被問到；建議在 §7 或 Demo 講稿補一句「瞬移是位移技，本來就能越過薄牆，只保證不卡進牆」。
5. 🟢 **`PI` 常數定義了兩次**（`MysteryDashSkill.cpp:12`、`CooldownIcon.cpp:11`）。可改用 Allegro 內建的 `ALLEGRO_PI`，少一個自訂常數。
6. 🟢 **木牆生命週期設計清楚。** 「技能持有借用指標 + `unique_ptr` 保持位址 + 只有擁有者能 `kill()` + 幀末統一移除」是 Demo 時很好講的物件所有權例子。
7. 🟢 **`CooldownIcon` 介面通用。** 只吃數值與圖片、不依賴 `Skill` 或 crown 類別，對打 HUD 用能量技能時傳 `cooldownRatio = 0` 也能畫；裁切前先 `al_transform_coordinates()` 換算座標，HUD 縮放時也正確。
8. 🟢 **M3 審查 3 條 🟡 都已處理且有回覆**（001 §5 補 `countdown=0`、倒數大字移到 30% 高度、同幀撿殼距離近者優先），程式與文件一致。

### M5 程式審查第 1 輪

| 欄位 | 內容 |
|---|---|
| 審查者 | Claude 獨立子代理（唯讀程式審查） |
| 日期 | 2026-12-08 |
| 審查對象 | commit `db2d64c`（`feat: M5 流浪狗、六種道具與狀態圖示`） |
| 判定 | **通過**（無 🔴；🟡 1 條請在 M6 寫 `DormSupervisor` 前處理） |

#### 檢查清單
- [x] 規則：只用 Allegro 5 + C++17 標準庫；`WanderingNpc`（抽象，`think`／`onTouchPlayer` 純虛擬）← `Dog`；`ItemEffect`（抽象，`apply`／`name`／`isGood` 純虛擬）← 6 個子類別；`ItemBox`、`FloatingText : GameObject`。多型清楚、無模板相似風險。
- [x] 與 002 M5 一致（逐項見下方「正確性」）；音效與「瞬移到空中對手的落地點」明確延到 M6，已寫在 M5 實作補充與程式註解。
- [x] 沒有過度設計：道具種類唯一 `switch` 在 `ItemEffect::create()`（`ItemEffect.cpp:18-26`），`createRandom()` 只呼叫它；`CrownGame::handleItems()` 只呼叫 `effect->apply()`。每個效果子類別 10 行左右，好講解。
- [x] 檔案位置與命名：新檔全在 `src/games/crown/`；`#pragma once`、無 `using namespace`、常數集中在 `CrownConfig`。
- [x] 共用介面：`git show db2d64c --stat -- src/core src/entities src/scenes src/ui src/utils src/games/knitting src/games/fighting src/main.cpp Makefile` 只有 `src/ui/CooldownIcon.cpp`（繪製細節），`CooldownIcon.h` 未動，公開介面不變；未碰組員 B 模組。
- [x] 素材：`background.png` 新舊版以 PyMuPDF 逐像素比對，尺寸同為 4096×2304 RGBA，**只有 384 個像素不同，範圍 x 1224–1247、y 1016–1047**（恰好 24×32 的那塊紅色），與 M5 實作補充一致。檔案變小只是重新壓縮。
- [x] 組員能在 Demo 解釋：`WanderingNpc::update()` = `think → moveStep → onBlocked` 三步、`ItemBox` 用 `unique_ptr` 持有效果、撿起時 `takeEffect()` 交出所有權，都是很直觀的講稿。
- [x] 驗收可重現：刪除 `build/obj`、`build/debug/obj` 後全量 `mingw32-make` 與 `mingw32-make DEBUG=1` 皆 **0 warning**。

**正確性逐項確認**
- **0.5 秒後才能撿／40 px**：`ItemBox::canPickUp()` 用 `age >= 0.5`（`ItemBox.cpp:16`）；`handleItems()` 用腳底中心距離 `< 40`，兩人都在範圍內取較近者（`CrownGame.cpp:306-332`）。
- **6 種效果**：Blind → 對手 `addEffect(Blind,3,1,"item")`；SpeedUp → 自己 `(SpeedUp,5,1.5,"item")`；SlowDown → 自己 `(SlowDown,5,1.5,"item")`；SelfStun → `stun(1.5)`；TimeBonus → `addHoldTime(5)` + HUD 閃時鐘；Teleport → `setPosition(對手位置)` + HUD 閃瞬移，當幀稍後 `resolveStuck()` 兜底。對象、數值、來源字串皆與 §3.7 相符。
- **持殼時道具減速不生效**：`CrownPlayer::speedMultiplier()` 持殼時 `effectProduct(SlowDown, "item")` 略過 `"item"`（`CrownPlayer.cpp:118-125`），`"ledge"` 仍會套用，符合 §3.4。
- **加速相乘、互不覆蓋**：技能來源 `"boost"`、Roachy `"roach"`、道具 `"item"`；`Character::addEffect()` 只合併「同種同來源」，`effectProduct()` 全部相乘。HUD 取 `effectRemaining()` 最長值顯示。
- **視野縮小**：`drawGame()` 只對身上有 Blind 的玩家那側鏡頭 ×2（`CrownGame.cpp:478-479`），HUD 在恢復單位矩陣後才畫，大小不變。
- **狗**：`dogTimer` 只在 `updatePlaying()` 倒數（開場倒數不算），到 0 → `releaseDogs()`：Dog1 `randomDogSpot()`（邊緣內縮 80 px、檢查狗腳底框 70×30、重試 20 次、失敗用殼出生點），Dog2 取 `center*2 - Dog1`，被擋則另取邊緣點；`--set dogpos=` 放出的狗不重放。每 10 秒 `setRandomDirection()`；撞牆 `chooseFreeDirection()`（12 次、24／90 px 都可站，否則反向）；連續沒移動地撞牆 4 次 → `appearAt(randomDogSpot())`。碰到玩家 → `spawnItemNear()`、消失、5 秒後邊緣重生。
- **`unique_ptr<ItemEffect>` 生命週期**：`takeEffect()` 把效果移到 `handleItems()` 的區域變數，`apply()`、`name()`、`isGood()` 都在同一個迴圈內用完才解構；箱子 `kill()` 後於 `removeDeadObjects()` 移除。
- **迭代中新增／刪除**：`handleItems()` 迭代 `itemBoxes` 時只會 push 到 `floatingTexts` 與 HUD `flashes`，不動 `itemBoxes`；`handleDogs()` 迭代 `dogs`（`std::array`）時才會 push `itemBoxes`；所有刪除都集中在幀末 `removeDeadObjects()`。沒有迭代器失效。
- **勝負**：`updateHoldTime()` 兩人都檢查 ≥ 30，+5 秒讓未持殼者達標也會勝利（`tb.png` 實測）。
- **Restart**：`MiniGame::restart()` 建立全新 `CrownGame`，狗、道具箱、漂浮文字、HUD 閃爍清單、`dogTimer`／`dogsReleased` 都重建，無靜態狀態。

**審查者實測截圖**（`build/game.exe --screenshot crown ... --seed 1 --set countdown=0`，輸出 `build/rv5/`）：
- `[M5] 狗`：`dog_30.png` 狗 0 已消失、P1 腳邊有道具箱（被腳擋住一半）。符合。
- `[M5] 狗首次出現`：`dog0_590.png` 無狗；`dog0_601.png`（全圖）上緣約 (1168,80) 與下緣約 (2928,2217) 各一隻，對 (2048,1148.5) 點對稱、都在草地上。符合。
- `[M5] 6 種道具`（N=0、5）：`it0_32.png` 只有右半鏡頭放大 2×，P2 狀態列視野圖示「3.0」，P1 頭上綠字「對手視野縮小！」，HUD 尺寸不變；`it5_32.png` P1 跳到 (1800,1100)、被 P2 圖蓋住，頭上「瞬移！」，P1 狀態列有瞬移圖示（無秒數）。符合。
- `[M5] 加速不蓋掉道具`：`stack.png`（第 40 幀按加速）第 150 幀 P1 狀態列加速圖示「3.0」、加速技能冷卻中央白色大字「5」、按鍵 F 在角落深色小方塊。符合，也確認 M4 回饋③。
- `[M5] +5 秒`：`tb.png` 為「P1 搶到入住憑證！」橫幅、P1 30.0 / 30.0、頭上「+5 秒！」、狀態列時鐘圖示。符合。

#### 意見
1. 🟡 **`WanderingNpc` 還不夠讓 `DormSupervisor` 只靠覆寫完成「限制在 `npc_area` 內」。**
   §3.7 要求舍監遊走時限制在 `npc_area` 內（碰到邊界反彈），但 `moveStep()` 只透過非虛擬的 `canStandAt()`（`WanderingNpc.h:36`、`WanderingNpc.cpp:28-35`）問 `isAreaBlocked()`，子類別無法把「走出 `npc_area`」也當成被擋。M5 實作補充寫「M6 的 `DormSupervisor` 只要覆寫 `think`、`onBlocked`、`onTouchPlayer`」並不完全成立；若在 `think()` 裡事後夾回位置，會繞過 `onBlocked()` 反彈與 `wallCooldown`。
   - 建議：把 `canStandAt()` 改成 `virtual`（`Dog` 不覆寫；`DormSupervisor` 覆寫為「基底可站 && 腳底在 `npc_area` 內」），撞到範圍邊界就自然走 `onBlocked()` 換方向，`chooseFreeDirection()` 的 24／90 px 檢查也會自動避開範圍外。M6 動手前改，並同步更新 M5 實作補充那句話。另外舍監追人需要讀兩名玩家，M6 記得在 `CrownGame` 加一個公開的 `player(i)`（或 `players()`）存取函式。
   - **回覆**（M6）：已修改。`WanderingNpc::canStandAt()` 改 `virtual`，`DormSupervisor` 覆寫為「基底可站 && 腳底在 `npc_area` 內」，走出範圍就走 `onBlocked()`；`CrownGame::player(index)` 新增；M5 實作補充那句話已更新。
2. 🟢 **M6 加入「空中」狀態時，`handleDogs()`／`handleItems()` 要跳過空中的玩家。** §3.5 寫空中「不碰撞、舍監與狗不會碰到」；目前兩個函式都沒有條件（`CrownGame.cpp:293-332`），M5 尚無空中狀態所以正確，M6 別漏掉（可沿用 `canTouchShell()` 的同類判斷，或另寫 `canTouchObjects()`）。
   - **回覆**（M6）：已處理。新增 `CrownPlayer::canTouchObjects()`（空中為 false），`handleDogs()`、`handleItems()`、`handleSupervisor()`、木牆碰撞都先檢查；`canTouchShell()` 也加上空中判斷。
3. 🟢 **Bob 隱形時撿道具，漂浮文字會在對手那側畫出來，等於短暫暴露位置。** `FloatingText` 在 `drawWorld()` 對兩側都畫（`CrownGame.cpp:421`）。舊作與計畫都沒規定；若想更一致，可讓 `FloatingText` 記住是誰撿的，`viewer` 是對手且該玩家正在隱形段時略過。屬可選的細節，不影響驗收。
   - **回覆**（M6）：已處理。`FloatingText` 與新的 `EffectSprite` 記住 `ownerIndex`，`CrownGame::isHiddenFrom()` 在 Bob 隱形段略過對手側的繪製。
4. 🟢 **暈眩中的玩家可以撿道具箱，但不能撿殼。** §3.6 只對殼明訂「暈眩中不能撿」，道具沒寫，現況（暈眩中走不動、但被推／被吸經過時仍會撿到）可接受；若組員 A 試玩覺得怪，`handleItems()` 加 `player.isStunned()` 判斷即可。建議在 Demo 講稿備一句「殼要能主動搶，所以暈眩不能撿；道具是踩到就觸發」。
5. 🟢 **`ItemEffect` 子類別的 `#include "games/crown/CrownGame.h"`** 在 `BlindEffect`、`SpeedUpEffect`、`SlowDownEffect`、`SelfStunEffect` 用不到 `game`，可省略以減少重新編譯範圍；不影響正確性。
   - **回覆**（M6）：已移除這四個檔案多餘的 `CrownGame.h` include。
6. 🟢 **所有權設計好講解**：`ItemBox` 持有 `unique_ptr<ItemEffect>` → 撿起時 `takeEffect()` 交出 → 用完自動釋放；物件一律「先 `kill()`、幀末統一移除」，和 M4 木牆同一套規則，Demo 可以一起講。
7. 🟢 **M4 審查 🟡1 與 3 個試玩回饋都已正確處理**：`pulled` 時 `updateControl()` 提早 return（`CrownPlayer.cpp:51`）；技能地面圖移到所有世界物件之後畫；`CooldownIcon` 秒數白色放大 1.6 倍、按鍵提示改成角落深色小方塊黃字（只改 `.cpp`）；底圖只改那 384 個紅色像素；`PI` 改用 `ALLEGRO_PI`。

### M6 程式審查第 1 輪（含合併前檢查）

| 欄位 | 內容 |
|---|---|
| 審查者 | Claude 獨立子代理（唯讀程式審查） |
| 日期 | 2026-12-08 |
| 審查對象 | commit `d915bbd`（`feat: M6 舍監、跳下高台、BGM 音效與收尾`）＋整條分支對 `origin/main`（`5fb1379`）的合併前檢查 |
| 判定 | **通過**（無 🔴；🟡 2 條建議在開 PR 前順手修，都是幾行內的小改） |

#### 檢查清單
- [x] 規則：只用 Allegro 5 + C++17；`DormSupervisor : WanderingNpc` 覆寫 `think()`／`onBlocked()`／`onTouchPlayer()`／`canStandAt()`（M5 🟡1 已改 `virtual`），`EffectSprite : GameObject`，多型清楚；無模板相似風險。
- [x] 與 002 M6 一致（逐項見下方「正確性」）；§6 刪減清單一項都沒砍。
- [x] 沒有過度設計：跳下只有 `startJump()`／`updateJump()` 兩個函式＋三個成員；光效一個 `addEffectSprite()` 入口；隱形遮蔽統一走 `isHiddenFrom()`。
- [x] 檔案位置與命名：新檔 `DormSupervisor`、`EffectSprite` 都在 `src/games/crown/`，`#pragma once`、常數集中在 `CrownConfig`。
- [x] 共用介面：`git show d915bbd --stat -- src/core src/entities src/scenes src/ui src/utils` 為空，M6 沒改任何共用檔；改到的 `TopDownCharacter.h`（`currentFrame()` 移到 protected）、`WanderingNpc.h`（`canStandAt()` 改 virtual）屬 crown 內部。
- [x] 組員能在 Demo 解釋：舍監「三個計時器只往下數 → 基底 think/走一步/撞牆」、跳下「pos 是地面位置，高度只在畫圖時加」都好講。`CrownPlayer::draw()` 暫時改 `pos` 再還原（`CrownPlayer.cpp:166-170`）是唯一比較「技巧性」的地方，註解已說明。
- [x] 驗收可重現：刪除 `build/obj`、`build/debug/obj` 後全量 `mingw32-make` 與 `mingw32-make DEBUG=1` 皆 **0 warning**。

**正確性逐項確認**
- **舍監**：只追「在 `npc_area` 內（腳底點）、不在忽略名單」的最近玩家（`DormSupervisor.cpp:67-81`）；`canStandAt()` 加上範圍限制，走出範圍＝撞牆 → `onBlocked()` 換方向、`wallPause` 1 秒不追（`:84-93`）；`handleSupervisor()` 只碰「不在空中、沒暈眩、`canTouch()`」的玩家（`CrownGame.cpp` `handleSupervisor`），`onTouchPlayer()` 暈眩 2 秒、不動殼、自身 3 秒冷卻、該玩家 7 秒忽略、打擊音效。同一幀碰到一人就 return。符合 §3.7。
- **跳下高台**：`updateControl()` 空中時只跑 `updateJump()` 並 return（不能操作、不能用技能）；`Character::update()` 暈眩中也呼叫 `updateControl()`，所以暈眩中照樣落地。`canTouchShell()`／`canTouchObjects()` 空中為 false → 不撿殼、不被搶（搶奪要 `other.canTouchShell()`，持殼者起跳時殼已掉）、狗、道具、舍監、木牆（放置與接觸）都跳過；`resolveStuck()` 空中跳過。殼掉在起跳點上方 25 px（`startJump`）；落地 `addEffect(SlowDown,1.5,2,"ledge")`，`speedMultiplier()` 持殼時只略過 `"item"`，所以 `"ledge"` 持殼也生效。
- **瞬移道具**：`TeleportEffect` 用 `opponent.landingPoint()`，空中時是 `(x, jumpLandY)`。
- **暫停**：`MiniGame::update()` 暫停時不呼叫 `updateGame()`，跳躍計時、殘影、嘲諷、腳步聲計時、舍監全部停住；已在播的單發音效本來就很短，BGM 繼續播（與其他場景一致）。
- **音效**：全部經 `game.audio().playSfx()`／`playBgm()`，受設定與暫停選單音量控制。
- **Restart**：`MiniGame::restart()` 建新 `CrownGame` → `onEnter()` 呼叫 `playBgm(crown_game.ogg)`，`AudioManager::playBgm()` 遇到同一首直接 return，不會疊加或重頭播。
- **載入失敗**：圖片缺檔 `ResourceManager::bitmap()` 回洋紅色替代圖（舍監、嘲諷不會拿到 null）；`playSfx()` 對 null sample 直接 return；BGM 失敗只印訊息。不會 crash。

**審查者實測截圖**（`build/game.exe --screenshot crown ... --seed 1 --set countdown=0`，輸出 `build/rv6/`）：
- `[M6] 跳下高台`：`jump_12.png` P1 腳底 (983,1800) 在立面中段、地上有影子、HUD 秒數停在 0.0（殼已掉在高台邊緣，被空中的 P1 圖片擋住）；`jump.png` P1 落在 (983,1940)，狀態列減速「0.4」，殼在高台邊緣。另因舍監範圍上緣就在落地點，舍監碰到 P1 → 也有暈眩圖示（規則內，見 🟢3）。符合。
- `[M6] 舍監`：`npc.png` P1 暈眩 1.5、殼仍在 P1 頭上、持有 0.5 秒。符合。
- `[M6] 舍監追人`：`chase.png` 第 120 幀舍監已從 x 1100 往 P1 (500,2000) 靠近。符合。
- `[M6] 瞬移道具不卡牆`：`tp_32.png` P2 在空中 (983,1809)，P1 被放到落地點 (983,1912)，有青色光圈、頭上「瞬移！」、狀態列瞬移圖示，腳底框在立面下緣以下。符合。
- 審查者加測 `roachair`（見 🟡1）：Roachy 在空中時搶到殼。

#### 意見
1. 🟡 **Roachy 大招可以在空中搶到殼，違反 §3.5「空中不能撿殼」。**
   Roachy 蓄力（`Charging`）時不算 `skillMoving`，所以可以在蓄力最後 0.4 秒內跳下；蓄力結束時 `finishCharge()` 仍開始吸附，`updatePull()` 在距離 < 80 時直接 `game.shell().giveTo(player)`（`RoachPullSkill.cpp:60-64`），沒有檢查 Roachy 自己是否在空中。實測：`--p1 roachy --p2 student --set holder=2 --set p1pos=983,1705 --set p2pos=983,1960 --input "1:P1_A2:tap;45:P1_DOWN:down"` → 第 64 幀 Roachy 腳底 (983,1869) 仍在空中，P2 已被搶（暈眩 3.0）。
   - 建議：`updatePull()` 的搶殼條件改成 `dist < ROACH_GRAB_RANGE && player.canTouchShell()`（空中就繼續吸、落地後再搶；`canTouchShell()` 也含「沒暈眩」，而 Roachy 暈眩時本來就會 `stopPull()`）。一行修完，Demo 可講「所有拿殼的路徑都問同一個 `canTouchShell()`」。
2. 🟡 **Roachy 吸到身邊搶殼時沒有打擊音效。** M6 試玩清單 3「搶奪……都有音效」；`CrownGame::handleShell()` 一般搶奪會播 `SFX_HIT`，但 `RoachPullSkill::updatePull()` 的搶殼分支（`RoachPullSkill.cpp:60-66`）沒有。
   - 建議：在 `game.shell().giveTo(player);` 後加 `game.audio().playSfx(CrownConfig::SFX_HIT);`（記得 `#include "core/AudioManager.h"`）。
3. 🟢 **舍監範圍上緣緊貼跳下高台的落地點**（`crown_rooftop.txt` 的 `npc_area`），舍監又會追最近的人，所以跳下來常常一落地就被舍監暈 2 秒（`jump.png` 就是這樣）。規則上正確，但試玩時請組員 A 感受一下是否太常發生；若覺得太懲罰，把 `npc_area` 上緣往下移 60～100 px 即可，不用改程式。
4. 🟢 **舍監被放到 `npc_area` 外會卡住不動**：開局用 `findFreeSpot(npc_area 中心)`（`CrownGame.cpp:44`）只檢查牆、不檢查範圍；`--set npcpos=` 也沒檢查（`:201-208`）。範圍外時 `canStandAt()` 每個方向都 false，`chooseFreeDirection()` 只會一直反向。目前中心點可站、實際不會發生；可在 `placeAt()` 註解寫明「必須在 `npc_area` 內」即可。
5. 🟢 **嘲諷在暈眩中也能按**（`CrownPlayer.cpp:90` 沒檢查 `canMoveByInput()`）。純裝飾、不影響勝負，可保留；Demo 若被問可說「被打暈也能嘲諷是刻意的趣味」。
6. 🟢 **`Plan.md` 002 那一列少一個頓號**：「…`src/ui/CooldownIcon`）M5（…」應為「…）、M5（…」。合併時反正要手動處理 `Plan.md` 衝突，可一起改。
7. 🟢 **M5 審查意見都已落實**：🟡1（`canStandAt()` virtual＋`player(i)`）、🟢2（空中跳過狗／道具）、🟢3（`ownerIndex`＋`isHiddenFrom()`，Bob 隱形時對手側不畫他的字與光）、🟢5（移除 4 個多餘 include）皆確認。

#### 合併前檢查（對 `origin/main` = `5fb1379`，merge-base `1bf1599`）
1. **共用檔案差異**：`git diff origin/main...HEAD --stat` 共 71 檔、+4262／−240；其中 `src/core src/entities src/scenes src/ui src/utils src/main.cpp Makefile` **只有新增的 `src/ui/CooldownIcon.h/.cpp`**（M4 已標註 ★共用），沒有修改任何既有共用檔；`src/games/fighting`、`src/games/knitting` 未動。main 這段期間在共用區只改了 `src/core/DebugOptions.cpp`（2 行）與 `src/scenes/SceneFactory.cpp`（接上 `FightingGame`），和分支不重疊。→ 不會破壞 fighting／knitting 或共用流程。
2. **衝突**（`git merge-tree --write-tree origin/main HEAD`，未在 worktree 內 merge）：只有 **3 個文件**衝突，**程式碼零衝突**：
   - `HANDOFF.md`：兩邊都改了交接內容 → 以 main 版為準（main 的是較新的 session 交接），再視需要補一行 M6 狀態。
   - `Plan.md`：計畫清單表格 002–005 列 → 保留 main 的 003／006／007 列，002 列用分支版（含 M6 完成）、004／005 列用分支版。
   - `docs/design/fighting.md`：分支上的舊同步（`2c06db5`）與 main 的對打設計更新衝突 → **整份取 main 版**（`git checkout --theirs`／`origin/main` 那份；fighting 由 main 維護）。
   - 另以 `git archive` 取出合併後的樹在暫存資料夾全量編譯：**0 warning、0 error**；`--screenshot crown` 與 `--screenshot fighting` 都能正常啟動並出畫面。
3. **素材**：merge-base 之後 main **沒有改任何 `assets/`**，所以 `background.png`、三個轉 16-bit 的 wav（`click_scifi`、`punch`、`skill_boost`）、`assets/CREDITS.md`、`assets/README.md` 都不會衝突。提醒：main 的計畫 007（對打音效）之後若要用 `punch.wav` 等檔，合併後拿到的就是 16-bit 版本，對打那邊也能正常載入；007 實作時新增音效請沿用 `CREDITS.md` 新分好的兩列（Mixkit／舊作待確認），避免同一列兩邊同時改。
