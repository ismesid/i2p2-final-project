# 002 — 搶蝸牛殼（俯視角）完整移植

| 欄位 | 內容 |
|---|---|
| 狀態 | 審查中（組員 A 授權：本計畫經獨立 AI 審查通過即視為核准（2026-11-22）） |
| 負責組員 | 組員 A |
| 撰寫 AI | Claude |
| 建立日期 | 2026-11-22 |
| 核准日期 | （審查通過後填） |
| 對應 proposal 章節 | §4 角色（搶蝸牛殼大招）、§5 搶蝸牛殼、§8 音樂、§9 操作、§10 架構（`Skill`、`ItemEffect` 多型） |
| 前置計畫 | 001 核心框架（使用其 `MiniGame`、`TopDownCharacter`、`TopDownWorld`、`Skill`、`CooldownIcon`、截圖模式） |

## 1. 目標
依 proposal §5，用 Allegro + C++ 重寫組員 A 舊作 *King of the House* 的雙人搶蝸牛殼，取代 001 的 `CrownGame` stub。做完之後：
- 兩名玩家在清大宿舍屋頂（紅磚牆、女兒牆、樓梯間、高台）上搶蝸牛殼，**持有累積 30 秒**者獲勝，進入共用 `ResultScene`。
- 碰觸持有者即搶走，被搶者**暈眩 3 秒**，搶奪後 **3.5 秒冷卻**；從高台**跳下會掉落蝸牛殼**。
- 4 角色共通**加速**（1.5 倍、1 秒、冷卻 6 秒）+ 各自**大招**（冷卻 10 秒）。
- **兩隻流浪狗**亂跑，碰到會掉出道具箱，隨機 **6 種效果**；遊走的**舍監**碰到會暈眩 2 秒。
- HUD 顯示雙方持有秒數、技能冷卻、狀態效果圖示；**雙人共用鏡頭**跟隨兩人中點並自動縮放。
- 遊戲中有 BGM 與音效；ESC 暫停（001 的 `PauseMenu`）。

## 2. 範圍
- **要做**：屋頂地圖（自訂文字資料）、牆壁碰撞、高台與跳下、蝸牛殼撿取／搶奪／計時／勝負、5 種技能（加速 + 4 大招）、2 隻狗、道具箱 + 6 種 `ItemEffect`、舍監、HUD、共用鏡頭、視野縮小遮罩、開場倒數、勝利橫幅、BGM／音效、`--set` 除錯選項。
- **小幅加分（可刪，不寫進 proposal）**：H／`/` 嘲諷表情（沿用舊作，冷卻 2 秒）、加速殘影。若時間不夠最先砍。
- **不做**（明確排除）：分割畫面、小地圖、畫面外指示器（共用鏡頭兩人一定在畫面內，不需要）、舊作的泳池減速區、草地裝飾物（湖、樹、鳥）、腳印粒子、線上連線、排行榜寫檔（組員 B 的 `SaveManager` 之後讀 `GameResult` 即可）。

## 3. 設計

### 3.1 檔案與類別
全部放 `src/games/crown/`（只有搶蝸牛殼使用）。**本計畫不修改共用介面**；若實作時發現 001 的共用 `.h` 不夠用，先回到計畫流程並在 PR 標註（見風險 R6）。

