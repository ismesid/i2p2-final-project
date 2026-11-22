# 002 — 搶蝸牛殼（俯視角）完整移植

| 欄位 | 內容 |
|---|---|
| 狀態 | 已核准（2026-11-22，AI 第 3 輪審查通過，依組員 A 授權） |
| 負責組員 | 組員 A |
| 撰寫 AI | Claude |
| 建立日期 | 2026-11-22 |
| 核准日期 | 2026-11-22（依組員 A 2026-11-22 對話授權） |
| 對應 proposal 章節 | §4 角色（搶蝸牛殼大招）、§5 搶蝸牛殼、§8 音樂、§9 操作、§10 架構（`Skill`、`ItemEffect` 多型）、§11「NPC/狗 AI」 |
| 前置計畫 | 001 核心框架（v2 介面，見 §3.0） |
| 修訂 | v2（2026-11-22）：依第 1 輪審查與組員 A 裁示修改，回覆見文末 |

> 左右雙視角、Bob 的分側可見性與視野縮小改動見 [004 顯示與結算增補](004-fullscreen-crown-views.md)，已於 2026-11-22 核准。M2 開工前依 004 §3.4 同步受影響段落。

## 1. 目標
依 proposal §5，用 Allegro + C++ 重寫組員 A 舊作 *King of the House* 的雙人搶蝸牛殼，取代 001 的 `CrownGame` stub。做完之後：
- 兩名玩家在清大宿舍屋頂（紅磚牆、女兒牆、樓梯間、高台）上搶蝸牛殼，**持有累積 30 秒**者獲勝，進入共用 `ResultScene`。
- 碰觸持有者即搶走，被搶者**暈眩 3 秒**，搶奪後 **3.5 秒冷卻**；從高台**跳下會掉落蝸牛殼**。
- 4 角色共通**加速**（1.5 倍、1 秒、冷卻 6 秒）+ 各自**大招**（冷卻 10 秒）。
- **兩隻流浪狗**亂跑，碰到會掉出道具箱，隨機 **6 種效果**；**舍監**會追最近的玩家，碰到會暈眩 2 秒。
- HUD 顯示雙方持有秒數、技能冷卻、狀態效果圖示；**雙人共用鏡頭**跟隨兩人中點並自動縮放。
- BGM 與音效；ESC 暫停（001 的 `PauseMenu`）。

### 開發安排（組員 A 2026-11-22 決定）
001（M1）完成後由 AI 接著完成本計畫；003（對打核心）由組員 A 之後親自實作，兩者不互相等待。本計畫切成 **M2–M6 五個可試玩里程碑**（§4），每個里程碑完成就停下讓組員 A 實機試玩；M2–M3 為核心（完成即最小可玩版），M4–M6 為技能、道具、NPC 與收尾。時間不夠時依 §6「刪減順序」砍。

### 原則：與舊作的關係
**數值與規則以舊作實際行為為準**（`reference/crown-cocos/assets/scripts/`）。因為「分割畫面 → 共用畫面」或「避免卡牆」而必須不同的地方，在表格中標 **【新設計】** 並寫理由。

## 2. 範圍
- **要做**：屋頂地圖（自訂文字資料）、牆壁碰撞、高台與跳下、蝸牛殼撿取／搶奪／計時／勝負、5 種技能（加速 + 4 大招）、2 隻狗、道具箱 + 6 種 `ItemEffect`、舍監（追人）、HUD、共用鏡頭、視野縮小遮罩、卡牆保險、開場倒數、勝利橫幅、BGM／音效、`--set` 除錯選項、`CooldownIcon`（001 移過來）。
- **小幅加分（可刪，不寫進 proposal）**：H／`/` 嘲諷表情（沿用舊作，冷卻 2 秒）、加速殘影。
- **不做**：分割畫面、小地圖、畫面外指示器（共用鏡頭兩人一定在畫面內）、舊作的泳池減速區、草地裝飾物（湖、樹、鳥）、腳印與塵土粒子、線上連線、排行榜寫檔（B 的 `SaveManager` 讀 `GameResult.elapsedSeconds` 即可）。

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
| `CrownMap.h/.cpp` | `CrownMap` | 讀 `assets/data/crown_rooftop.txt`；牆、可活動範圍、高台、跳下帶、出生點、舍監範圍；`wallBlocks(rect)`、`isUpper(pos)`、`ledgeAt(feet)`、`randomEdgePoint(random)`、`findFreeSpot(pos, isBlockedFn)` |
| `CrownPlayer.h/.cpp` | `CrownPlayer : TopDownCharacter` | 持殼、持有秒數、跳下高台（空中）狀態、被吸附狀態；依角色建立技能；覆寫 `speedMultiplier()`；卡牆保險 `resolveStuck()` |
| `SnailShell.h/.cpp` | `SnailShell : GameObject` | 在地上或被誰持有、搶奪冷卻；`drop(pos)`、`giveTo(player)`；畫在地上或持有者頭上 |
| `BoostSkill.h/.cpp` | `BoostSkill : Skill` | 共通加速 |
| `WoodWallSkill.h/.cpp` | `WoodWallSkill : Skill` | Student 大招 |
| `WoodWall.h/.cpp` | `WoodWall : GameObject` | 木牆本體：碰撞框、剩餘時間、擁有者、「已撞暈過對手」旗標 |
| `RoachPullSkill.h/.cpp` | `RoachPullSkill : Skill` | Roachy 大招 |
| `BobStealthSkill.h/.cpp` | `BobStealthSkill : Skill` | Bob 大招 |
| `MysteryDashSkill.h/.cpp` | `MysteryDashSkill : Skill` | Mystery 大招 |
| `ItemEffect.h/.cpp` | `ItemEffect`（抽象） | `apply(picker, opponent, game)` 純虛擬、`name()`；`static createRandom(Random&)`、`static create(int type)`（除錯用） |
| `BlindEffect`、`SpeedUpEffect`、`SlowDownEffect`、`SelfStunEffect`、`TimeBonusEffect`、`TeleportEffect`（各自 `.h/.cpp`） | `… : ItemEffect` | 6 種效果（§3.7） |
| `ItemBox.h/.cpp` | `ItemBox : GameObject` | 地上道具箱：持有 `unique_ptr<ItemEffect>`，出現 0.5 秒後才能撿 |
| `WanderingNpc.h/.cpp` | `WanderingNpc : GameObject`（抽象） | 狗與舍監共用：位置、方向、速度、動畫、`moveStep(dt)`（撞牆回報）、`chooseFreeDirection()`；純虛擬 `think(dt)`（決定方向）與 `onTouchPlayer(CrownPlayer&)` |
| `Dog.h/.cpp` | `Dog : WanderingNpc` | 流浪狗（§3.7） |
| `DormSupervisor.h/.cpp` | `DormSupervisor : WanderingNpc` | 舍監（§3.7） |
| `CrownCamera.h/.cpp` | `CrownCamera` | 共用鏡頭（§3.8） |
| `VisionFog.h/.cpp` | `VisionFog` | 視野縮小遮罩（§3.8） |
| `CrownHud.h/.cpp` | `CrownHud` | HUD（§3.10），含「+5 秒／瞬移」1.5 秒的短暫圖示 |
| `FloatingText.h/.cpp` | `FloatingText : GameObject` | 頭上漂浮文字，1.2 秒淡出 |
| `EffectSprite.h/.cpp` | `EffectSprite : GameObject` | 一次性特效圖（瞬移光、衝刺原點標記） |
| ★ `src/ui/CooldownIcon.h/.cpp` | `CooldownIcon` | 技能圖示 + 冷卻暗色扇形 + 剩餘秒數；`isActive` 時加亮框 |

