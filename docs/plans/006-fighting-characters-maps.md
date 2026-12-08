# 006 — 對打角色差異與地圖（F3）

| 欄位 | 內容 |
|---|---|
| 狀態 | **已完成**（程式審查第 2 輪通過，2026-12-08） |
| 負責組員 | 組員 A |
| 撰寫 AI | Claude |
| 建立日期 | 2026-12-08 |
| 核准日期 | （AI 審查通過即視為核准，組員 A 2026-12-08 授權自主連續實作） |
| 對應 proposal 章節 | §4 角色招式表、地圖；§8 `Skill`、`Projectile` |

## 1. 目標
在計畫 003（F1＋F2）的對打核心上，做出 proposal §4 承諾的**四個角色各自的招式**與**第二張地圖**，讓四個角色玩起來不一樣：
- Student 丟原文書、Roachy 拉人＋拍翅起飛、Bob 射手（筆箭）＋後撤閃步、Mystery 蓄力重拳＋高速衝刺。
- 宿舍頂樓（移動平台）；自由模式選地圖；**故事模式固定宿舍頂樓**；故事模式「守護者」站右側。
- 仍用色塊繪製（美術在計畫 007）。

- **前置條件**：003 F2 merge 到 `main` 後，在 `../final_project_fighting` worktree 從最新 `main` 切分支 `plan/006-fighting-characters-maps`；不碰 `../final_project_crown`。

## 2. 範圍
- **要做**：
  - 角色專屬輕／重攻擊（近戰／射擊／拉人）。
  - `Projectile`（書、筆、重筆箭）與 `ProjectileSpawner` 介面。
  - 四個 H 技能（`Skill` 子類別，多型）。
  - 宿舍頂樓地圖、移動平台（站在上面會被載著走）。
  - 自由模式每次進場顯示「選地圖」（游標預設停在上次的選擇）；**故事模式固定宿舍頂樓、不顯示選地圖**。
  - 故事模式守護者站位。
  - HUD 技能冷卻（`FightingHud` 內自己畫冷卻圓弧，不依賴搶蝸牛殼分支的 `CooldownIcon`）。
- **不做**：角色圖片與動畫、背景圖、特效圖、音效與 BGM（計畫 007）；排行榜寫入（組員 B）。
- **不改共用介面**：`Skill.h`、`Character.h`、`GameSession.h` 都不改。

## 3. 設計
| 檔案（`src/games/fighting/`） | 類別 | 職責 |
|---|---|---|
| `FightingConfig.h`（改） | `struct MoveSet` | 每個角色的輕／重 `AttackData`、型態（`Melee`／`Shoot`／`Pull`）、飛行道具速度、技能冷卻 |
| `ProjectileSpawner.h`（新） | `ProjectileSpawner`（純介面） | 只有 `spawn(擁有者, AttackData, 位置, 方向, 速度)`；`FightingGame` 實作它（與搶蝸牛殼 `TopDownWorld` 同樣做法） |
| `Projectile.h/.cpp`（新） | `Projectile : GameObject` | 水平飛行；飛出畫面或撞實心地面消失；命中一次後消失 |
| `BookThrowSkill.h/.cpp` | `BookThrowSkill : Skill` | Student：朝前丟原文書 |
| `FlutterSkill.h/.cpp` | `FlutterSkill : Skill` | Roachy：向上飛 |
| `BackstepSkill.h/.cpp` | `BackstepSkill : Skill` | Bob：往後閃步 |
| `DashStrikeSkill.h/.cpp` | `DashStrikeSkill : Skill` | Mystery：向前衝刺攻擊 |
| `PlatformCharacter.*`（改） | — | 建構子多接 `ProjectileSpawner&`；依 `MoveSet` 出招；新增 `startForcedMove(速度, 秒數)`（技能用的強制位移，期間不吃走路輸入、不受重力）、`startDashAttack(AttackData, 秒數)`（衝刺期間對外提供判定框）；讀 Action3 → 技能 |
| `FightingMap.*`（改） | — | `rooftop()`；`Platform` 加 `velocity`、移動範圍、`delta`（這一幀位移）；新增 `update(dt)`、`reset()` |
| `FightingGame.*`（改） | 多繼承 `ProjectileSpawner` | 管理 `std::vector<std::unique_ptr<Projectile>>`；新狀態 `MapSelect`；守護者站位；更新順序 |
| `FightingHud.*`（改） | — | 技能冷卻圓弧 |