| 檔案 | 類別 | 職責 |
|---|---|---|
| `CrownGame.h/.cpp` | `CrownGame : MiniGame, TopDownWorld` | 整場流程：倒數 → 遊戲 → 勝利橫幅 → `finish()`；擁有所有物件；每幀更新順序與互動判定；實作 `isBlocked()`（地圖牆 + 木牆）；`applyDebugOption()` |
| `CrownConfig.h` | `CrownConfig`（只含 `static constexpr` 常數的 struct） | 所有數值集中一處（勝利秒數、暈眩、冷卻、速度、技能參數…），調數值只改這裡 |
| `CrownMap.h/.cpp` | `CrownMap` | 讀 `assets/data/crown_rooftop.txt`；存牆、高台、跳下帶、出生點、狗出生點、舍監範圍；畫背景；`wallBlocks(rect)`、`isUpper(pos)`、`findLedge(feet)` |
| `CrownPlayer.h/.cpp` | `CrownPlayer : TopDownCharacter` | 搶蝸牛殼專屬玩家狀態：是否持殼、持有秒數、跳下高台（空中）狀態、被吸附狀態；依角色建立技能；`onStunned()` 通知技能中斷 |
| `SnailShell.h/.cpp` | `SnailShell : GameObject` | 蝸牛殼：在地上或被誰持有、搶奪冷卻；`drop(pos)`、`giveTo(player)`；畫在地上或持有者頭上 |
| `BoostSkill.h/.cpp` | `BoostSkill : Skill` | 共通加速：給自己 `SpeedUp ×1.5` 1 秒，冷卻 6 秒 |
| `WoodWallSkill.h/.cpp` | `WoodWallSkill : Skill` | Student 大招：面前 150px 放木牆 5 秒（再按一次提早收回），木牆消失後才開始冷卻 |
| `WoodWall.h/.cpp` | `WoodWall : GameObject` | 木牆本體：碰撞框、剩餘時間、擁有者、「已撞暈過對手」旗標 |
| `RoachPullSkill.h/.cpp` | `RoachPullSkill : Skill` | Roachy 大招：蓄力 1 秒（顯示範圍圈、自己加速），結束時對手在 250px 內 → 吸過來並暈眩 2 秒 |
| `BobStealthSkill.h/.cpp` | `BobStealthSkill : Skill` | Bob 大招：5 秒隱形，期間再按大招可往面向瞬移 120px，最多 2 次；結束或被暈眩才開始冷卻 |
| `MysteryDashSkill.h/.cpp` | `MysteryDashSkill : Skill` | Mystery 大招：0.5 秒衝刺 300px，留下原點標記；再按一次或 3 秒後自動以 1500px/s 回到原點 |
| `ItemEffect.h/.cpp` | `ItemEffect`（抽象） | `apply(picker, opponent, game)` 純虛擬、`name()`、`iconPath()`；`static createRandom(Random&)` |
| `BlindEffect.h/.cpp` | `BlindEffect : ItemEffect` | 對手視野縮小 3 秒 |
| `SpeedUpEffect.h/.cpp` | `SpeedUpEffect : ItemEffect` | 自己加速 ×1.5 5 秒 |
| `SlowDownEffect.h/.cpp` | `SlowDownEffect : ItemEffect` | 自己減速 ÷1.5 5 秒 |
| `SelfStunEffect.h/.cpp` | `SelfStunEffect : ItemEffect` | 自己暈眩 1.5 秒 |
| `TimeBonusEffect.h/.cpp` | `TimeBonusEffect : ItemEffect` | 自己持有秒數 +5（可能直接獲勝） |
| `TeleportEffect.h/.cpp` | `TeleportEffect : ItemEffect` | 自己瞬移到對手位置 |
| `ItemBox.h/.cpp` | `ItemBox : GameObject` | 地上的道具箱：持有一個 `unique_ptr<ItemEffect>`，出現 0.5 秒後才能撿 |
| `Dog.h/.cpp` | `Dog : GameObject` | 流浪狗：隨機遊走、撞牆換方向、碰到玩家 → 掉道具箱並消失 5 秒後在出生點重生 |
| `DormSupervisor.h/.cpp` | `DormSupervisor : GameObject` | 舍監 NPC：在指定範圍遊走，碰到玩家 → 暈眩 2 秒；自身 3 秒冷卻、同一玩家 7 秒內不再觸發 |
| `CrownCamera.h/.cpp` | `CrownCamera` | 共用鏡頭：目標中心 = 兩人中點，縮放依兩人距離，平滑追蹤；限制在地圖範圍；產生 `ALLEGRO_TRANSFORM`、`worldToScreen()` |
| `VisionFog.h/.cpp` | `VisionFog` | 視野縮小遮罩：離屏 bitmap 塗黑，在兩名玩家位置挖洞（被影響者小洞、另一人大洞） |
| `CrownHud.h/.cpp` | `CrownHud` | 左上 P1、右上 P2 面板：頭像、持有秒數條、加速／大招 `CooldownIcon`、狀態圖示列；上方中央計時；開場倒數與勝利橫幅 |
| `FloatingText.h/.cpp` | `FloatingText : GameObject` | 頭上漂浮文字（「搶到了！」「+5 秒」「視野縮小！」），1.2 秒淡出 |
| `EffectSprite.h/.cpp` | `EffectSprite : GameObject` | 一次性特效圖（瞬移光、衝刺原點標記），時間到消失 |

### 3.2 類別關係
```
Scene ← MiniGame ← CrownGame ──實作──▶ TopDownWorld（介面，001）
CrownGame 擁有（組合）：
  CrownMap、CrownCamera、VisionFog、CrownHud
  CrownPlayer ×2、SnailShell、Dog ×2、DormSupervisor
  vector<ItemBox>、vector<WoodWall>、vector<FloatingText/EffectSprite>

GameObject ← Character ← TopDownCharacter ← CrownPlayer
GameObject ← SnailShell / WoodWall / ItemBox / Dog / DormSupervisor / FloatingText / EffectSprite

Skill（抽象，001） ← BoostSkill / WoodWallSkill / RoachPullSkill / BobStealthSkill / MysteryDashSkill
  CrownPlayer 的技能欄：slot 0 = BoostSkill、slot 1 = 依角色的大招

ItemEffect（抽象） ← BlindEffect / SpeedUpEffect / SlowDownEffect / SelfStunEffect / TimeBonusEffect / TeleportEffect
  ItemBox 擁有一個 ItemEffect；被撿時呼叫 effect->apply(...)（多型）
```
- **建立大招的唯一位置**：`CrownPlayer` 建構時依 `CharacterId` `switch` 建立對應子類別，之後其他程式只透過 `Skill*` 操作，不再判斷角色（取代舊作 `if (charName === 'Student')` 散落各處的寫法）。
- **道具同理**：`ItemEffect::createRandom()` 是唯一 `switch`，撿到時只呼叫 `apply()`。
- 技能與道具需要操作世界（放木牆、找對手、加漂浮字）→ 透過 `CrownGame&` 的公開函式：`opponentOf()`、`addWoodWall()`、`addFloatingText()`、`addEffectSprite()`、`shell()`、`isBlocked()`、`audio()`。