### 3.2 類別關係
```
Scene ← MiniGame ← CrownGame ──實作──▶ TopDownWorld
CrownGame 擁有：CrownMap、CrownCamera、VisionFog、CrownHud、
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
- **不解析 tmx**。舊作 `rooftop.tmx` 的 `triggers` 物件層（16 個牆框）由人工抄成自訂格式 `assets/data/crown_rooftop.txt`；高台、跳下帶、出生點依 `rooftop.png` 實測補上。不寫轉換腳本。
- 檔案中的座標用 **`rooftop.png` 原圖像素**（2048×1152，左上原點、y 向下），方便與 tmx 對照；載入時乘 `scale`。**程式內與 `--set` 一律用世界座標（＝原圖 × 2）**。
```
# 清大宿舍屋頂（座標＝rooftop.png 原圖像素；世界座標＝×2）
scale 2
background images/maps/rooftop.png
outside images/maps/grass_background.png
bounds 313 305 1610 657          # 可活動外框（擋住女兒牆缺口）
wall 315 665 39 292              # 一般牆（tmx 16 個框 + 補洞）
wall 715 605 723 139             # 紅磚高台立面：下面的人爬不上去
...
upper 511 382 1123 223           # 高台：腳底在內＝在高台上（世界 1022–3268, 764–1210）
ledge 715 588 723 17 772         # 跳下帶 x y w h 落地y（世界 1430–2876, 1176–1210，落地 1544）
spawn_p1 420 820                 # 世界 (840,1640)
spawn_p2 1780 820                # 世界 (3560,1640)
spawn_shell 1110 450             # 世界 (2220,900)
npc_area 360 750 1500 160        # 舍監隨機遊走範圍（世界 720–3720, 1500–1820）
```
- `CrownMap::load()` 用 `std::ifstream` + `std::istringstream` 逐行讀關鍵字，`#` 之後為註解；格式錯誤印出行號並略過該行。
- 用 `--debug-draw` 截圖把框疊在地圖上逐一校正（驗收項目）。上列數字為草稿，校正後以檔案為準；§5 的驗收座標若因校正改變，需同步更新。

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
| 暈眩中、空中的玩家不能撿也不能搶 | — | **【新設計】**舊作被暈的人仍可碰觸搶殼；改成暈眩者不能主動搶，較符合「暈眩」直覺（被搶者剛被暈 3 秒，冷卻 3.5 秒，結果差異很小） |
- 開局蝸牛殼在高台中央地上。持有者每幀 `holdTime += dt`（暈眩中也算，同舊作）；任一方 ≥ 30 → 停止所有更新、顯示「P1 搶到入住憑證！」橫幅 2 秒 → `finish()`：`outcome`、雙方角色、`elapsedSeconds`（排行榜「最快獲勝時間」）、`stats` = {P1 持有秒數, P2 持有秒數, 用時}。
- 開場倒數「3、2、1、開始！」3 秒，期間不能移動（`--set countdown=0` 跳過）。**【新設計】**舊作直接開始；共用鏡頭下讓兩人看清位置。