- **類別名稱**：搶蝸牛殼已有 `MysteryDashSkill`、`RoachPullSkill`，對打技能使用不同名稱避免連結衝突。

### 3.1 角色招式數值（同步寫入 `docs/design/fighting.md` §3）
| 角色 | 輕攻擊 | 重攻擊（能量 100） |
|---|---|---|
| Student | 近戰：書角短打（共用輕攻擊） | 近戰：橫揮原文書，判定寬 70、擊退 450 |
| Roachy | 近戰：前腳連拍，傷害 4、前搖 0.06 s | 拉人：前方 220 px 內（判定寬 220）的對手被拉到身前再甩出，傷害 12、擊退 420 |
| Bob | 射擊：筆，速度 900、傷害 4、擊退 100；**場上同時最多 1 支** | 射擊：拉弓 0.20 s 後重筆箭，速度 1100、傷害 12、擊退 480 |
| Mystery | 近戰：快速出拳（共用輕攻擊） | 近戰：蓄力重拳，前搖 0.28 s、傷害 14、擊退 500 |

### 3.2 技能（冷卻：Student 4 s、Roachy 5 s、Bob 3 s、Mystery 6 s）
- 技能子類別建構子接 `PlatformCharacter&`（轉給 `Skill` 基底的 `Character&`），透過 `PlatformCharacter` 的公開函式作用：
  - `BookThrowSkill` → 經由角色的 `ProjectileSpawner` 生成原文書（速度 700、傷害 15、擊退 300）。
  - `FlutterSkill` → `startForcedMove({0, −450}, 0.6)`；每次滯空只能用 1 次（落地重置）。
  - `BackstepSkill` → `startForcedMove({−面向 × 200 / 0.15, 0}, 0.15)`（約 200 px）。
  - `DashStrikeSkill` → `startDashAttack(衝刺 AttackData: 傷害 15、擊退 500, 0.25)`＋`startForcedMove({面向 × 1200, 0}, 0.25)`（約 300 px）；衝刺期間 `hasActiveHitbox()/attackHitbox()/currentAttack()` 回傳衝刺判定，`FightingGame::checkHits()` 照常處理，**每次衝刺只命中一次**。
- **能不能發動**：`PlatformCharacter` 只在「可以操作、沒有出招、沒有格擋、沒有硬直、沒有強制位移」時才呼叫 `skill(0)->tryActivate()`（Intro／RoundOver 時 `controlEnabled=false`，自然不能用）。
- **被打中斷**：受擊硬直時 `PlatformCharacter` 取消強制位移與衝刺判定（`onOwnerStunned()` 由 `Character::stun` 通知，技能內只需清自己的狀態）。

### 3.3 飛行道具
- 命中流程：呼叫 `receiveHit(AttackData, 飛行方向)`（正面格擋規則相同），有命中停頓；**飛行道具命中加能量 +10**（近戰輕攻擊仍是 +20，避免遠程騷擾太快集滿）。
- 被格擋：防守方照 F2 規則減傷；**攻擊方不被推開**（遠程）；飛行道具消失。
- 生命週期：`startRound()` 清空；命中停頓時凍結（用 `worldDt`）；RoundOver 不再判定；不會打到發射者；雙方飛行道具互相穿過。

### 3.4 拉人（Roachy 重攻擊）
- 判定寬 220。命中且**未被格擋** → 對手 x 移到「攻擊者前緣 + 對手半寬」（y 不變），再立刻套用擊退；被格擋 → 不拉，照格擋規則。

### 3.5 移動平台（宿舍頂樓）
- 吊籃為**可下穿**平台，左右來回 100 px/s。
- 更新順序（`FightingGame::updateFighting`）：①`map.update(worldDt)` 移動平台、記下 `delta` → ②角色 `update(worldDt)`：站在移動平台上的人先加上 `delta.x` → ③推擠 → ④命中。命中停頓與 KO 慢動作時平台用 `worldDt`，一起凍結／變慢。
- `startRound()` 呼叫 `map.reset()` 讓平台回到起點。`pushRoom()` 用平台目前位置計算，移動中也正確。