### 3.3 地圖資料（tmx → 自訂文字格式）
- **不解析 tmx**。舊作 `rooftop.tmx` 的 `triggers` 物件層（16 個牆框）由人工抄成自訂格式，存成 `assets/data/crown_rooftop.txt`；高台範圍、跳下帶、出生點等舊作沒有的資料依 `rooftop.png` 實測補上。不寫轉換腳本。
- 座標一律用 **`rooftop.png` 原圖像素**（2048×1152，左上原點、y 向下），方便與 tmx 對照；載入時乘上 `scale`。
```
# 清大宿舍屋頂（座標＝rooftop.png 原圖像素）
scale 2
background images/maps/rooftop.png
outside images/maps/grass_background.png
bounds 313 305 1610 657          # 可活動外框（超出即擋）
wall 315 665 39 292              # 一般牆：所有人、狗、舍監都擋（共約 16 + 補洞若干）
wall 715 605 723 139             # 紅磚高台立面：下面的人爬不上去
...
upper 511 382 1123 223           # 高台範圍：腳底在內＝在高台上
ledge 715 588 723 17 772         # 跳下帶：高台上的人腳底在帶內且按「下」→ 跳到 y=772
spawn_p1 420 820
spawn_p2 1780 820
spawn_shell 1110 450
dog_spawn 400 450                # 可多行
dog_spawn 1760 450
dog_spawn 1100 860
npc_area 360 750 1500 160        # 舍監活動範圍
```
- `CrownMap::load()` 用 `std::ifstream` + `std::istringstream` 逐行讀關鍵字，`#` 之後為註解；格式錯誤時印出行號並用預設值，不當機。
- 外框女兒牆缺口（下方中間、左右兩側）用 `bounds` 擋住，不讓玩家走出屋頂。
- 實作時用 `--debug-draw` 截圖把牆框疊在地圖上比對，逐一微調座標（驗收項目）。

### 3.4 高低差與跳下高台
- 是否在高台：`CrownMap::isUpper(腳底位置)`，**由位置直接判斷**，不需要樓層變數，樓梯就是普通可走區域。
- 紅磚立面是牆，所以下面的人只能走樓梯上去；高台上的人走到立面上緣的**跳下帶**並按住「下」→ 開始跳下：
  1. 若持殼 → 蝸牛殼**掉在起跳點**（留在高台邊緣，等人來撿），音效。
  2. 0.4 秒空中動畫：腳底位置從起跳 y 線性移到 `land_y`，圖片額外加一個拋物線高度；地上畫影子；空中不能操作、不碰撞、不能撿殼、不能被搶。
  3. 落地：給 `SlowDown`（速度 ÷2）1.5 秒（沿用舊作 FloorTrigger 數值）。
- 舊作 `FloorTrigger` 寫了「跳下掉冠」但實際場景沒有掛上；本計畫依 proposal 做成真正可用的機制。

### 3.5 蝸牛殼與勝負（數值見 `CrownConfig`）
| 項目 | 數值 | 來源 |
|---|---|---|
| 勝利持有秒數 | 30 | proposal §5、舊作 GameManager |
| 撿殼距離（腳底中心距） | 60px | 舊作 Crown.ts |
| 搶奪距離（兩人中心距） | 80px | 舊作 Crown.ts |
| 被搶者暈眩 | 3 秒 | proposal §5 |
| 搶奪冷卻 | 3.5 秒 | proposal §5 |
| 持殼者移動速度 | ×0.85 | 舊作 PlayerController（平衡用，可調） |
| 基本移動速度 | 300 px/s | 舊作 PlayerController |
- 開局蝸牛殼在高台中央地上；暈眩中、空中的玩家不能撿也不能搶；被搶者若正在用技能（衝刺、隱形）會被 `onStunned()` 中斷。
- 持有者每幀 `holdTime += dt`（暈眩中也算，與舊作相同）；任一方 ≥ 30 → 停止所有更新、顯示「P1 搶到入住憑證！」橫幅 2 秒 → `finish(GameResult)`：`winner`、雙方持有秒數、比賽用時（給 B 的排行榜「最快獲勝時間」用）。
- 開場倒數「3、2、1、開始！」3 秒，期間不能移動（`--set countdown=0` 可跳過）。

### 3.6 技能（舊作 `SkillConfig.ts` 數值）
| 角色 | 按鍵 | 效果 | 冷卻 |
|---|---|---|---|
| 全部 | F / `,` | 加速 ×1.5，1 秒；後方殘影 | 6 秒 |
| Student | G / `.` | 面向前方 150px 放木牆（橫 220×40 或直 40×220，依面向）5 秒；放置時與對手重疊 → 把對手推出並暈眩 1.5 秒；之後對手撞到木牆 → 暈眩 1.5 秒（每面牆只觸發一次）；與地圖牆重疊則放置失敗（不扣冷卻）；再按一次提早收回 | 10 秒（木牆消失後起算） |
| Roachy | G / `.` | 蓄力 1 秒（黃色範圍圈 250px、自己加速 ×1.5），蓄力結束時對手在圈內 → 以 1200px/s 吸到身邊（有牆碰撞，卡住 0.1 秒即停止）並暈眩 2 秒；蓄力中自己被暈眩 → 技能失效 | 10 秒（按下即起算） |
| Bob | G / `.` | 隱形 5 秒；期間再按 G 往面向瞬移 120px（被牆擋就每次縮短 10px 找可站點，找不到則不消耗次數），最多 2 次；被暈眩立即現形 | 10 秒（隱形結束後起算） |
| Mystery | G / `.` | 往面向衝刺 300px，耗時 0.5 秒（速度 sin 曲線、每步 8px 檢查牆，撞牆即停），原地留下標記；之後再按 G 或 3 秒到 → 以 1500px/s 直線回到標記（回程穿牆，視為「時光回溯」）；衝刺／回程中被暈眩 → 取消並開始冷卻 | 10 秒（回到原點後起算） |
- 發動大招後 1 秒內角色顯示大招影格（舊作 `resetUltVisual`）。
- 隱形的共用畫面處理：Bob 以 15% 透明度繪製，每 1 秒閃現 0.1 秒（60%），P 標記與手上蝸牛殼同樣變淡（舊作為分割畫面，對手畫面完全看不到；共用畫面只能做「幾乎看不到」，見風險 R3）。
- 舊作衝刺的位移公式積分約為 1.27 倍距離，本計畫改成積分剛好 300px（`sin(πt)·(D/T)·(π/2)·dt`），Demo 可解釋。