### 3.7 技能、道具、狗、舍監（舊作數值；`SkillConfig.ts` 等）
**技能**（按鍵：P1 F/G、P2 `,`/`.`）
| 技能 | 行為 | 冷卻起點 |
|---|---|---|
| 加速（全部） | `addEffect(SpeedUp, 1, 1.5, "boost")`；後方殘影（可刪） | 按下（6 秒） |
| Student 木牆 | 放在 `pos + facing()×150`，**一律橫放**（同舊作，木牆不旋轉），碰撞框 300×60（`wood.png` 300×85 的下半部）；持續 5 秒；**只檢查與地圖牆重疊**（同舊作 `placeWall()` 只查地圖障礙物）→ 重疊則放置失敗、不冷卻；**放置者與對手都會被擋**（同舊作，木牆屬障礙物）。面向左右時木牆一端會與放置者腳底框重疊約 25px，此時照舊作處理：放置成功，放置者在下一幀被 `resolveStuck()`（含木牆）推到最近的空位（約後退 32px），不會被卡住。放置當下與對手重疊 → 把對手推到最近的牆外側並暈眩 1.5 秒。之後每幀 `CrownGame::handleWoodWalls()` 檢查「對手腳底框四周擴大 2px 後與木牆重疊、且該牆尚未觸發」→ 暈眩 1.5 秒並標記已觸發（每面牆一次）。持續中再按大招 → 提早收回 | 木牆消失時（10 秒） |
| Roachy 範圍吸人 | 按下 → 蓄力 1 秒：畫黃色範圍圈（半徑 250）、自己 `addEffect(SpeedUp, 1, 1.5, "roach")`。**蓄力中被暈眩 → 中斷、不發動**（組員 A 裁示）。蓄力結束：對手不在 250 內 → 無事；對手在範圍內且**沒持殼** → 對手暈眩 2 秒（不吸）；對手**持殼** → 以 1200px/s 把對手吸過來（對手不能操作），距離 < 80 時**直接搶殼**：對手暈眩 3 秒、殼給 Roachy、搶奪冷卻設 3.5 秒（不受原本冷卻限制）。吸附中 Roachy 被暈眩 → 停止吸附、不搶殼 | 按下時（10 秒） |
| Bob 隱形瞬移 | 按下 → 技能 5 秒，並 `addEffect(Invisible, 5, 1, "bob")`：**HUD 的隱形圖示與 `TopDownCharacter` 的透明度都只讀這個效果**（單一來源）。透明度依剩餘時間每 0.5 秒在「現形 100%」與「隱形 12%」間交替（同舊作節奏）。期間再按大招 → 往 `facing()` 瞬移 120px，最多 2 次。被暈眩 → `clearEffect(Invisible, "bob")` 立即現形，但 5 秒內剩餘瞬移次數仍可用（同舊作）。5 秒到 → 結束 | 技能結束時（10 秒） |
| Mystery 衝刺回溯 | **照舊作（proposal §4）**：按下 → 往 `facing()` 衝刺 300px、0.5 秒，每步 8px 檢查牆、撞牆即停；原點留下標記 5 秒。**標記期間再按大招 → 以 1500px/s 直線回到原點**（最後 50px 減速；回程穿牆、期間跳過 `resolveStuck()`，§3.4）。**5 秒內沒按 → 標記消失、人留在原地不回程**。衝刺中被暈眩 → 停在當下位置，標記保留、照常倒數 | 開始回程時；未回程則標記到期時（10 秒，同舊作 `dashMarkTimer` 到期設冷卻） |

**與舊作不同處（技能）**
- 【新設計】Bob 隱形外觀：舊作是分割畫面，隱形階段「自己畫面半透明、對手畫面看不到」。共用畫面無法只對一人隱藏，隱形階段改為 **12% 透明度**（現形階段 100%），P 標記與頭上的殼同步變淡。
- 【新設計】Bob 瞬移不進牆：舊作只限制在地圖範圍內，可能瞬移進牆後靠推出機制彈出。本計畫目標點被擋就每次縮短 10px 找可站點，找不到則該次不消耗。
- 【新設計】Mystery 衝刺公式：舊作位移積分約 1.27 倍距離（4/π）；改為 `sin(πt)·(D/T)·(π/2)·dt`，積分剛好 300px。
- 【新設計】Mystery 回程不可中斷：回程直線穿牆，若中途被暈眩停下會卡在牆內；因此回程期間仍可被加上暈眩計時，但位移持續到抵達原點才停（暈眩剩餘時間抵達後照常生效）。
- 【新設計】Roachy 吸附有牆碰撞：舊作吸附直接改座標可穿牆；本計畫用一般移動（會被牆擋），被擋住 0.3 秒仍未吸到就停止、不搶殼，避免把對手拖進紅磚立面。
- Roachy 蓄力被暈眩即中斷：舊作暈眩中計時會繼續並照常發動；組員 A 裁示改為中斷。

**道具**（舊作 `Item.ts`、`Dog.spawnItem`）
- 狗被碰到 → 在狗周圍 100px 內隨機點生成 `ItemBox`（被擋則找最近可站點）；外觀統一 `item_box.png`（同舊作，看不出是哪種）。生成 0.5 秒後才能撿；玩家腳底距離 < **40px** 即撿起（同舊作）→ `effect->apply()`、頭上 `FloatingText`、HUD 圖示、音效。6 種等機率：