### 3.6 選地圖與守護者
- **自由模式**：每次進場先進 `MapSelect` 狀態：兩張地圖卡片，任一玩家左右選、F／`,` 確認；游標預設停在 `static int lastMapChoice`（Restart 時按一下確認就能沿用）。
- **故事模式**：固定宿舍頂樓，直接進 Intro。
- **守護者**：故事模式下若 `session.lastResult.game == Crown`，把勝者記到 `static int storyGuardian`；若是 Fighting（結算畫面按 Restart 重打），沿用上次記的值。守護者站右側（交換出生點）；平手或自由模式照預設。

## 4. 實作步驟
1. `MoveSet` 資料表、`ProjectileSpawner`、`Projectile`；Bob 輕／重改為射擊；截圖驗證筆箭飛行、命中、被格擋消失、場上最多 1 支。
2. Roachy 拉人；Mystery 蓄力重拳；Student 橫揮；Roachy 輕攻擊數值。
3. `startForcedMove`／`startDashAttack`；四個技能；HUD 冷卻圓弧。
4. 宿舍頂樓＋移動平台；`MapSelect`；故事模式固定頂樓；守護者站位。
5. 除錯參數：`--set map=lakeside|rooftop`（跳過選地圖）、`--set guardian=p1|p2`；`--p1/--p2 <角色>` 已存在。逐一截圖驗證 §5；編譯無警告。
6. 獨立 AI 程式審查 → 修正 → PR → merge。

## 5. 驗收方式
- [x] 編譯無警告。
- [x] Bob：輕攻擊射出筆（場上最多 1 支）、重攻擊拉弓 0.20 s 後射重筆箭；正面格擋可擋下、筆消失、Bob 不被推開；筆命中 Bob 只加 10 能量。
- [x] Roachy 重攻擊：220 px 內的對手被拉到身前再甩出；被格擋時不拉。
- [x] Student 重攻擊判定寬 70；Mystery 重攻擊前搖 0.28 s、傷害 14。
- [x] 技能冷卻 Student 4／Roachy 5／Bob 3／Mystery 6 秒，HUD 圓弧正確；Bob 閃步約 200 px、Mystery 衝刺約 300 px 且只命中一次；Roachy 掉出平台後拍翅能飛回、一次滯空只能用一次；出招中／格擋中／硬直中按 H 無效。
- [x] 宿舍頂樓：吊籃來回移動並載人、可下穿、命中停頓時一起凍結；從吊籃掉下去算場外；每回合吊籃回起點。
- [x] 自由模式進場顯示選地圖、游標停在上次選擇；故事模式直接在宿舍頂樓開打；故事模式第一關贏家站右側（`--set guardian=p1` 截圖），重打後仍站右側。

## 6. 風險與待決問題
- 飛行道具讓 Bob 很強 → 已限制「場上 1 支、命中 +10 能量」，數值集中在 `FightingConfig.h`，試玩後 `tune/`。
- 移動平台與推擠、下穿的互動 → 依 §3.5 固定順序，截圖驗證邊界情況。
- 守護者用靜態變數記憶：若組員 B 之後在 `GameSession` 加故事進度欄位，改用該欄位（`refactor/`）。

## 7. 試玩清單（給組員 A，12/15 後一次試玩）
| 做什麼 | 應該看到什麼 |
|---|---|
| 自由模式選 Bob，按 F | 射出一支筆，飛到畫面外或打中對手才能再射 |
| Bob 能量滿按 G | 拉弓一下後射出粗的筆箭，打中對手飛很遠 |
| Roachy 能量滿，對手在中距離按 G | 對手被拉過來再甩出去 |
| 各角色按 H | 丟書／拍翅往上飛／往後跳一步／往前衝；HUD 圓弧冷卻 |
| 選宿舍頂樓 | 中間吊籃左右移動，站上去會被載著走 |
| 故事模式第一關由 P1 獲勝後進第二關 | 在宿舍頂樓開打，P1 站右邊 |

## 8. Demo 解說重點
- `Skill` 多型：四個技能都是 `Skill` 子類別，`PlatformCharacter` 只呼叫 `tryActivate()`，不知道是哪一個技能。
- `ProjectileSpawner` 介面：角色和技能只認得「能生飛行道具的東西」，不直接依賴 `FightingGame`，降低耦合。
- `Projectile : GameObject`：和角色一樣有 `update`／`draw`。
- 移動平台載人：先移平台、記下位移，站在上面的人加上同樣的位移。