### 3.7 狗、道具、舍監
- **Dog ×2**（`Dog1`、`Dog2` 各 5 格動畫，往左時水平翻轉）：速度 150px/s；每 2–4 秒隨機換方向；撞牆時試最多 12 個隨機方向找可走的。腳底框與玩家腳底框重疊 → 在狗附近 100px 內找可站點生成 `ItemBox`、播狗叫聲、狗消失 5 秒後在離兩名玩家都 ≥ 400px 的 `dog_spawn` 重生。
- **ItemBox**：`item_box.png` 放大 1.5 倍；生成 0.5 秒後才能撿；玩家腳底距離 < 50px 即撿起，呼叫 `effect->apply()`，在撿者頭上顯示效果名稱的 `FloatingText`，HUD 顯示對應圖示。外觀不透露是哪種效果（驚喜感，與舊作相同）。
- **6 種效果**（proposal §5）：

| 類別 | 對象 | 實作 | HUD 圖示 |
|---|---|---|---|
| `BlindEffect` | 對手 | `addEffect(Blind, 3)` → `VisionFog` 生效 | `icon_blind` |
| `SpeedUpEffect` | 自己 | `addEffect(SpeedUp, 5, 1.5)` | `icon_speed_up` |
| `SlowDownEffect` | 自己 | `addEffect(SlowDown, 5, 1.5)` | `icon_slow` |
| `SelfStunEffect` | 自己 | `stun(1.5)` | `icon_dizzy` |
| `TimeBonusEffect` | 自己 | `holdTime += 5`，顯示圖示 1.5 秒 | `icon_time` |
| `TeleportEffect` | 自己 | 位置設成對手位置（對手持殼且冷卻好 → 下一幀就會觸發搶奪），顯示圖示 1.5 秒 | `icon_teleport` |
- **DormSupervisor（舍監）**：舊作 `npc/` 4 方向 × 4 格；速度 150px/s，在 `npc_area` 內隨機遊走（每 1.5–4.5 秒換方向）；碰到未暈眩、非空中的玩家 → 該玩家暈眩 2 秒（**不掉殼**，與舊作相同）、播放打擊音效；舍監自身 3 秒冷卻；同一玩家 7 秒內不會再被同一舍監暈。

### 3.8 鏡頭與視野縮小
- `CrownCamera`：中心 = 兩人腳底中點（往上偏 60px 讓角色身體在畫面中）；目標縮放 `zoom = min(1.0, (1280-600)/|dx|, (720-440)/|dy|)`，夾在 `[0.38, 1.0]`（0.38 時可看到整個屋頂）；中心與縮放每幀以 `1 - exp(-6·dt)` 比例平滑逼近；中心限制在地圖範圍內不露出黑邊。
- 繪製：`al_build_transform` 做「平移到鏡頭中心 → 縮放 → 平移到畫面中央」，`al_use_transform` 後畫世界；畫 HUD 前換回單位矩陣。
- `VisionFog`：任一玩家有 `Blind` 時，在 1280×720 離屏 bitmap 塗上 85% 黑，用 `al_set_blender(ALLEGRO_ADD, ALLEGRO_ONE, ALLEGRO_ZERO)` 以透明色畫實心圓「挖洞」——被影響者周圍半徑 170（世界座標，乘上 zoom）、另一人 320，邊緣用 3 層同心圓做柔邊；畫在世界之上、HUD 之下。（舊作是放大被影響者的分割畫面；共用畫面改成遮罩，見風險 R2。）

### 3.9 HUD 與繪製順序
1. 草地背景（`outside`）→ 屋頂 `rooftop.png`（放大 2 倍）。
2. 地上物件依 `sortY()`（腳底 y）排序後繪製：道具箱、地上的蝸牛殼、木牆、狗、舍監、玩家（玩家畫完立刻畫頭上的蝸牛殼、P1/P2 三角標記、暈眩星星、蓄力圈）。
3. `EffectSprite`、`FloatingText`。
4. `--debug-draw` 時：牆（綠）、高台（青）、跳下帶（黃）、腳底框（紅）。
5. `VisionFog`。
6. HUD（單位矩陣）：
   - 左上 P1（藍）／右上 P2（紅）面板：角色頭像、名字、持有秒數條「12.3 / 30.0」（持殼時條旁顯示小蝸牛殼並閃爍）、兩個 `CooldownIcon`（加速 `icon_speed_up`、大招 `skill_<角色>.png`，下標按鍵 F/G 或 , /.）、狀態圖示列（暈眩、加速、減速、視野、隱形、+5、瞬移，各附剩餘秒數）。
   - 上方中央：比賽用時 mm:ss。
   - 倒數與勝利橫幅置中大字。
7. 暫停時 `MiniGame` 再疊上 `PauseMenu`。