| 類別 | 對象 | 實作 | HUD |
|---|---|---|---|
| `BlindEffect` | 對手 | `addEffect(Blind, 3, 1, "item")` → `VisionFog` | `icon_blind` |
| `SpeedUpEffect` | 自己 | `addEffect(SpeedUp, 5, 1.5, "item")` | `icon_speed_up` |
| `SlowDownEffect` | 自己 | `addEffect(SlowDown, 5, 1.5, "item")`（持殼時不生效，§3.4） | `icon_slow` |
| `SelfStunEffect` | 自己 | `stun(1.5)` | `icon_dizzy` |
| `TimeBonusEffect` | 自己 | `holdTime += 5`（可能直接獲勝） | `icon_time` 1.5 秒（由 `CrownHud` 顯示） |
| `TeleportEffect` | 自己 | 位置設成對手位置；**對手在空中時改用對手的落地點**【新設計，避免進入立面牆】；之後 `resolveStuck()` 兜底 | `icon_teleport` 1.5 秒 |

**Dog ×2**（舊作 `Dog.ts`；`Dog1`／`Dog2` 各 5 格動畫，往左時水平翻轉）
- 開局 **10 秒後**出現：Dog1 在地圖邊緣隨機點（`randomEdgePoint`：可活動外框向內 80px 的四邊上隨機取點，被擋則重試，最多 20 次，失敗用下層中央），Dog2 在 Dog1 對地圖中心的**點對稱位置**（被擋則另取邊緣點）。
- 速度 150px/s；**每 10 秒**隨機換方向；撞牆 → 試 12 個隨機方向（前方 24px 與 90px 都可站才算），都不行就反向，連續卡住 4 次 → 重生。
- 腳底框（70×30）與玩家腳底框重疊 → 生成道具箱、狗叫聲、消失 **5 秒**後在 `randomEdgePoint` 重生。
- 【新設計】舊作的「依距離調整的循環狗叫聲」簡化為碰到時播一次。

**DormSupervisor（舍監）**（舊作 `NpcController.ts`；`npc/` 4 方向 × 4 格）
- 速度 150px/s。每幀先找**最近且不在忽略名單、且位於 `npc_area` 內**的玩家 → 方向設為指向他的單位向量（追人）；沒有目標時隨機遊走，每 `3 × (0.5~1.5)` 秒換方向，並限制在 `npc_area` 內（碰到邊界反彈）。
- 撞牆 → 換隨機方向，且 1 秒內不追人（`wallCooldown`，同舊作）。
- 碰到未暈眩、非空中的玩家 → 該玩家暈眩 2 秒（**不掉殼**）、打擊音效；舍監自身 3 秒內不再觸發；該玩家加入忽略名單 7 秒（不追、不碰）。

### 3.8 鏡頭與視野縮小
- `CrownCamera`：中心 = 兩人腳底中點往上 60px；目標縮放 `zoom = min(1.0, (1280-600)/|dx|, (720-440)/|dy|)`，夾在 `[0.38, 1.0]`（0.38 可看到整個屋頂）；中心與縮放每幀以 `1 - exp(-6·dt)` 比例平滑逼近；限制不露出地圖外。`--set zoom=` 可固定。
- 繪製：`al_build_transform` 平移 → 縮放 → 平移到畫面中央，`al_use_transform` 畫世界；畫 HUD 前換回單位矩陣。
- `VisionFog`【新設計：舊作是把被影響者的分割畫面放大 2 倍；共用畫面改成遮罩】：
  - 1280×720 遮罩 bitmap **只在建構時建立一次**。
  - 任一玩家有 `Blind` 時：`al_set_target_bitmap(fog)` → 清成 85% 黑 → `al_set_blender(ALLEGRO_ADD, ALLEGRO_ONE, ALLEGRO_ZERO)`，用透明色畫實心圓挖洞（被影響者半徑 170、另一人 320，世界座標 × zoom；邊緣 3 層同心圓做柔邊）→ **`al_set_blender(ALLEGRO_ADD, ALLEGRO_ONE, ALLEGRO_INVERSE_ALPHA)` 恢復預設** → **`al_set_target_backbuffer(display)` 切回** → 把遮罩畫在世界之上、HUD 之下。

### 3.9 每幀更新順序（`CrownGame::updateGame`）
1. 倒數中 → 只更新倒數；勝利橫幅中 → 只更新橫幅計時。
2. 兩名玩家 `update()`（Character：暈眩、效果、技能 → `updateControl`：輸入、移動、跳下）。
3. 狗、舍監、道具箱、木牆、特效更新。
4. 互動：`handleShell()`（撿取／搶奪）、`handleWoodWalls()`、`handleDogs()`、`handleItems()`、`handleSupervisor()`。
5. 兩名玩家 `resolveStuck()`。
6. 持有秒數累加、勝利判定；鏡頭更新；移除 `alive == false` 的物件。

### 3.10 繪製與 HUD
1. 草地背景 → 屋頂 `rooftop.png`（×2）。
2. 地上物件依 `sortY()` 排序繪製：道具箱、地上的殼、木牆、狗、舍監、玩家（玩家之後立刻畫頭上的殼、P1/P2 三角標記、暈眩星星）；技能 `draw()`（範圍圈、原點標記）。
3. `EffectSprite`、`FloatingText`；`--debug-draw` 時：牆（綠）、高台（青）、跳下帶（黃）、腳底框（紅）與玩家座標文字。
4. `VisionFog`。
5. HUD（單位矩陣）：
   - 左上 P1（藍）／右上 P2（紅）面板：**頭像 = `walk_down_0` 上半部裁切**、名字、持有秒數條「12.3 / 30.0」（持殼時旁邊閃小蝸牛殼）、兩個 `CooldownIcon`（加速 `icon_speed_up`、大招 `skill_<角色>.png`，下標 F/G 或 , .）、狀態圖示列（暈眩、加速、減速、視野、隱形各附剩餘秒數；+5 秒／瞬移顯示 1.5 秒）。
   - 上方中央：比賽用時 mm:ss；倒數與勝利橫幅置中大字。