---

## 審查紀錄

### 第 1 輪審查

| 欄位 | 內容 |
|---|---|
| 審查者 | Claude 獨立子代理 |
| 日期 | 2026-12-08 |
| 判定 | 需修改 |

1. 🔴 Restart 沿用地圖用靜態變數做不到（Restart 與重新進場都走 `createMiniGame`）。
   - **回覆**：改為自由模式每次進場都顯示選地圖、游標預設停在上次選擇（§3.6、§5）。
2. 🔴 技能如何改角色速度、衝刺如何算命中、飛行道具與拉人流程、技能發動條件未定。
   - **回覆**：技能接 `PlatformCharacter&`、新增 `startForcedMove`／`startDashAttack`，不改 `Skill.h`／`Character.h`（§3.2）；飛行道具流程 §3.3；拉人 §3.4；發動條件與中斷 §3.2。
3. 🔴 故事模式用哪張地圖未寫，與 fighting.md §5 衝突。
   - **回覆**：故事模式固定宿舍頂樓、不顯示選地圖（§1、§2、§3.6、§5）。
4. 🟡 前置條件、分支、worktree。 → **回覆**：§1 前置條件已寫。
5. 🟡 `ProjectileSpawner` 未列、誰持有。 → **回覆**：列入檔案表，`PlatformCharacter` 建構子接收，`FightingGame` 多繼承實作；加入 Demo 解說重點。
6. 🟡 移動平台細節。 → **回覆**：§3.5 定義可下穿、更新順序、`worldDt` 凍結、`reset()`、`pushRoom` 用目前位置。
7. 🟡 飛行道具生命週期。 → **回覆**：§3.3。
8. 🟡 守護者 Restart 失效。 → **回覆**：`static int storyGuardian` 在 Crown 結果時記錄、Fighting 重打時沿用（§3.6）。
9. 🟡 驗收要能截圖。 → **回覆**：新增 `--set map=`、`--set guardian=`（`--p1` 已存在），§5 寫出具體數值。
10. 🟢 `CooldownIcon`。 → **回覆**：`FightingHud` 自己畫冷卻圓弧。
11. 🟢 Bob 可能太強。 → **回覆**：場上最多 1 支筆、飛行道具命中 +10 能量。
12. 🟢 Demo 解說重點與試玩清單。 → **回覆**：新增 §7、§8。

### 第 2 輪審查

| 欄位 | 內容 |
|---|---|
| 審查者 | Claude 獨立子代理（新開） |
| 日期 | 2026-12-08 |
| 判定 | **通過**（🔴 0） |

第 1 輪 🔴1–3、🟡4–9、🟢10–12 皆確認已處理。新意見與處理（實作時照此執行，視為本計畫內容）：
1. 🟡 選地圖與建構子 `startRound()`、`--set` 順序。→ **採納**：新增 `beginMatch()`（設定地圖與出生點 → `roundNumber = 0` → `startRound()`）；選地圖確認、`--set map=`、`--set guardian=` 都呼叫它；截圖時 `map=`／`guardian=` 寫在其他 `--set` 前面；`MapSelect` 期間只畫卡片、不更新角色與 HUD。
2. 🟡 移動平台 `delta` 在非 Fighting 狀態殘留。→ **採納**：Intro、RoundOver 也每幀 `map.update(worldDt)`；`reset()` 把 `delta` 歸零。
3. 🟡 Bob「場上最多 1 支」怎麼查。→ **採納**：`ProjectileSpawner` 加 `int countOwnedBy(const Character&) const`；場上已有筆時按 F **不出招**（不進前搖、不空揮）。
4. 🟡 射擊型招式時序。→ **採納**：進入判定階段那一幀生成一次飛行道具，位置＝胸口高度、身體前緣；`Shoot` 型招式 `hasActiveHitbox()` 固定回傳 `false`。
5. 🟡 宿舍頂樓地形數值。→ **採納**：實作時定出座標（兩塊屋頂高差 < 一段跳約 180 px、中間缺口 > 單跳水平距離、吊籃移動範圍涵蓋缺口），同步寫入 `fighting.md` §5 並截圖驗證。
6. 🟡 守護者交換出生點後的面向。→ **採納**：面向依出生點決定（站右側朝左）；守護者站右側的高處是**刻意的守護者優勢**（故事設定：守住蝸牛殼）。
7. 🟢 強制位移細節。→ **採納**：結束時 x 速度歸零、Flutter 結束 y 設 0；強制位移期間不能出招（算進 `isActing()`）；Flutter 期間允許左右微調。
8. 🟢 衝刺被格擋、技能命中能量。→ **採納**：衝刺被格擋立刻結束；技能（丟書、衝刺）命中比照飛行道具 +10 能量。
9. 🟢 技能由誰建立。→ **採納**：`FightingGame::startRound()` 依 `CharacterId` 用 `switch` 建立並 `setSkill(0, …)`；`iconPath` 先傳空字串。
10. 🟢 前置條件。→ 遵守：F2 merge 後才開工。