### 3.10 除錯選項（`CrownGame::applyDebugOption`，配合 001 的 `--set`）
| key=value | 作用 |
|---|---|
| `countdown=0` | 跳過開場倒數 |
| `holder=1\|2` | 開局蝸牛殼直接給 P1/P2 |
| `p1time=<秒>`、`p2time=<秒>` | 設定持有秒數 |
| `p1pos=<x>,<y>`、`p2pos=<x>,<y>` | 設定腳底位置（**世界座標**，= 原圖座標 × 2） |
| `zoom=<值>` | 固定鏡頭縮放（看全圖用） |
| `spawnitem=<0-5>@<x>,<y>` | 在指定位置放指定效果的道具箱（0 視野、1 加速、2 減速、3 暈眩、4 +5 秒、5 瞬移） |
| `dogpos=<i>,<x>,<y>`、`npcpos=<x>,<y>` | 把第 i 隻狗／舍監移到指定位置 |
- `--debug-draw` 時另在玩家頭上印出腳底座標，方便驗收量測位移。

### 3.11 素材（本計畫複製；來源 `reference/crown-cocos/assets/`）
| 新路徑 | 來源 |
|---|---|
| `assets/images/maps/rooftop.png` | `maps/rooftop.png` |
| `assets/images/maps/grass_background.png` | `image/map_assets/background.png` |
| `assets/images/characters/dog/dog1_<0-4>.png`、`dog2_<0-4>.png` | `image/Dog1/Dog1_000x.png`、`image/Dog2/` |
| `assets/images/characters/supervisor/walk_<方向>_<0-3>.png` | `image/npc/<方向>.<格>.0.png` |
| `assets/images/effects/snail_shell.png` | `image/crown.png`（62×50 的蝸牛殼；`crown.2.png`、`crown(1).png` 是皇冠，不用） |
| `assets/images/effects/item_box.png` | `image/Objects/item_box.png` |
| `assets/images/effects/wood_wall.png` | `image/wood.png` |
| `assets/images/effects/teleport.png` | `image/teleport.png` |
| `assets/images/effects/taunt.png` | `resources/emoji/taunt.png`（Kenney Emotes，CC0） |
| `assets/images/ui/skill_student.png`、`skill_roachy.png`、`skill_bob.png`、`skill_mystery.png` | `image/skill_icon/*.png`（中文檔名改英文） |
| `assets/audio/bgm/crown.*` | `audio/bgm/bgm_game.mp3` |
| `assets/audio/sfx/punch.wav`、`dog_bark.wav`、`taunt.wav` | `resources/audio/sfx/` |
| `assets/audio/sfx/boost.wav`、`footstep.wav` | `audio/sfx/sfx_skill_boost.wav`、`sfx_footstep.wav` |
| `assets/audio/sfx/win_laugh.wav`、`item_pickup.wav`、`teleport.wav` | `audio/sfx/mixkit-cartoon-voice-laugh-343.wav`、`mixkit-modern-technology-select-3124.wav`、`mixkit-sci-fi-click-900.wav`（Mixkit 免費授權） |
- `assets/data/crown_rooftop.txt`：自寫（見 §3.3）。
- 全部登記 `assets/CREDITS.md`：地圖／角色／狗／舍監／道具繪者「待補」（`building/` 內 `ChatGPT Image…png`、`orign*.png` 不使用；`rooftop.png` 是否含 AI 生成圖塊「待確認」）；Kenney Emotes CC0；Mixkit 音效（Mixkit Free License）；BGM「待確認」。

## 4. 實作步驟
1. **CrownConfig + CrownMap**：寫 `crown_rooftop.txt`（抄 tmx 16 個牆框 + 補高台／跳下帶／出生點），`CrownGame` 先只畫地圖 + `--debug-draw`，截圖比對微調牆框。
2. **CrownPlayer + 碰撞**：`CrownGame` 實作 `isBlocked()`；兩名玩家在屋頂行走、滑牆、無法爬上紅磚立面、可走樓梯。
3. **CrownCamera**：中點跟隨 + 自動縮放 + 地圖邊界限制。
4. **SnailShell + 勝負**：撿殼、搶奪、暈眩、冷卻、計時、勝利橫幅 → `finish()` → `ResultScene`；開場倒數。
5. **跳下高台**：跳下帶、空中動畫、掉殼、落地減速。
6. **CrownHud（基本）**：持有秒數條、比賽用時。
7. **技能**：`BoostSkill` → `WoodWallSkill` + `WoodWall` → `RoachPullSkill` → `BobStealthSkill` → `MysteryDashSkill`；HUD 加 `CooldownIcon`。每個技能用 `--input` 截圖驗證。
8. **Dog + ItemBox + 6 個 ItemEffect + VisionFog**；HUD 狀態圖示列、`FloatingText`。
9. **DormSupervisor**。
10. **音效與 BGM**、`EffectSprite`（瞬移光、衝刺標記）、加速殘影。
11. **（可刪）嘲諷表情**。
12. 驗收（§5），清警告；確認 `Plan.md` 計畫清單由主對話登記 002。