6. 暫停時 `MiniGame` 疊上 `PauseMenu`。

### 3.11 除錯選項（`CrownGame::applyDebugOption`，`--set` 可重複）
| key=value | 作用 |
|---|---|
| `countdown=0` | 跳過開場倒數 |
| `dogdelay=<秒>` | 狗首次出現延遲（預設 10） |
| `holder=1\|2` | 開局蝸牛殼直接給 P1/P2 |
| `p1time=<秒>`、`p2time=<秒>` | 設定持有秒數 |
| `p1pos=<x>,<y>`、`p2pos=<x>,<y>` | 設定腳底位置（世界座標） |
| `zoom=<值>` | 固定鏡頭縮放 |
| `spawnitem=<0-5>@<x>,<y>` | 放指定效果的道具箱（0 視野、1 加速、2 減速、3 暈眩、4 +5 秒、5 瞬移），可重複 |
| `dogpos=<i>,<x>,<y>` | 第 i 隻狗（0/1）立即出現在指定位置 |
| `npcpos=<x>,<y>` | 舍監移到指定位置 |

### 3.12 素材（來源 `reference/crown-cocos/assets/`）
> **2026-11-22 變更**：素材由主對話直接匯入 main；實作時 `git merge main` 取得，**路徑以 main 為準**，下表僅列用途與來源。`assets/data/crown_rooftop.txt` 仍由本計畫撰寫。
| 新路徑 | 來源 |
|---|---|
| `assets/images/maps/rooftop.png` | `maps/rooftop.png` |
| `assets/images/maps/grass_background.png` | `image/map_assets/background.png` |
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
- `assets/data/crown_rooftop.txt`：自寫。
- `CREDITS.md`：地圖、角色、狗、舍監、道具、技能圖示繪者「吳是悅（已同意沿用，無限制）」；`rooftop.png` 是否含 AI 生成圖塊「待確認」（`building/` 內 `ChatGPT Image…png`、`orign*.png` 不使用）；Kenney Emotes CC0；Mixkit 音效（Mixkit Free License）；BGM、`punch/dog_bark/taunt/boost/footstep` 來源「待確認」。

## 4. 實作步驟（里程碑 M2–M6）
接續計畫 001 的 M1。**里程碑規則**：每個里程碑結束時都必須能編譯（0 warning）並開起來玩；AI 先用 `--screenshot` 跑完該里程碑對應的 §5 驗收項 → commit（`feat: M? …`）→ 回報並**停下**，等組員 A 依試玩清單實機試玩、回饋後才開始下一個。每個里程碑對應的 §5 驗收項以 **[M?]** 標記。

### M2：屋頂地圖 + 角色移動與動畫 + 牆碰撞（含卡牆保險）+ 雙人鏡頭
1. `CrownConfig`、`CrownMap`、`crown_rooftop.txt`；先只畫地圖 + `--debug-draw`，截圖校正牆框、高台、跳下帶。
2. `CrownPlayer`（暫不含技能、持殼）+ `CrownGame::isBlocked()` + `resolveStuck()`：行走、滑牆、爬不上立面、可走樓梯。
3. `CrownCamera`（中點跟隨 + 自動縮放 + 地圖邊界）。
- **試玩清單**：
  1. 進搶蝸牛殼 → 看到清大屋頂地圖，P1 在左下、P2 在右下。
  2. 兩人各自走動 → 4 方向走路動畫正確，斜走時速度不會變快。
  3. 走向女兒牆、矮牆、紅磚立面 → 被擋住且能沿牆滑動，不會卡住或穿牆。
  4. 從下層走左右兩側樓梯 → 能上到高台；從高台往下走到紅磚立面 → 被擋住（跳下在 M6 才做）。
  5. 兩人往屋頂兩端分開 → 鏡頭自動縮小讓兩人都在畫面內；靠近 → 鏡頭放大；鏡頭不會露出地圖外的黑邊。

### M3：蝸牛殼撿起／搶奪／暈眩／冷卻 + 持有計時 + 30 秒勝負 + HUD 秒數（最小可玩版）
1. `SnailShell`、`handleShell()`、暈眩星星。
2. 持有秒數累加、勝利橫幅 → `finish()` → `ResultScene`；開場倒數。
3. `CrownHud` 基本版：頭像、持有秒數條、用時。
- **試玩清單**：
  1. 開局 → 「3、2、1、開始！」倒數，期間不能動；高台中央地上有蝸牛殼。
  2. 走到殼旁 → 殼跑到頭上，HUD 該玩家秒數開始增加，移動稍微變慢。
  3. 另一人碰到持有者 → 殼換人、被搶者頭上有暈眩星星 3 秒不能動；3.5 秒內立刻碰回去不會被搶回。
  4. 持有累積 30 秒 → 「P? 搶到入住憑證！」橫幅 → 結算顯示雙方秒數與用時。
  5. 遊戲中 ESC 暫停 → 秒數停止；重新開始 → 回到倒數、秒數歸零。