### 實作自測紀錄（2026-12-08）
- 編譯 `-Wall -Wextra` 無警告。
- 截圖驗證（`--screenshot` + `--debug-draw`）：
  - 選地圖畫面：兩張地圖縮小 0.4 倍畫在卡片裡，左右切換、F 確認。
  - Bob：筆飛行並命中（2 支共 −8 HP、Bob +20 能量）；第一支還在場上時按 F 不出招。重筆箭被正面格擋：P2 只扣 2、Bob 不被推開。
  - Roachy 拉人：對手被拉到身前再甩出。
  - Student 丟書飛行、HUD 冷卻圓弧；Student 重攻擊判定寬 70；Mystery 重攻擊前搖較長（第 138 幀仍在前搖、143 幀出判定）。
  - Roachy 走出湖畔地面掉落 → 拍翅＋按右 → 飛回左平台。
  - Bob 閃步剛好 200 px（修正：最後一幀只移動剩下的時間，原本會多走一幀約 222 px）。
  - Mystery 衝刺命中 15、只命中一次；被格擋只扣 3、立刻停下並被推開。
  - 宿舍頂樓：吊籃載人來回（Intro 期間就載著走 200 px）、下穿吊籃掉進缺口 → 場外判負；`guardian=p1` 時 P1 站右側高處朝左；`--mode story` 直接在宿舍頂樓開打。
- 實作細節決定（計畫未寫死的部分）：
  - `AttackData` 加 `shakeOnHit`（取代 F2 用位址比較「是不是重攻擊」，因為每個角色的重攻擊不同）。
  - 重筆箭命中不加能量（比照所有重攻擊）；筆、原文書、衝刺命中 +10。
  - 拉人的長前腳只在判定階段畫出來。
  - 宿舍頂樓 HUD 名字（藍色）在夜空背景上偏暗 → 計畫 007 換背景時一起調整。

### 程式審查第 1 輪（2026-12-08，Claude 獨立子代理）— 需修改（🔴 1）
- 🔴 同一幀互相命中時，先套用的命中會讓對方硬直、中斷衝刺，第二圈再讀衝刺者的招式就變成輕攻擊（衝刺只打 5）。→ **已修**：`checkHits` 第一圈就記下雙方的招式資料與型態並標記命中，第二圈用記下的資料套用；截圖重現同一情境，衝刺 −15、輕攻擊 −5。
- 🟡 Bob 筆在場上時同一緩衝內的 H 被吃掉。→ **已修**：抽出 `lightBlockedByPen()`，輕攻擊被擋時流程繼續檢查技能。
- 🟢 `countOwnedBy` 連重筆箭也算 → **已修**：多傳 `ProjectileType`，只數筆。`guardian=` 改寫 static、`beginMatch` 換地圖的懸空指標 → 加註解。`Projectile::update` 的 `kill()` 後直接 `return` → 已改。

### 程式審查第 2 輪（2026-12-08，新的 Claude 獨立子代理）— **通過**（🔴 0、🟡 0）
- 確認第 1 輪 🔴／🟡 已修（截圖：衝刺 −15／輕攻擊 −5；筆在飛時可以閃步）。
- 🟢 過時註解與未使用的 `HEAVY_ATTACK`、排版 → **已修**。擊退方向一起記下、衝刺命中後推著對手走 → 試玩後再決定（`tune/`）。
- 🟢 試玩提醒：Bob 閃步、Mystery 衝刺是強制位移，**在平台邊緣使用會直接掉出場外**（刻意設計，不是 bug）。