## 5. 驗收方式
共用前置：`build/game.exe --screenshot crown <幀數> <檔名> --seed 1 --set countdown=0 …`
- [ ] `mingw32-make` 0 warning；新增檔案只有 `.cpp/.h` 與素材、`assets/data/crown_rooftop.txt`。
- [ ] **地圖**：`--screenshot crown 5 map.png --debug-draw --set zoom=0.38` → 整個屋頂入鏡，綠色牆框貼齊圖上女兒牆／紅磚牆／矮牆，青色框剛好是高台，黃色帶在紅磚立面上緣。
- [ ] **碰撞**：`--input "1:P1_UP:down" --set p1pos=1150,1700`（立面正下方）跑 120 幀 → P1 停在紅磚立面下緣，沒有穿進牆。
- [ ] **樓梯**：P1 從左樓梯下方按住上 120 幀 → 走上高台（截圖腳底在青框內）。
- [ ] **鏡頭**：兩人分在屋頂兩端時截圖 → 兩人都在畫面內且畫面縮小；兩人靠近時 → zoom 回到 1.0 附近（`--shot-at` 比較）。
- [ ] **撿殼**：`--set p1pos=<殼旁>` 跑 10 幀 → 殼在 P1 頭上，HUD P1 秒數開始增加。
- [ ] **搶奪**：`--set holder=1 --set p2pos=<P1 旁>` 跑 10 幀 → 殼在 P2 頭上、P1 頭上有暈眩星星與 HUD 暈眩圖示；`--shot-at 100` 時兩人仍重疊但殼**沒有**被搶回（冷卻中）；`--shot-at 240`（4 秒後）可再次被搶。
- [ ] **勝利**：`--set holder=1 --set p1time=29.5` 跑 60 幀 → 出現「P1 搶到入住憑證！」；跑 200 幀 → `ResultScene` 顯示 P1 獲勝與雙方秒數。
- [ ] **+5 秒**：`--set p1time=26 --set spawnitem=4@<P1 位置>` → P1 撿到後直接勝利。
- [ ] **跳下高台**：P1 持殼站在跳下帶按住下 → `--shot-at` 中間幀看到角色在空中＋影子；結束後殼留在高台邊緣、P1 在立面下方、HUD 有減速圖示。
- [ ] **加速**：P1 按住右並在第 30 幀 tap F → 第 30–90 幀位移明顯比 0–30 幀大（截圖量測座標，或 `--debug-draw` 印出座標文字）；HUD 加速圖示進入冷卻並顯示 6→0 秒。
- [ ] **Student 木牆**：P1=student 面向右按 G → 前方出現直立木牆；P2 從右側往左走撞牆 → P2 暈眩，只觸發一次。
- [ ] **Roachy**：P1=roachy、P2 在 200px 內，tap G → 第 30 幀看到黃色圈；第 70 幀 P2 已被吸到 P1 旁並暈眩；P2 在 300px 外時不受影響。
- [ ] **Bob**：tap G → Bob 變淡；再 tap G 兩次 → 每次往面向移 120px、第三次無效；5 秒後恢復、HUD 大招開始冷卻 10 秒。
- [ ] **Mystery**：tap G → 0.5 秒後位移約 300px（誤差 ±10px），原點有標記；3 秒後自動回到原點；對牆衝刺時停在牆前。
- [ ] **狗**：`--set dogpos=0,<P1 位置>` → 狗消失、附近出現道具箱；5 秒後狗在出生點重生。
- [ ] **6 種道具**：`--set spawnitem=<0..5>@<P1 位置>` 各截一張 → 分別看到：全畫面黑色遮罩只剩兩個洞（P2 小洞）、加速圖示、減速圖示、暈眩、+5 秒、P1 位置跳到 P2 身上；頭上漂浮文字正確。
- [ ] **舍監**：`--set npcpos=<P1 位置>` → P1 暈眩 2 秒、殼仍在 P1 身上；7 秒內再碰不會再暈。
- [ ] **暫停**：遊戲中 ESC → 暫停選單，持有秒數不增加；「重新開始」→ 回到倒數、秒數歸零。
- [ ] **HUD**：任一截圖中左上／右上面板文字清楚、冷卻扇形與秒數正確、狀態圖示有剩餘秒數。
- [ ] **實機（組員 A）**：完整玩一場 4 角色各一次，確認 60 FPS 順暢、音效（搶奪、加速、狗叫、撿道具、瞬移、勝利）與 BGM 正常、兩人同時按多鍵不吃鍵。
- [ ] 比對 proposal §5 每一條都有對應實作（Demo 前再對一次）。

## 6. 風險與待決問題
- **R1 角色美術來源**：同計畫 001 風險 R1（Student/Roachy/Bob/Mystery 現行美術位於舊名資料夾 `Conan/Angel/Heiji/Kid`），需組員 A 確認可使用。
- **R2 視野縮小在共用畫面的效果**：舊作是分割畫面，只有被影響者看不到；共用畫面無法只遮一人的視野。本計畫改成「全畫面遮罩，只留兩名玩家周圍（被影響者較小）」，效果對雙方都有影響但被影響者較吃虧。若試玩覺得不公平，備案：遮罩只蓋在被影響者周圍以外的半邊畫面，或改為被影響者周圍的「霧圈」。屬實作細節，不影響 proposal 文字。
- **R3 Bob 隱形在共用畫面**：雙方看同一個畫面，無法做到「只有對手看不到」。改為幾乎透明 + 週期閃現；需實機試玩調整透明度與閃現頻率。
- **R4 地圖座標手抄**：tmx 的牆框加上自己量的高台／跳下帶可能有誤差，靠 `--debug-draw` 截圖逐一校正；`rooftop.png` 是預先畫好的整張圖，角色走到矮牆「後面」時仍會畫在牆前（俯視角遮擋不正確），先接受，時間夠再加「前景遮擋圖層」。
- **R5 大圖記憶體**：`grass_background.png` 為 4096×2304，部分舊顯示卡材質上限 4096 剛好可用；若載入失敗就改用純色草地或縮小成 2048×1152 再放大繪製。
- **R6 共用介面不足**：若實作時需要改 001 的 `Character`／`TopDownCharacter`／`Skill`（例如需要新的虛擬函式），依 `AGENTS.md` 先更新計畫並在 PR 標註；本計畫目前判斷不需要。
- **R7 `CrownGame` 過大**：互動判定集中在 `CrownGame` 容易變成上千行；以「每種互動一個 private 函式」（`handleShell()`、`handleDogs()`、`handleItems()`、`handleSupervisor()`、`handleWoodWalls()`）控制在可讀範圍，數值全放 `CrownConfig`。
- **R8 時程**：proposal §14 搶蝸牛殼核心排在 12/1–12/14、技能道具在 12/15–12/21；本計畫步驟 1–6 為核心、7–11 為技能道具，可分兩次 PR 合併。
- 待決：持殼減速 ×0.85、跳下落地減速、Mystery 自動回程 3 秒等非 proposal 明列的數值，Demo 前依試玩調整（輕量流程即可）。