### M4：共通加速 + 4 角色大招 + 技能冷卻 UI
1. `CooldownIcon`（★ `src/ui/`）、`BoostSkill`。
2. `WoodWallSkill`／`WoodWall` → `RoachPullSkill` → `BobStealthSkill` → `MysteryDashSkill`（每完成一個就截圖驗證）。
- **試玩清單**：
  1. 按 F／`,` → 明顯加速 1 秒，HUD 加速圖示變暗並倒數 6 秒。
  2. Student 按 G → 前方出現橫放木牆（面向左右時自己會被輕推開一小段，不會卡住）；對手撞上 → 暈眩 1.5 秒（同一面牆只暈一次）；5 秒後消失才開始冷卻 10 秒。
  3. Roachy 按 G → 黃色範圍圈 1 秒；圈內對手持殼 → 被吸過來並直接搶走殼；對手沒持殼 → 只被暈眩 2 秒；蓄力時被暈 → 技能失效。
  4. Bob 按 G → 0.5 秒交替的淡化／現形；5 秒內再按 G 兩次 → 往前瞬移，第三次無效，不會瞬移進牆。
  5. Mystery 按 G → 往前衝刺並留下標記；5 秒內再按 G → 回到標記處（中間隔著牆也能回去）；5 秒內不按 → 留在原地、標記消失；衝刺撞牆時停在牆前。
  6. 四角色的大招圖示在 HUD 上正確，冷卻中顯示剩餘秒數、使用中有亮框。

### M5：流浪狗 + 6 種道具效果 + 狀態圖示
1. `WanderingNpc`、`Dog`（10 秒後出現、邊緣點對稱生成）、`ItemBox`。
2. 6 個 `ItemEffect` + `VisionFog` + `FloatingText`；HUD 狀態圖示列（含 +5 秒／瞬移短暫圖示）。
- **試玩清單**：
  1. 開局約 10 秒 → 兩隻狗從地圖邊緣出現並亂跑，撞牆會轉向、不會卡死。
  2. 碰到狗 → 狗消失、附近掉出道具箱；5 秒後狗在邊緣重生。
  3. 撿道具箱 → 頭上顯示效果名稱、HUD 出現對應圖示與剩餘秒數；多撿幾次確認 6 種都看得到。
  4. 視野縮小 → 畫面變黑只剩兩人周圍（被影響者那圈較小），3 秒後恢復，HUD 不受影響。
  5. 瞬移道具 → 跳到對手身上（對手持殼且冷卻好時會搶到）；+5 秒 → 秒數立刻 +5。
  6. 持殼時撿到減速 → 速度不變（照舊作）；加速技能與道具加速同時 → 更快且道具效果不會被技能蓋掉。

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

