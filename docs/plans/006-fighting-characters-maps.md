# 006 — 對打角色差異與地圖（F3）

| 欄位 | 內容 |
|---|---|
| 狀態 | 草稿 |
| 負責組員 | 組員 A |
| 撰寫 AI | Claude |
| 建立日期 | 2026-12-08 |
| 核准日期 | （AI 審查通過即視為核准，組員 A 2026-12-08 授權自主連續實作） |
| 對應 proposal 章節 | §4 角色招式表、地圖；§8 `Skill`、`Projectile` |

## 1. 目標
在計畫 003（F1＋F2）的對打核心上，做出 proposal §4 承諾的**四個角色各自的招式**與**第二張地圖**，讓四個角色玩起來不一樣：
- Student 丟原文書、Roachy 拉人＋拍翅起飛、Bob 射手（筆箭）＋後撤閃步、Mystery 蓄力重拳＋高速衝刺。
- 宿舍頂樓（移動平台）；自由模式可選地圖；故事模式由「守護者」站右側。
- 仍用色塊繪製（美術在計畫 007）。

## 2. 範圍
- **要做**：
  - 角色專屬輕／重攻擊數值與型態（近戰／飛行道具／拉人）。
  - `Projectile`（書、筆、重筆箭）。
  - 四個 H 技能（`Skill` 子類別，多型）。
  - 宿舍頂樓地圖、移動平台（站在上面會跟著移動）。
  - 自由模式開場「選地圖」小畫面（在 `FightingGame` 內，不改大廳）。
  - 故事模式守護者站位（第一關贏家站右側，見 `docs/design/fighting.md` §1）。
  - HUD 技能冷卻顯示。
- **不做**：角色圖片與動畫、背景圖、特效圖、音效與 BGM（計畫 007）；排行榜寫入（組員 B）。

## 3. 設計
| 檔案（`src/games/fighting/`） | 類別 | 職責 |
|---|---|---|
| `FightingConfig.h`（修改） | `CharacterMoves` | 每個角色的輕／重 `AttackData` 與型態（`Melee`／`Shoot`／`Pull`）、技能冷卻 |
| `Projectile.h/.cpp` | `Projectile : GameObject` | 水平飛行、撞到對手套用 `AttackData`、飛出畫面或撞實心地面消失；可被正面格擋 |
| `BookThrowSkill.h/.cpp` | `BookThrowSkill : Skill` | Student：朝前丟原文書（`Projectile`） |
| `FlutterSkill.h/.cpp` | `FlutterSkill : Skill` | Roachy：向上飛 0.6 s（450 px/s），每次滯空限 1 次 |
| `BackstepSkill.h/.cpp` | `BackstepSkill : Skill` | Bob：0.15 s 內往後移 200 px |
| `DashStrikeSkill.h/.cpp` | `DashStrikeSkill : Skill` | Mystery：0.25 s 向前衝 300 px，路徑命中 15 傷害、擊退 500 |
| `PlatformCharacter.*`（修改） | — | 依角色選招式型態；`Shoot` 在判定階段開始時請 `FightingGame` 生成 `Projectile`；`Pull` 命中時把對手拉到身前再擊飛 |
| `FightingMap.*`（修改） | — | `rooftop()`：左低右高兩層屋頂＋中間移動平台；`Platform` 加 `velocity`（移動平台），角色站在上面時跟著位移 |
| `FightingGame.*`（修改） | — | 管理 `std::vector<std::unique_ptr<Projectile>>`；開場選地圖狀態 `MapSelect`（只在自由模式）；故事模式依前一關結果決定站位 |
| `FightingHud.*`（修改） | — | 技能冷卻（沿用 `src/ui/CooldownIcon` 若 main 已有，否則簡單圓弧） |

- **類別名稱**：搶蝸牛殼已有 `MysteryDashSkill`、`RoachPullSkill`，對打技能使用不同名稱避免連結衝突。
- **技能介面**：`Skill::tryActivate()`；`Character::setSkill(0, …)` 放 H 技能。`PlatformCharacter` 讀到 Action3 剛按下 → `skill(0)->tryActivate()`。技能需要生成飛行道具時，透過建構時傳入的 `ProjectileSpawner&`（`FightingGame` 實作的小介面，只有 `spawn(...)` 一個函式）——與搶蝸牛殼的 `TopDownWorld` 同樣做法。
- **角色招式數值**（寫入 `docs/design/fighting.md` §3）：

| 角色 | 輕攻擊 | 重攻擊（能量 100） |
|---|---|---|
| Student | 近戰：書角短打（同共用輕攻擊） | 近戰：橫揮原文書，判定寬 70、擊退 450 |
| Roachy | 近戰：前腳連拍，傷害 4、前搖 0.06 s | 拉人：前方 220 px 內的對手被拉到身前，再甩出（傷害 12、擊退 420） |
| Bob | 射擊：筆（速度 900 px/s、傷害 4、擊退 100、射程到畫面外） | 射擊：拉弓 0.20 s 後重筆箭（速度 1100、傷害 12、擊退 480） |
| Mystery | 近戰：快速出拳（同共用輕攻擊） | 近戰：蓄力重拳，前搖 0.28 s、傷害 14、擊退 500 |

- **故事模式站位**：`session.lastResult` 若為搶蝸牛殼且 P1 勝 → P1 為守護者站右側（交換出生點）；平手或非故事模式照預設。
- **選地圖**：自由模式進場先顯示兩張地圖卡片，任一玩家左右選、F／`,` 確認；Restart 時沿用上次選擇（存在 `FightingGame` 的靜態變數，簡單）。

## 4. 實作步驟
1. 招式資料表與 `Projectile`；Bob 輕／重攻擊改為射擊；截圖驗證筆箭飛行與命中。
2. Roachy 拉人重攻擊；Mystery 蓄力重拳；Student 橫揮。
3. 四個技能；HUD 冷卻。
4. 宿舍頂樓＋移動平台；選地圖；守護者站位。
5. 截圖驗證每個角色的輕／重／技能（`--p1 bob` 等）＋移動平台載人；編譯無警告。
6. 獨立 AI 程式審查 → 修正 → PR → merge。

## 5. 驗收方式
- [ ] 編譯無警告。
- [ ] 四角色各自的輕／重攻擊行為與上表一致；Bob 的筆箭可被正面格擋。
- [ ] 四個技能可用、冷卻顯示正確；Roachy 掉出平台後用拍翅能飛回。
- [ ] 宿舍頂樓移動平台會來回移動，站在上面會被載著走；從移動平台掉下去算場外。
- [ ] 自由模式可選地圖；故事模式第一關贏家站右側。

## 6. 風險與待決問題
- 飛行道具讓 Bob 很強 → 數值集中在 `FightingConfig.h`，試玩後 `tune/`。
- 移動平台與推擠、下穿的互動較複雜 → 先做「站在上面跟著位移」，邊界情況截圖驗證。

---

## 審查紀錄