## 7. Demo 解說重點
- **多型一：技能**：「每個角色的大招都是 `Skill` 的子類別，玩家按 G 時程式只呼叫 `skill->tryActivate()`，不用知道是哪個角色——新增角色只要多寫一個子類別。舊作是用一長串 `if (角色名稱 == ...)`，我們改成多型。」
- **多型二：道具**：「道具箱裡放一個 `ItemEffect` 指標，撿到時呼叫 `apply()`；6 種效果是 6 個子類別，亂數只在 `createRandom()` 決定一次。」
- **繼承鏈**：「`CrownPlayer → TopDownCharacter → Character → GameObject`：暈眩與狀態效果在 `Character`，4 方向走路在 `TopDownCharacter`，持殼與跳高台這種搶蝸牛殼才有的規則在 `CrownPlayer`。」
- **介面**：「`CrownGame` 實作 `TopDownWorld::isBlocked()`，角色移動時問世界能不能走，地圖牆和 Student 的木牆都在這裡判斷。」
- **碰撞**：「用腳底的小矩形做 AABB 碰撞，X、Y 分開移動，撞到牆只取消那一軸，所以可以沿著牆滑。衝刺每 8px 檢查一次，避免高速穿牆。」
- **高低差**：「高台用一個矩形表示，紅磚立面是牆；站在立面上緣按下就會跳下，跳下時蝸牛殼掉在原地。」
- **共用鏡頭**：「鏡頭中心是兩人中點，兩人越遠縮越小，用 Allegro 的 transform 一次套用平移與縮放。」
- **視野縮小**：「先畫一張半透明黑色圖，再用特殊的混色模式畫透明圓，把玩家周圍『挖』出來。」
- **資料驅動**：「地圖牆壁、高台、出生點寫在 `crown_rooftop.txt`，程式只負責讀；數值全部在 `CrownConfig`，調平衡不用改邏輯。」
- **與舊作的關係**：「玩法與素材來自組員 A 自己的 Cocos 舊作（助教已同意），程式全部用 C++ 重新設計，例如把技能改成多型、把分割畫面改成共用鏡頭。」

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
2. 🔴 **驗收指令有錯，照做會誤判失敗**（§5）。
   - 「碰撞」項的 `--set p1pos=1150,1700` 標的是「立面正下方」，但 §3.10 規定 `p1pos` 是**世界座標（原圖 ×2）**。紅磚立面在原圖 x 715–1438，等於世界座標 x 1430–2876；世界 x 1150 是原圖 575，在立面左邊的樓梯區，不在下方。應改為 `p1pos=2300,1700`（原圖 1150, 850）。
   - 「Mystery」項沒有指定面向和位置。角色預設朝下，出生點 `spawn_p1` 在原圖 y 820，離下方牆（y 908）只有 176 世界像素，衝刺 300px 一定撞牆，「位移約 300px」不會成立。請在指令中先 `1:P1_RIGHT:tap` 設定面向，並給一個右側淨空 ≥ 320px 的 `p1pos`（例如世界 `1000,1700`，請用 `--debug-draw` 確認）。
   - 請整份檢查：其他用到 `p1pos`／`npcpos`／`spawnitem` 的項目都改成具體的世界座標，不要再出現 `<殼旁>`、`<P1 位置>` 這類待填欄位（見 🟡6）。