## 5. 驗收方式
共用前置：`build/game.exe --screenshot crown <幀數> <檔名> --seed 1 --set countdown=0`，以下只寫額外參數。座標皆為**世界座標**，以 §3.3 草稿為準；地圖校正後若有變動，實作時同步更新本節。
- [ ] [每個里程碑] `mingw32-make` 0 warning；新增檔案只有 `.cpp/.h`、素材、`assets/data/crown_rooftop.txt`。
- [ ] [M2] **地圖**：`5 map.png --debug-draw --set zoom=0.38` → 整個屋頂入鏡，綠框貼齊女兒牆／紅磚牆／矮牆，青框是高台，黃帶在紅磚立面上緣。
- [ ] [M2] **碰撞**：`120 c.png --debug-draw --set p1pos=2300,1700 --input "1:P1_UP:down"` → P1 停在立面下緣，座標文字 y 約 1516（立面底 1488 + 腳底框高 28），沒有進牆。
- [ ] [M2] **樓梯**：`120 st.png --debug-draw --set p1pos=1255,1560 --input "1:P1_UP:down"` → P1 腳底在青框（高台）內，y < 1210。
- [ ] [M2] **鏡頭**：`30 cam.png --set p1pos=900,1700 --set p2pos=3500,800` → 兩人都在畫面內且縮小；`--set p1pos=2000,1700 --set p2pos=2100,1700` → 縮放接近 1.0。
- [ ] [M3] **撿殼**：`10 pick.png --set p1pos=2220,940` → 殼在 P1 頭上，HUD P1 秒數 > 0。
- [ ] [M3] **搶奪與冷卻**：`240 steal.png --set holder=1 --set p1pos=2000,1700 --set p2pos=2050,1700 --shot-at 10,100` → `steal_10`：殼在 P2 頭上、P1 頭上有暈眩星星（HUD 暈眩圖示屬 M5 狀態列，M3 不檢查）；`steal_100`：兩人仍重疊、殼仍在 P2（冷卻中且 P1 暈眩中）；`steal.png`（第 240 幀，冷卻與暈眩都已結束）：殼回到 P1 頭上、P2 暈眩。
- [ ] [M3] **勝利**：`200 win.png --set holder=1 --set p1time=29.5 --shot-at 60` → `win_60` 出現「P1 搶到入住憑證！」；`win.png` 為 `ResultScene`、P1 獲勝與雙方秒數。
- [ ] [M5] **+5 秒**：`80 tb.png --set p1time=26 --set p1pos=1000,1700 --set spawnitem=4@1000,1700` → 第 30 幀後撿到，最終畫面為勝利橫幅或結算。
- [ ] [M6] **跳下高台**：`90 jump.png --debug-draw --set holder=1 --set p1pos=2300,1200 --input "1:P1_DOWN:down" --shot-at 12` → `jump_12`：P1 在空中且有影子、殼留在約 (2300,1200)；`jump.png`：P1 在立面下方（y ≈ 1544 以下）、殼仍在高台邊緣、HUD 有減速圖示。
- [ ] [M4] **加速**：`90 boost.png --debug-draw --set p1pos=1000,1700 --input "1:P1_RIGHT:down;30:P1_A1:tap" --shot-at 30` → `boost_30` 的 x 約 1145；`boost.png` 的 x 約 1595（第 30–90 幀 ×1.5），HUD 加速圖示冷卻中。
- [ ] [M5] **加速不蓋掉道具**：`150 stack.png --set p1pos=1000,1700 --set spawnitem=1@1000,1700 --input "40:P1_A1:tap"` → 第 150 幀 HUD 仍顯示道具加速圖示（道具約第 31 幀撿到、第 ~331 幀到期，第 150 幀剩約 3.0 秒）。
- [ ] [M4] **Student 木牆**：`--p1 student 90 wood.png --debug-draw --set p1pos=1000,1700 --set p2pos=1500,1700 --input "1:P1_RIGHT:tap;5:P1_A2:tap;10:P2_LEFT:down"` → 木牆中心約 (1155,1700) 橫放（x 1005–1305）；P1 被推出到木牆左側（x 約 968，可再自由移動）；P2 停在木牆右側並暈眩；`--shot-at 200` 時 P2 繼續推牆但不再暈眩（只觸發一次）。
- [ ] [M4] **Roachy（持殼）**：`--p1 roachy 80 roach.png --set holder=2 --set p1pos=1000,1700 --set p2pos=1200,1700 --input "1:P1_A2:tap" --shot-at 30` → `roach_30` 有黃色範圍圈；`roach.png`：P2 在 P1 旁暈眩、殼在 P1 頭上。
- [ ] [M4] **Roachy（未持殼）**：同上但不設 `holder` → P2 暈眩但位置不變（x 仍約 1200）。
- [ ] [M6] **Roachy（蓄力被打斷）**：同持殼版加 `--set npcpos=1000,1700` → P1 被舍監暈眩，第 80 幀 P2 未被吸、殼仍在 P2。
- [ ] [M4] **Bob**：`--p1 bob 70 bob.png --debug-draw --set p1pos=1000,1700 --input "1:P1_RIGHT:tap;5:P1_A2:tap;20:P1_A2:tap;40:P1_A2:tap;60:P1_A2:tap" --shot-at 10,40` → 第 10 與 40 幀其中一張為淡化、一張為現形（0.5 秒交替）；最終 x 約 1245（兩次 ×120，第三次無效）。
- [ ] [M4] **Mystery（不回程）**：`--p1 mystery 400 mys.png --debug-draw --set p1pos=1000,1700 --input "1:P1_RIGHT:tap;5:P1_A2:tap" --shot-at 40` → `mys_40` x 約 1305（±10）且原點 (1005,1700) 有標記；`mys.png`（第 400 幀，標記已於約第 335 幀到期）x 仍約 1305、標記消失、HUD 大招冷卻中（約剩 8.9 秒）。
- [ ] [M4] **Mystery（手動回程）**：`--p1 mystery 150 mysr.png --debug-draw --set p1pos=1000,1700 --input "1:P1_RIGHT:tap;5:P1_A2:tap;100:P1_A2:tap"` → x 約 1005、標記消失、HUD 大招冷卻中。
- [ ] [M4] **Mystery（回程穿牆不卡住）**：`--p1 mystery 330 mysx.png --debug-draw --set p1pos=1600,1100 --input "1:P1_RIGHT:tap;5:P1_A2:tap;40:P1_LEFT:down;169:P1_LEFT:up;170:P1_DOWN:down;270:P1_DOWN:up;280:P1_A2:tap" --shot-at 275,295` → `mysx_275`：P1 已經由左樓梯走到下層約 (1255,1600)；`mysx_295`：P1 位在紅磚立面／樓梯柱的牆框內（回程中，沒有被推回）；`mysx.png`：P1 回到原點約 (1600,1100)，腳底框不與牆重疊。
- [ ] [M4] **Mystery 撞牆**：`--p1 mystery 40 mysw.png --debug-draw --set p1pos=1000,1700 --input "1:P1_DOWN:tap;5:P1_A2:tap"` → 停在下方女兒牆前（腳底 y 約 1816 以內），沒有進牆。
- [ ] [M5] **狗**：`360 dog.png --set p1pos=1000,1700 --set dogpos=0,1000,1700 --shot-at 30` → `dog_30`：狗 0 消失、附近有道具箱；`dog.png`（第 360 幀）：狗 0 已在地圖邊緣重生。
- [ ] [M5] **狗首次出現**：`700 dog0.png --set zoom=0.38 --shot-at 300,590`（不設 `dogdelay`）→ `dog0_300`、`dog0_590`（約 9.8 秒）沒有狗；`dog0.png` 有兩隻狗（第 600 幀出現時位置點對稱）。
- [ ] [M5] **6 種道具**：`60 it<N>.png --set p1pos=1000,1700 --set p2pos=1600,1700 --set spawnitem=<N>@1000,1700`（N=0..5）→ 分別看到：黑色遮罩只剩兩個洞（P2 的較小）、加速圖示、減速圖示、P1 暈眩、P1 秒數 = 5.0、P1 跳到 (1600,1700)；頭上漂浮文字正確。
- [ ] [M6] **瞬移道具不卡牆**：`40 tp.png --debug-draw --set p1pos=1000,1700 --set p2pos=2300,1200 --set spawnitem=5@1000,1680 --input "20:P2_DOWN:down"` → 第 30 幀左右撿到時 P2 在空中，P1 被放在 P2 落地點 (2300,1544) 附近，腳底框不與任何牆重疊。
- [ ] [M2] **卡牆保險**：`5 stuck.png --debug-draw --set p1pos=2300,1350`（紅磚立面牆內，世界 y 1210–1488）→ P1 被推到最近的可站點，腳底框不與牆重疊。
- [ ] [M6] **舍監**：`30 npc.png --set holder=1 --set p1pos=1000,1700 --set npcpos=1000,1700` → P1 暈眩、殼仍在 P1；`--shot-at 300`（P1 已恢復）P1 沒有再被暈（7 秒忽略）。
- [ ] [M6] **舍監追人**：`120 chase.png --debug-draw --set p1pos=1000,1700 --set npcpos=1600,1700 --set p2pos=3500,1640` → 舍監往 P1 方向靠近（x 明顯小於 1600）。
- [ ] [M3] **暫停**：`60 pause.png --set holder=1 --input "5:ESC:tap" --shot-at 6` → `pause_6` 與 `pause.png` 的 P1 秒數相同。
- [ ] [M3] **HUD（基本）**：任一截圖中頭像、名字、持有秒數條、用時清楚。
- [ ] [M4] **HUD（冷卻）**：`CooldownIcon` 冷卻扇形與剩餘秒數正確、使用中有亮框。
- [ ] [M5] **HUD（狀態列）**：暈眩、加速、減速、視野、隱形圖示附剩餘秒數；+5 秒／瞬移顯示 1.5 秒。
- [ ] [M6] **實機（組員 A）**：4 角色各玩一場，60 FPS 順暢、音效（搶奪、加速、狗叫、撿道具、瞬移、勝利）與 BGM 正常、兩人同時按多鍵不吃鍵。
- [ ] [M6] 比對 proposal §5 每一條都有對應實作。