3. 🟡 **對 001 共用介面的隱含依賴要明列**（§3.1 開頭、R6）。本計畫需要：`Skill::onOwnerStunned()`（暈眩時中斷衝刺／隱形／蓄力）、`Skill::draw()`（蓄力圈、原點標記）、由子類別決定冷卻起算的 `startCooldown()`、持殼 ×0.85 的速度掛勾，以及同種狀態效果的疊加規則（加速技能 1 秒不能蓋掉道具加速 5 秒；落地減速 1.5 秒不能蓋掉道具減速 5 秒）。這些在 001 目前的草案中都沒有（已在 001 第 1 輪 🔴1、🔴2 提出）。請在本計畫列出依賴清單，並把 R6 的「目前判斷不需要」改成「依賴 001 第 1 輪修正後的介面」。
4. 🟡 **和對打 003 的先後順序**（R8）：半成品影片（12/14，由組員 B 錄）要拍對打的走動／攻擊／死亡，proposal §14 也把對打核心排在 11/30 前、搶蝸牛殼核心排在 12/1 以後。請在 §1 或 R8 寫明：002 在 003 的核心完成後才開始，或 002 只先做步驟 1–6。也請列出步驟 7–11 的刪減順序（例如：嘲諷 → 加速殘影 → 腳步聲 → `EffectSprite` 改用文字），時間不夠時可以照著砍。
5. 🟡 **與舊作規則不同的地方要標明是刻意的改動**（§3.6、§3.7；Demo 時講「重寫」，數值卻寫「舊作」，容易被追問）。
   - **Roachy**：舊作 `triggerAngelEffect()` 是「對手持殼 → 吸過來；對手沒持殼 → 只暈 2 秒不吸」，吸到距離 < 80 時**直接搶殼並讓對手暈 3 秒**（不受搶奪冷卻限制）；而且蓄力中自己被暈眩，計時**仍會繼續**。本計畫改成「一律吸過來並暈 2 秒」「被暈就失效」，符合 proposal §4 的文字。但請寫清楚吸到之後要不要直接搶殼：建議照舊作，吸到時直接搶，否則可能因搶奪冷卻而白吸，玩家會覺得是 bug。
   - **Mystery**：舊作**沒有自動回程**。原點標記 5 秒（`DASH_MARK_DURATION`）內沒按就消失、人留在衝刺終點、開始冷卻。「3 秒後自動回」是依 proposal §4 新增的，表格請標「新設計」。
   - **Bob**：舊作隱形期間每 0.5 秒在「完全可見」和「對手看不到」之間切換，並不是「對手畫面完全看不到」（§3.6 的描述不正確）。共用畫面可以直接沿用 0.5 秒交替的節奏，比 15%／每秒閃 0.1 秒更接近舊作手感。
   - **舍監**：舊作 `NpcController.updateChaseDirection()` 會**追最近的玩家**（玩家在區域內、且不在 7 秒忽略名單中時），不是純粹隨機走。本計畫刪掉了追人，舍監威脅會變很小。建議保留簡單版的追人：方向 = 指向最近玩家的單位向量，約 10 行，也能多一個「AI 移動」的評分點（proposal §11「NPC/狗 AI 遊走」）。若不做，請在 §2「不做」寫明。
   - **狗**：舊作開局 10 秒後才出現、每 10 秒換方向、重生在地圖邊緣隨機點；本計畫改成 2–4 秒換方向、在 `dog_spawn` 重生，屬於新設計，表格請註明。道具撿取距離舊作是 40，本計畫寫 50，也請註明。
   - **持殼減速**：舊作持殼 ×0.85 時**不再套用**道具減速（`handleMovement()` 用 `if (hasCrown) … else if (itemSlow)`）。本計畫要寫明兩者是否疊加。
6. 🟡 **驗收細節**：
   - 「搶奪」項的 `--shot-at 240`：照規則，第 ~211 幀冷卻結束、P1 的暈眩也已解除，兩人仍重疊，殼會被 P1 搶回。請把預期寫成「殼回到 P1 頭上、P2 暈眩」。
   - 「Roachy」項的「第 70 幀已吸到」太剛好（蓄力 60 幀 + 吸附約 6 幀）。建議改成第 80 幀，並寫明 tap 發生在第 1 幀。
   - 「Student 木牆」要寫完整指令（面向、雙方座標、P2 的輸入）。
   - 「跳下高台」要給跳下帶上的具體座標。
7. 🟡 **「撞到木牆會暈眩」的判定方式沒有寫**（§3.6 Student、§3.1 `WoodWall`）。`TopDownWorld::isBlocked()` 是 `const`，只回答能不能走，不能拿來觸發暈眩。請寫明判定方式，例如每幀在 `CrownGame::handleWoodWalls()` 檢查「對手腳底框往四周擴大 2px 後是否和木牆重疊，且該牆尚未觸發」。也請寫明木牆擋不擋放置者自己，以及斜向移動時面向怎麼決定（木牆要橫放還是直放）。
8. 🟡 **`Dog` 與 `DormSupervisor` 的遊走邏輯重複**：兩者都是「隨機方向 + 定時換向 + 撞牆換向 + 碰到玩家觸發」。proposal §10 也寫了 `GameObject → … NPC`。建議抽出 `WanderingNpc : GameObject`（放在 `src/games/crown/`），提供 `wanderUpdate()` 與純虛擬的 `onTouchPlayer(CrownPlayer&)`，狗和舍監各自覆寫。程式碼更少，也多一個繼承與多型的展示點。
9. 🟢 R1 已解決（`Conan`=Student、`Angel`=Roachy、`Heiji`=Bob、`Kid`=Mystery 已確認，不用 `Kazuha`），請刪掉或改成「已確認」。§3.11 的 `CREDITS.md` 中，地圖／角色／狗／舍監／道具的繪者可直接填「吳是悅（已同意沿用，無限制）」，`rooftop.png` 是否含 AI 生成圖塊仍需確認。
10. 🟢 `VisionFog`：寫明遮罩 bitmap 只在建構時建立一次，挖洞後要用 `al_set_blender(ALLEGRO_ADD, ALLEGRO_ONE, ALLEGRO_INVERSE_ALPHA)` 把混色模式恢復成預設，並用 `al_set_target_bitmap` 切回 backbuffer，否則之後的 HUD 會畫錯。
11. 🟢 HUD 的「角色頭像」沒有寫來源。建議直接寫用 `walk_down_0` 裁上半部，避免實作時再去找素材。
12. 🟢 §3.5「暈眩中、空中的玩家不能撿也不能搶」比舊作嚴格（舊作被暈的人仍可以碰別人搶殼）。這樣比較合理，標註「刻意改動」即可。