## 6. 風險、刪減順序與待決問題
- **R1 角色美術**：已確認（2026-11-22，`Conan`=Student、`Angel`=Roachy、`Heiji`=Bob、`Kid`=Mystery）。
- **R2 視野縮小在共用畫面**：遮罩對雙方都有影響（被影響者洞較小）；若試玩覺得不公平，備案為只在被影響者周圍以外畫半透明霧。屬實作細節，不影響 proposal 文字。
- **R3 Bob 隱形在共用畫面**：無法只對對手隱藏，以 12%／100% 每 0.5 秒交替近似；需實機調整透明度。
- **R4 地圖座標手抄**：靠 `--debug-draw` 校正；`rooftop.png` 是整張圖，角色走到矮牆「後面」時仍畫在牆前（遮擋不正確），先接受。
- **R5 大圖**：`grass_background.png` 4096×2304，部分舊顯示卡材質上限 4096 剛好可用；載入失敗就改純色草地。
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
- **碰撞**：「腳底小矩形 AABB，X、Y 分開移動所以能沿牆滑；衝刺每 8px 檢查一次避免穿牆；任何瞬移之後若卡在牆裡，會往 8 個方向找最近的空位。」
- **高低差**：「高台是一個矩形、紅磚立面是牆；站在立面上緣按下就跳下，蝸牛殼掉在原地。」
- **共用鏡頭**：「中心是兩人中點，越遠縮越小，用 Allegro transform 一次套用平移與縮放。」
- **視野縮小**：「先畫半透明黑色圖，再用特殊混色模式畫透明圓把玩家周圍挖出來，畫完要把混色模式和繪圖目標恢復。」
- **資料驅動**：「牆、高台、出生點在 `crown_rooftop.txt`，數值在 `CrownConfig`，調平衡不用改邏輯。」
- **與舊作的關係**：「玩法、數值與素材來自組員 A 自己的 Cocos 舊作（助教已同意），程式用 C++ 重新設計；因為改成共用畫面，視野縮小和隱形做了調整，計畫裡都有標明。」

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
2. 🟡 **木牆推出方向有平手，驗收預期可能不唯一**（§3.4、§5 Student 木牆）。第 1 幀 tap 右後 P1 x≈1005，木牆 x 1005–1305；若木牆碰撞框 y 以 `pos.y` 為中心（±30），在距離 32 時「往左」與「往上」兩個方向都可站，`resolveStuck()` 的 8 方向檢查順序決定結果，可能變成 (1005,≈1668) 而非 x≈968。另照算法往左應約 x≈973（1005 − 32）。建議實作時二擇一：(a) 規定 8 方向順序（例如優先「面向的反方向」），或 (b) 驗收改寫為「P1 腳底框不與木牆重疊、之後可自由移動」；並寫明木牆碰撞框相對 `pos + facing()×150` 的 y 範圍（`wood.png` 下半部對應哪一段）。
3. 🟢 素材路徑以 main 的 `assets/README.md` 為準（§3.12 已註明），實作時同步 §3.3 地圖檔中的 `background`／`outside` 路徑。
4. 🟢 「回程穿牆不卡住」驗收依賴左樓梯的實際位置（x≈1255 附近可上下）；M2 校正地圖後若樓梯座標不同，記得同步該條的 `--input` 幀數與 `mysx_275` 預期位置（§5 開頭已有同步原則）。
