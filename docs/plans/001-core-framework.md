# 001 — 核心框架（主迴圈、場景系統、輸入、資源、選單流程、角色基底）

| 欄位 | 內容 |
|---|---|
| 狀態 | 審查中（組員 A 授權：本計畫經獨立 AI 審查通過即視為核准（2026-11-22）） |
| 負責組員 | 組員 A |
| 撰寫 AI | Claude |
| 建立日期 | 2026-11-22 |
| 核准日期 | （審查通過後填） |
| 對應 proposal 章節 | §3 模式與流程、§4 角色（共用基底）、§8 系統功能、§9 操作方式、§10 程式架構 |

## 1. 目標
建立整個合集共用的程式骨架，做完之後：
- `mingw32-make` 可在 PowerShell 與 Git Bash 編譯出 `build/game.exe`，`mingw32-make run` 直接執行。
- 開啟 1280×720 視窗：開場畫面 → 主選單（Start / About / Settings / Leaderboard / Exit）→ 模式選擇（故事／自由）→ 角色選擇 → **搶蝸牛殼場景（本計畫為最小 stub，計畫 002 填滿）** → 結算畫面（Restart / 回大廳或下一關 / 主選單）。
- 所有場景切換都有淡入淡出；每個場景有對應 BGM；遊戲中 ESC 開暫停選單（繼續 / 重新開始 / 音量 / 回大廳或主選單）。
- 提供 `Character` 基底（HP、暈眩、狀態效果、技能冷卻、動畫）與 `TopDownCharacter`，之後對打可再加 `PlatformCharacter`。
- 提供截圖除錯參數，讓看不到視窗的 AI 也能用 PNG 驗證畫面。

## 2. 範圍
- **要做**：
  - `Makefile`、`src/main.cpp`、`Game`（Allegro 初始化、事件佇列、**固定 60 FPS 更新**）。
  - `Scene` 抽象類別、`SceneManager`（切換 + 淡入淡出）、`MiniGame` 抽象類別（暫停處理、結束→結算）。
  - `InputManager`（P1：WASD + F/G/H；P2：方向鍵 + `,` `.` `/`；ESC 暫停；選單用 Enter/滑鼠也可）。
  - `ResourceManager`（圖片／字型／音效快取，找不到檔案時用洋紅色佔位圖不當機）、`AudioManager`（BGM 切換、BGM/音效音量）。
  - 場景：`TitleScene`（開場畫面）、`MainMenuScene`（封面）、`AboutScene`、`ModeSelectScene`、`LobbyScene`（**最小可用**）、`CharacterSelectScene`、`ResultScene`、`PlaceholderScene`（Settings、Leaderboard、劇情、未完成關卡的佔位）。
  - UI 元件：`Button`、`ButtonMenu`、`PauseMenu`、`CooldownIcon`（HUD 冷卻圖示，002 與對打共用）。
  - 實體：`GameObject`、`Character`、`TopDownCharacter`、`Skill`（抽象）、`Animation`、`CharacterInfo`（4 角色資料表）、`StatusEffect`。
  - 工具：`Vec2`、`Rect`、`Cooldown`、`Random`（可設種子）。
  - `CrownGame` **stub**：兩名 `TopDownCharacter` 可在空場地走動，按除錯鍵可直接判勝負進結算，用來驗證整條流程。
  - 截圖除錯參數 `--screenshot`（見 §3.6）。
  - 從舊作複製本計畫需要的素材並登記 `assets/CREDITS.md`（見 §3.7）。
- **不做**（明確排除）：
  - Settings 實際內容（音量存檔）、Leaderboard 內容、`SaveManager`、劇情系統、大廳細節 → **組員 B**，本計畫只做佔位畫面與介面。
  - 對打、`PlatformCharacter` 實作 → 之後的對打計畫；本計畫只確保 `Character` 介面能擴充。
  - 搶蝸牛殼的完整玩法 → 計畫 002。
  - 手把、按鍵自訂、全螢幕切換、多語系。

## 3. 設計

### 3.1 檔案與類別
**標 ★ 者為共用介面（`src/core|entities|ui` 的 `.h`），之後修改需在計畫／PR 標註，讓組員 A 審查。**

| 檔案 | 類別 | 職責 |
|---|---|---|
| `Makefile` | — | 編譯 `src/` 下所有 `.cpp` 到 `build/obj/`，產出 `build/game.exe`；`run`、`clean` 目標 |
| `src/main.cpp` | — | 解析命令列 → `DebugOptions`，建立 `Game` 並 `run()` |
| ★ `src/core/Game.h/.cpp` | `Game` | Allegro 與 addon 初始化、視窗 1280×720、60 FPS timer、事件迴圈；擁有各 Manager 與 `GameSession` |
| ★ `src/core/Scene.h/.cpp` | `Scene`（抽象） | `onEnter/onExit/update(dt)/draw()` 純虛擬介面；`applyDebugOption(key,value)` 預設空實作 |
| ★ `src/core/SceneManager.h/.cpp` | `SceneManager` | 持有目前場景；`changeScene(unique_ptr<Scene>)` 觸發 0.3 秒淡出 → 換場景 → 0.3 秒淡入；轉場中不更新輸入 |
| ★ `src/core/InputManager.h/.cpp` | `InputManager` | 鍵盤事件 → 按鍵狀態；`isDown(player, Action)`、`wasPressed(player, Action)`；選單用 `menuUp/Down/Left/Right/Confirm/Back()`；滑鼠位置與點擊；`injectKey()` 給模擬輸入用 |
| ★ `src/core/ResourceManager.h/.cpp` | `ResourceManager` | `bitmap(path)`、`font(path,size)`、`sample(path)`，`std::map` 快取，解構時釋放 |
| ★ `src/core/AudioManager.h/.cpp` | `AudioManager` | `playBgm(path)`（同首不重播、循環）、`stopBgm()`、`playSfx(path, gainScale)`、`setBgmVolume/setSfxVolume`（0~1，給 B 的 Settings 用） |
| ★ `src/core/GameSession.h` | `GameSession`、`GameResult`（struct） | 跨場景資料：模式（故事／自由）、P1/P2 角色、目前小遊戲、故事進度、最近一場結果 |
| `src/core/DebugOptions.h/.cpp` | `DebugOptions` | 解析 `--screenshot`、`--input`、`--seed`、`--p1/--p2`、`--set`、`--shot-at`、`--debug-draw` |
| ★ `src/scenes/MiniGame.h/.cpp` | `MiniGame : Scene`（抽象） | 所有小遊戲的共同父類別：ESC 開關 `PauseMenu`、暫停時不呼叫 `updateGame`；`finish(GameResult)` 存結果並切到 `ResultScene` |
| `src/scenes/SceneFactory.h/.cpp` | `SceneFactory` | `createByName(name, game)`（截圖用）、`createMiniGame(GameId, game)`（Restart 與大廳共用） |
| `src/scenes/StoryFlow.h/.cpp` | `StoryFlow` | 故事模式順序的唯一控制點：`start(game)`、`next(game)`；本計畫中劇情與第二、三關都導向 `PlaceholderScene`，**組員 B 之後替換劇情場景** |
| `src/scenes/TitleScene.h/.cpp` | `TitleScene` | 開場畫面：封面 + 閃爍「按任意鍵開始」 |
| `src/scenes/MainMenuScene.h/.cpp` | `MainMenuScene` | 封面背景 + 標題 + 5 個按鈕 |
| `src/scenes/AboutScene.h/.cpp` | `AboutScene` | 製作人員與素材來源（讀 `assets/data/about.txt`，可捲動） |
| `src/scenes/PlaceholderScene.h/.cpp` | `PlaceholderScene` | 通用佔位畫面：標題 + 說明 + 「確認繼續」或「返回」；建構時傳入下一步要做什麼（`std::function<void()>`） |
| `src/scenes/ModeSelectScene.h/.cpp` | `ModeSelectScene` | 故事模式／自由模式／返回 |
| `src/scenes/LobbyScene.h/.cpp` | `LobbyScene` | **最小佔位大廳**（組員 B 之後重做）：搶蝸牛殼（可進）、對打／織圍巾（灰色「製作中」）、排行榜（佔位）、回主選單 |
| `src/scenes/CharacterSelectScene.h/.cpp` | `CharacterSelectScene` | 雙人同時選角；兩人都確認 0.5 秒後進下一步（故事→`StoryFlow`，自由→小遊戲） |
| `src/scenes/ResultScene.h/.cpp` | `ResultScene` | 共用結算：勝者走路動畫 + 勝負文字 + 數據；Restart / 下一關（故事）或回大廳（自由）/ 主選單 |
| ★ `src/ui/Button.h/.cpp` | `Button` | 矩形 + 文字 + 三態底圖（normal/hover/pressed）；`contains(x,y)` |
| ★ `src/ui/ButtonMenu.h/.cpp` | `ButtonMenu` | 一組按鈕的鍵盤（上下＋確認）與滑鼠操作，回傳被選中的索引 |
| ★ `src/ui/PauseMenu.h/.cpp` | `PauseMenu` | 半透明遮罩 + 繼續 / 重新開始 / BGM 音量 ◀▶ / 音效音量 ◀▶ / 回大廳或主選單 |
| ★ `src/ui/CooldownIcon.h/.cpp` | `CooldownIcon` | 畫技能圖示，冷卻中蓋上依比例縮小的暗色扇形 + 剩餘秒數 |
| ★ `src/entities/GameObject.h/.cpp` | `GameObject`（抽象） | 位置 `pos`（腳底點）、`alive`、`update/draw` 純虛擬、`sortY()`（深度排序用） |
| ★ `src/entities/Character.h/.cpp` | `Character : GameObject`（抽象） | 玩家編號、角色 ID、HP、暈眩、狀態效果、技能欄（最多 3 格）、速度倍率；`update()` 統一更新計時後呼叫子類別 `updateControl()` |
| ★ `src/entities/TopDownCharacter.h/.cpp` | `TopDownCharacter : Character` | 俯視角 4 方向移動 + 走路動畫 + 大招動畫、軸分離滑牆碰撞、透明度（隱形用）、暈眩星星 |
| ★ `src/entities/TopDownWorld.h` | `TopDownWorld`（介面） | `virtual bool isBlocked(const Rect& feet, const TopDownCharacter& who) const = 0;` 由各場景實作（stub 場地、002 的 `CrownGame`） |
| ★ `src/entities/Skill.h/.cpp` | `Skill`（抽象） | 擁有者、`Cooldown`、圖示；`tryActivate()`（冷卻好且未暈眩才呼叫 `activate()`）、`update(dt)`、`cooldownRatio()` |
| ★ `src/entities/StatusEffect.h` | `StatusType`（enum）、`StatusEffect`（struct） | 狀態種類：SpeedUp、SlowDown、Blind、Invisible、TimeBonus、Teleport（後兩者只顯示圖示）；剩餘時間、數值 |
| ★ `src/entities/Animation.h/.cpp` | `Animation` | 一串影格 + fps；`update(dt)`、`reset()`、`currentFrame()` |
| ★ `src/entities/CharacterInfo.h/.cpp` | `CharacterId`（enum）、`CharacterInfo` | 4 角色資料表：顯示名稱、素材資料夾、定位、搶蝸牛殼大招說明、對打技能說明 |
| ★ `src/utils/Vec2.h/.cpp` | `Vec2` | 2D 向量：加減乘、長度、正規化 |
| ★ `src/utils/Rect.h/.cpp` | `Rect` | AABB：`overlaps`、`contains`、`center` |
| ★ `src/utils/Cooldown.h/.cpp` | `Cooldown` | 總時間 + 剩餘時間；`start()`、`update(dt)`、`ready()`、`ratio()` |
| ★ `src/utils/Random.h/.cpp` | `Random` | 包裝 `std::mt19937`，可用 `--seed` 固定，截圖可重現 |
| `src/games/crown/CrownGame.h/.cpp` | `CrownGame : MiniGame, TopDownWorld` | **本計畫只做 stub**：草地背景 + 外框牆 + 兩名角色可走；除錯鍵 `1`/`2` 讓 P1/P2 直接獲勝 → 結算（計畫 002 改寫整個檔案） |

### 3.2 類別關係
```
Game ─擁有→ SceneManager ─擁有→ Scene（目前場景）
     ├擁有→ InputManager / ResourceManager / AudioManager / Random
     └擁有→ GameSession（模式、角色、結果）

Scene（抽象）
 ├ TitleScene / MainMenuScene / AboutScene / PlaceholderScene
 ├ ModeSelectScene / LobbyScene / CharacterSelectScene / ResultScene
 └ MiniGame（抽象，組合 PauseMenu）
     └ CrownGame（同時實作 TopDownWorld 介面）  ← 之後：FightingGame、KnittingGame

GameObject（抽象）
 └ Character（抽象，組合 Skill×N、StatusEffect 清單、Animation）
     ├ TopDownCharacter（本計畫）  ← 002：CrownPlayer 繼承它
     └ PlatformCharacter（之後的對打計畫）

Skill（抽象）← 002：BoostSkill、WoodWallSkill…；對打計畫：各自技能子類別
```
- **繼承**：所有場景繼承 `Scene`，所有小遊戲繼承 `MiniGame`；角色繼承 `Character`。
- **多型**：`SceneManager` 只認得 `Scene*`，呼叫 `update/draw` 時自動跑到子類別；`Character::update()` 呼叫純虛擬 `updateControl()`；`Skill::activate()` 由各技能子類別實作。
- **封裝**：成員變數 private/protected，外部只能透過函式（例如 `stun()`、`addEffect()`）改變角色狀態。

### 3.3 重要介面（草案，實作時可微調命名，但結構不變）
```cpp
// Scene.h
class Scene {
public:
    explicit Scene(Game& game);
    virtual ~Scene() = default;
    virtual void onEnter() {}          // 切入時：播 BGM、初始化
    virtual void onExit() {}
    virtual void update(double dt) = 0;
    virtual void draw() = 0;
    virtual void applyDebugOption(const std::string& key, const std::string& value) {}
protected:
    Game& game;
};

// Character.h（節錄）
class Character : public GameObject {
public:
    Character(int playerIndex, CharacterId id, int maxHp);
    void update(double dt) override;           // 更新暈眩、效果、技能冷卻 → updateControl(dt)
    void stun(double seconds);                 // 取較長者，呼叫 onStunned()
    bool isStunned() const;
    void addEffect(StatusType type, double seconds, double value = 1.0); // 同種覆蓋並重設時間
    bool hasEffect(StatusType type) const;
    double speedMultiplier() const;            // SpeedUp 相乘、SlowDown 相除
    void setSkill(int slot, std::unique_ptr<Skill> skill);
    Skill* skill(int slot);
    void takeDamage(int amount); void heal(int amount); int hp() const;  // 對打用，搶蝸牛殼不用
protected:
    virtual void updateControl(double dt) = 0; // 子類別：讀輸入、移動、動畫
    virtual void onStunned() {}                // 子類別：打斷衝刺、解除隱形等
};
```
- 速度、暈眩、狀態都放在 `Character`，**對打與搶蝸牛殼共用**；只有「怎麼移動」放在子類別（俯視角 vs 平台重力）。
- `TopDownCharacter` 不直接認識搶蝸牛殼地圖，只透過 `TopDownWorld::isBlocked()` 問「這個腳底框能不能站」，所以 stub 場地與 002 的屋頂都能用同一個角色類別。
- 角色位置 `pos` 定義為**腳底中心點**；碰撞用腳底小框（約 50×28），畫圖時圖片底部對齊腳底，俯視角深度排序用 `pos.y`。

### 3.4 主迴圈（固定 60 FPS）
- `ALLEGRO_TIMER` 每 1/60 秒觸發一次；每次 timer 事件呼叫 `sceneManager.update(1.0/60)`（dt 固定，物理與計時都穩定），然後設 `redraw = true`。
- 事件佇列空了且 `redraw` 才畫一次 → `al_flip_display()`；電腦慢時會跳過繪圖但不跳過更新。
- 每幀結束 `input.endFrame()` 清掉「這幀剛按下」旗標。
- 視窗關閉事件或選單 Exit → `running = false`。

### 3.5 輸入對應（proposal §9）
| 動作 | P1 | P2 |
|---|---|---|
| 上下左右 | W S A D | ↑ ↓ ← → |
| Action1（加速／輕攻擊） | F | `,` |
| Action2（大招／重攻擊） | G | `.` |
| Action3（技能／防禦） | H | `/` |
| 暫停 | ESC | ESC |
- 選單：任一玩家的上下鍵移動游標；F、`,`、Enter、Space 確認；ESC、G、`.` 返回；滑鼠移上去 hover、左鍵點擊。
- 角色選擇：P1 用 A/D 換角、F 確認、G 取消；P2 用 ←/→、`,`、`.`，兩人互不干擾。允許兩人選同一角色（用 P1 藍框 / P2 紅框標示）。

### 3.6 截圖除錯參數（給 AI 驗證畫面）
```
build/game.exe --screenshot <scene> <frames> <out.png> [選項]
  <scene>     title | menu | about | settings | leaderboard | mode | lobby | charselect | crown | result
  <frames>    要模擬的幀數（每幀 dt = 1/60）
選項：
  --p1 <student|roachy|bob|mystery>  --p2 <...>     設定角色（預設 student / roachy）
  --mode <story|free>                               設定模式
  --seed <n>                                        固定亂數（預設 12345）
  --input "<幀>:<P1|P2>_<UP|DOWN|LEFT|RIGHT|A1|A2|A3>:<down|up|tap>;..."  模擬按鍵，也支援 ESC、ENTER
  --set <key>=<value>                               交給場景 applyDebugOption（例：result winner=2）
  --shot-at <f1,f2,...>                             另外在指定幀存 <out>_<幀>.png
  --debug-draw                                      畫出碰撞框等除錯線條
```
- 截圖模式下**不等 timer**，盡快跑完 N 次 update + draw，以免截圖時間受電腦速度影響；第 N 幀畫完後 `al_save_bitmap(out, al_get_backbuffer(display))`（若 backbuffer 存檔失敗，改為先畫到 1280×720 離屏 bitmap 再存）並結束程式，回傳碼 0。
- 截圖模式跳過淡入淡出（直接顯示目標場景），並把音量設 0（避免測試時發聲）。
- 實作階段用 Read 工具開 PNG 檢查畫面。

### 3.7 素材（本計畫複製；來源均為 `reference/crown-cocos/assets/`）
| 新路徑 | 來源 | 用途 |
|---|---|---|
| `assets/images/ui/title_king_of_the_house.png` | `image/UI/King_of_the_House.png` | 封面標題圖 |
| `assets/images/ui/menu_background.png` | `image/UI/mainmenu_background.png` | 封面背景（蝸牛殼房子） |
| `assets/images/ui/button.png`、`button_hover.png`、`button_pressed.png` | `image/UI/button*.png` | 一般按鈕 |
| `assets/images/ui/button_wide.png`、`button_wide_hover.png`、`button_wide_pressed.png` | `image/UI/button2*.png` | 寬按鈕（模式選擇） |
| `assets/images/ui/select_background.png` | `image/UI/selectchara_bg.png` | 角色選擇背景 |
| `assets/images/ui/text_box.png`、`arrow_decor.png` | `image/UI/` 同名 | 文字框、選角箭頭 |
| `assets/images/ui/icon_dizzy.png`、`icon_speed_up.png`、`icon_slow.png`、`icon_blind.png`、`icon_time.png`、`icon_teleport.png` | `image/UI/dizzy.png` 等 | 狀態圖示（`TopDownCharacter` 暈眩星星、HUD） |
| `assets/images/characters/<角色>/walk_<up|down|left|right>_<0-3>.png` | 見下方對照 | 走路 4 方向 × 4 格 |
| `assets/images/characters/<角色>/ult_<up|down|left|right>_<0-3>.png` | 同上，檔名第三碼為 1 者 | 大招姿勢 |
| `assets/fonts/cubic_11.ttf` | `image/UI/Cubic_11.ttf` | 中文像素字型 |
| `assets/fonts/manaspace.ttf` | `image/UI/MANASPC.TTF` | 數字／英文 |
| `assets/audio/bgm/menu.ogg` 或 `.mp3` | `audio/bgm/bgm_menu1.mp3` | 選單 BGM（見風險：mp3 支援） |
| `assets/audio/bgm/lobby.*` | `audio/bgm/bgm_menu2.mp3` | 模式選擇／大廳／選角 BGM |
| `assets/audio/bgm/result.*` | `audio/bgm/bgm_gameover.mp3` | 結算 BGM |
| `assets/audio/sfx/click.wav`、`select.wav` | `audio/sfx/sfx_click.wav`、`resources/audio/sfx/select.wav` | 按鈕音效 |
| `assets/data/about.txt` | 自寫 | About 頁文字（製作人員 + 素材來源摘要） |

**角色圖對照（重要，需組員 A 確認，見風險 R1）**：舊作檔名為 `方向.影格.是否大招.png`（方向 0 上、1 下、2 左、3 右）。實際檢視圖片後發現四位角色的現行美術放在舊名資料夾裡：
| 角色 | 來源資料夾 | 內容 |
|---|---|---|
| student | `image/Conan/` | 黑髮灰衣學生（與 `character2/` 相同，但多了大招影格） |
| roachy | `image/Angel/` | 觸角棕衣蟑螂（與 `character1/` 相同，但多了大招影格） |
| bob | `image/Heiji/` | 淺色頭髮、灰吊帶褲 |
| mystery | `image/Kid/` | 問號燈泡頭、黑西裝 |
`image/Kazuha/` 才是真正的舊版遺留角色，不使用；`Conan/*.gif` 不使用。複製時只換名字，不改內容。

- 所有素材在 `assets/CREDITS.md` 登記：角色／UI 繪者「待補」；`King_of_the_House.png`、`mainmenu_background.png` 來源「待確認（可能為 AI 生成）」；Cubic 11（ACh-K，SIL OFL 1.1）、Manaspace（codeman38，待確認授權文字）；BGM 來源「待確認」；`sfx_click.wav` 等來源「待確認」。
- 複製用指令（`cp`）只在本機執行一次，不寫成腳本 commit。

### 3.8 畫面設計
- **TitleScene**：`menu_background` 等比放大裁切填滿 1280×720；左半部放 `title_king_of_the_house`（縮到約 380×380），其上用 Cubic 11 大字「清大宿舍抽籤季」（帶深色描邊）；底部閃爍「按任意鍵開始」。
- **MainMenuScene**：同背景（稍微壓暗）、左側標題縮小，右側直列 5 個按鈕：開始遊戲 / 關於 / 設定 / 排行榜 / 離開。
- **ModeSelectScene**：兩個寬按鈕「故事模式」「自由模式」+ 下方一行說明文字（目前游標所指模式的介紹）。
- **LobbyScene（佔位）**：標題「大廳（自由模式）」+ 清單；右下角小字「大廳細節由組員 B 實作」。
- **CharacterSelectScene**：`select_background`；中間 4 張角色卡（`walk_down_0` 放大 + 名稱 + 定位）；P1 藍框、P2 紅框游標；下方分別顯示兩人所選角色的大招說明與「已確認」狀態。
- **ResultScene**：勝者在畫面中走一段路（`walk_right` 動畫）後停下，大字「P1 獲勝！」；顯示雙方數據（由 `GameResult` 提供標籤與數值，例如「持有秒數 30.0 / 17.4」、「用時 1:42」）。
- **PauseMenu**：全畫面黑色 50% 遮罩 + 置中面板。

## 4. 實作步驟
1. **Makefile + 空視窗**：`SHELL=cmd.exe`（Windows 下固定用 cmd 語法，避免 PowerShell / Git Bash 行為不同），`pkg-config` 取得 Allegro 旗標，`-std=c++17 -Wall -Wextra -MMD -MP`；`src/main.cpp` 開 1280×720 視窗、60 FPS timer、ESC 關閉。驗證可編譯執行。
2. **utils**：`Vec2`、`Rect`、`Cooldown`、`Random`。
3. **core**：`InputManager`（含 `injectKey`）、`ResourceManager`（含洋紅色佔位圖）、`AudioManager`（`al_reserve_samples(16)`；BGM 用 `ALLEGRO_SAMPLE_INSTANCE` 循環）、`Scene`、`SceneManager`（淡入淡出）、`GameSession`、`Game`。
4. **DebugOptions + 截圖模式**：先用一個測試場景存出 PNG，確認 `al_save_bitmap` 流程可行（此步若失敗就改離屏 bitmap 方案）。
5. **複製素材**並登記 `CREDITS.md`；寫 `assets/data/about.txt`。
6. **UI 元件**：`Button`、`ButtonMenu`、`PauseMenu`、`CooldownIcon`。
7. **場景**：`TitleScene` → `MainMenuScene` → `AboutScene` → `PlaceholderScene` → `ModeSelectScene` → `LobbyScene` → `SceneFactory`、`StoryFlow`。每做一個就截圖確認。
8. **entities**：`GameObject`、`Animation`、`CharacterInfo`、`StatusEffect`、`Skill`、`Character`、`TopDownWorld`、`TopDownCharacter`。
9. **CharacterSelectScene**、`MiniGame`、`CrownGame` stub、`ResultScene`，串起「故事」與「自由」兩條流程。
10. **BGM 接上**各場景 `onEnter()`；按鈕音效。
11. 全流程截圖驗收（§5），清掉警告，`Plan.md` 的計畫清單／進度由組員 A 或主對話更新（本計畫不動 `Plan.md`）。

## 5. 驗收方式
- [ ] `mingw32-make` 在 PowerShell（PATH 含 `C:\msys64\ucrt64\bin`）與 Git Bash 都能編譯，**0 warning**；`mingw32-make clean` 可清掉 `build/`。
- [ ] repo 內新增的原始碼只有 `.cpp/.h`；沒有 commit 任何腳本、`build/`、`*.exe`。
- [ ] `game.exe --screenshot title 30 t.png` → 看得到蝸牛殼房子背景、King of the House 標題圖、「清大宿舍抽籤季」中文字（非方塊）、「按任意鍵開始」。
- [ ] `--screenshot menu 30 m.png` → 5 個按鈕文字正確，第一個為 hover 狀態。
- [ ] `--screenshot menu 30 m2.png --input "5:P1_DOWN:tap;10:P1_DOWN:tap"` → hover 移到第 3 個（設定）。
- [ ] `--screenshot settings 10 s.png`、`leaderboard`、`lobby` → 佔位畫面文字清楚標示「由組員 B 實作」。
- [ ] `--screenshot about 10 a.png` → 製作人員與素材來源顯示。
- [ ] `--screenshot mode 10 mo.png` → 兩個模式按鈕 + 說明。
- [ ] `--screenshot charselect 40 c.png --input "5:P1_RIGHT:tap;8:P2_LEFT:tap;12:P1_A1:tap"` → P1 框在 Roachy 並顯示「已確認」，P2 框在 Mystery（從 Student 往左繞回）。
- [ ] `--screenshot crown 60 g.png --input "1:P1_RIGHT:down;1:P2_UP:down"` → stub 場地中 P1 已往右移、P2 已往上移，並播放走路影格（`--shot-at 10,20` 兩張圖腳步不同）。
- [ ] `--screenshot crown 30 p.png --input "5:ESC:tap"` → 暫停選單出現；`--input "5:ESC:tap;10:ESC:tap"` → 選單關閉且角色在暫停期間位置不變。
- [ ] `--screenshot result 120 r.png --set winner=2 --p2 bob` → Bob 走路後停下，顯示「P2 獲勝！」與數據、三個按鈕。
- [ ] 實際開視窗手動跑一次（組員 A）：故事模式 標題→主選單→故事→選角→（劇情佔位）→搶蝸牛殼 stub→按 `1` →結算→下一關（佔位）→主選單；自由模式 主選單→大廳→搶蝸牛殼→選角→stub→按 `2`→結算→Restart 回到同一遊戲同角色→ESC→回大廳。每次切換都有淡入淡出、BGM 依場景切換且同首不重播。
- [ ] 暫停選單調整 BGM 音量時，正在播放的 BGM 音量立刻改變。
- [ ] 刪掉（或改名）一張圖片時程式不當機，畫面出現洋紅色方塊並在 stderr 印出缺少的路徑。
- [ ] 每個類別都能用一兩句話說明職責（見 §7）。

## 6. 風險與待決問題
- **R1 角色素材資料夾**：交辦說明寫 `Conan/Heiji/Kid/Angel/Kazuha` 為舊版遺留不使用，但實際檢視後 Student/Roachy/Bob/Mystery 的現行美術（含大招影格）**只在** `Conan/Angel/Heiji/Kid` 中；`character1/2` 只是 Roachy/Student 的無大招副本，Bob 與 Mystery 沒有其他來源。本計畫採用「只換資料夾名、內容不變」的作法，**需組員 A 確認**；若不同意，Bob、Mystery 將沒有圖可用。
- **R2 mp3 支援**：Allegro acodec 在 MSYS2 版本通常支援 mp3（minimp3），實作第 10 步先測；若不支援，用 MSYS2 的 `ffmpeg` 在本機一次性轉 `.ogg`（不 commit 指令）。
- **R3 Makefile 在不同終端機的 shell 差異**：mingw32-make 在有 `sh.exe` 的環境（Git Bash）與沒有的環境（PowerShell）行為不同；以 `SHELL=cmd.exe` 固定解決，驗收兩種終端機都要測。
- **R4 截圖存 backbuffer**：部分驅動 `al_save_bitmap(al_get_backbuffer())` 可能失敗或全黑；備案為所有繪圖先畫到離屏 bitmap 再貼上（只在截圖模式啟用）。
- **R5 鍵盤鬼鍵（ghosting）**：兩人同時按多鍵時部分鍵盤會吃鍵（P2 的 `, . /` 與方向鍵同側）；屬硬體限制，Demo 前用實機測，必要時於 proposal 允許範圍內調整按鍵（需同步 proposal §9）。
- **R6 與組員 B 的介面**：B 的 Settings、Leaderboard、Lobby、劇情會接在 `Scene`、`AudioManager`、`GameSession`、`StoryFlow` 上。這些 `.h` 合併後若要改，需走計畫流程並在 PR 標註。
- **R7 字型**：Cubic 11 若缺字（罕用字）會顯示空白；選單文字限制在常用字並在截圖驗收。
- 待決：遊戲正式名稱（proposal §1 標 ⚠️，暫用「清大宿舍抽籤季」+ King of the House）。

## 7. Demo 解說重點
- **主迴圈**：「我們用 Allegro timer 每 1/60 秒送一個事件，每個事件固定更新一次，所以遊戲速度不受電腦快慢影響；畫面只在事件處理完才畫。」
- **場景系統（多型）**：「所有畫面都繼承抽象類別 `Scene`，`SceneManager` 只存一個 `Scene` 指標，呼叫 `update/draw` 時會執行到實際子類別的版本——這就是多型。切場景時先淡出、換掉指標、再淡入。」
- **MiniGame**：「三款小遊戲都繼承 `MiniGame`，暫停選單和結束後跳結算畫面只寫一次，子類別只要實作 `updateGame/drawGame`。」
- **角色繼承**：「`Character` 放兩款遊戲共通的東西（暈眩、狀態效果、技能冷卻），`TopDownCharacter` 只負責俯視角怎麼走；之後對打加 `PlatformCharacter` 只要寫重力和跳躍。」
- **`TopDownWorld` 介面**：「角色不認識地圖，只問世界『這格能不能站』，所以同一個角色類別可以放在不同地圖。」
- **資源快取**：「同一張圖只載入一次，用 `std::map` 記住，程式結束時統一釋放，避免記憶體洩漏。」
- **輸入**：「按鍵事件轉成『玩家 1 的 Action1』這種抽象動作，遊戲邏輯不直接寫死鍵盤代碼，換鍵只要改一張表。」
- **截圖除錯模式**：開發用工具，可說明「能固定亂數種子與輸入，重現同一個畫面來除錯」。

---

## 審查紀錄
<!-- 每一輪審查貼在這裡，格式見 docs/templates/review_template.md。撰寫 AI 修改後在每條意見下方回覆處理方式。 -->

### 第 1 輪審查

| 欄位 | 內容 |
|---|---|
| 審查者 | Claude 獨立子代理 |
| 日期 | 2026-11-22 |
| 判定 | 需修改 |

> 審查依據：`AGENTS.md`、`docs/workflow.md`、`docs/rules/project_rule.md`、`docs/proposal/proposal.md`（含 main 上已更新的 §6 對打、§9 操作、§13 分工）、`main:docs/design/fighting.md`、`Plan.md`；並抽查 `reference/crown-cocos/assets/scripts/` 的 `PlayerController.ts`、`SkillConfig.ts`、`Crown.ts`、`Item.ts`。

#### 檢查清單
- [x] 規則：只用 Allegro + C++、有 OOP、無抄襲／模板相似風險（素材複製用一次性指令、不進 repo；截圖除錯也是 C++）
- [x] 與 proposal 一致（§3 流程、§8 主選單／暫停／淡入淡出／BGM、§10 架構都有對應；B 的部分正確地只做佔位）
- [ ] 時程可行、沒有過度設計（偏大，見 🟡5）
- [ ] 檔案放在正確資料夾、命名符合 `AGENTS.md`（`MiniGame`、`TopDownCharacter` 位置，見 🟡4）
- [ ] 不會破壞對方負責的模組；共用介面變更已說明（★ 介面本身有缺口，見 🔴1–🔴3）
- [x] 組員能在 Demo 時解釋（§7 解說重點清楚）
- [ ] 驗收方式具體可檢查（大致具體，但截圖可重現性與 Makefile 細節要補，見 🟡6、🟡7）

#### 意見
1. 🔴 **`Character::addEffect()` 的「同種覆蓋並重設時間」會讓效果互相吃掉**（§3.3 `addEffect` 註解、§3.1 `StatusEffect`）。002 中加速技能（SpeedUp ×1.5、1 秒）、Roachy 蓄力加速（1 秒）、道具加速（5 秒）都是 `SpeedUp`；落地減速（÷2、1.5 秒）和道具減速（÷1.5、5 秒）都是 `SlowDown`。照現在的規則，撿到 5 秒加速後按 F，剩下的 4 秒會被 1 秒蓋掉；跳下高台會把道具減速換成 1.5 秒。舊作 `PlayerController.handleMovement()` 是把加速技能、Roachy 加速、道具加速分開相乘。
   - 改法（擇一，寫進 §3.3）：(a) 同種效果取「剩餘時間較長者」和「數值較大者」，不會縮短；或 (b) `addEffect` 多一個 `source`（例如 `"boost"`、`"item"`），同 source 才覆蓋，`speedMultiplier()` 把所有 SpeedUp 相乘、所有 SlowDown 相除。建議 (a)，比較好解釋。另外寫明 `speedMultiplier()` 的組合方式，讓 002 的「持殼 ×0.85」有地方掛（見 🔴2）。
2. 🔴 **★ `Skill`／`Character` 介面少了 002 與 003 一定會用到的掛勾**，等於 002 一開工就得改共用 `.h`（002 §3.1 卻寫「本計畫不修改共用介面」）。請在 §3.3 補完：
   - `Skill`：
     - `virtual void onOwnerStunned() {}`：002 的 `CrownPlayer::onStunned()` 要中斷衝刺／隱形／蓄力。沒有這個掛勾，`CrownPlayer` 就得認得具體技能類別，「只透過 `Skill*` 操作」的多型說法也就不成立。
     - `virtual void draw() {}`：Roachy 範圍圈、Mystery 原點標記這類技能自己的畫面。
     - `protected: void startCooldown()`：由子類別決定冷卻何時起算。4 個大招的起算時間點都不一樣（按下、木牆消失、隱形結束、回到原點），基底 `tryActivate()` 不可以自動開始冷卻。
     - `virtual bool canActivate() const`：預設是「冷卻好且未暈眩」；003 的技能是「消耗 50 能量」，沒有冷卻（`fighting.md` §4），需要覆寫。
   - `Character`：
     - 寫明 `updateControl(dt)` **暈眩中也照樣呼叫**（由子類別自己忽略輸入）。對打受擊硬直時仍要套重力與擊退，搶蝸牛殼的空中動畫也不能在暈眩時停住。
     - `takeDamage()` 改成 `virtual`，或加 `virtual int modifyIncomingDamage(int)`，讓 003 的防禦（傷害 ×0.2、不受擊退）和 Bob 無敵 0.3 秒有地方覆寫。
     - `speedMultiplier()` 改成 `virtual`，或另開 `virtual double extraSpeedScale() const { return 1.0; }`，讓 `CrownPlayer` 的持殼 ×0.85 不必改基底。
     - 面向（facing）：決定放在 `Character`（例如 `Vec2 facing()` 虛擬函式），還是各子類別自己處理。木牆、衝刺、瞬移、對打攻擊方向都要用到。
3. 🔴 **★ `GameResult`／`ResultScene` 不能表示合作關和平手，組員 B 接不了**（§3.1 `GameSession.h`、`ResultScene`；§3.8）。目前 ResultScene 只有「勝者走路 + P1 獲勝」。織圍巾是合作（成功／失敗，proposal §7），對打可能平手（`fighting.md` §1）；排行榜要「最快獲勝時間」「各角色勝場」「織圍巾最高分」（proposal §8）。這些是 B 直接依賴的共用 struct，之後再改就是跨人改介面。
   - 改法：在 §3.3 列出 `GameResult` 欄位，例如 `GameId game`、`enum class Outcome { P1Win, P2Win, Draw, CoopClear, CoopFail }`、`CharacterId p1Char, p2Char`、`double elapsedSeconds`、`int score`、`std::vector<std::pair<std::string,std::string>> stats`（顯示用的標籤與數值）；`GameId` 的 enum 也定在同一個檔。ResultScene 的驗收加一條 `--set outcome=coopclear`：兩人一起顯示「合作成功」。
4. 🟡 **資料夾位置**：
   - `MiniGame` 是三款小遊戲（含 B 的 `KnittingGame`）的共同父類別，但放在 `src/scenes/`，不屬於 `AGENTS.md` 定義的共用介面範圍（`src/core|entities|ui` 的 `.h`），修改時不會被規則強制標註。建議移到 `src/core/MiniGame.h/.cpp`。
   - 反過來，`TopDownCharacter`、`TopDownWorld` 目前只有搶蝸牛殼用。依 `AGENTS.md`「只有一款小遊戲用到 → `src/games/<遊戲>/`；不確定就先放小遊戲資料夾」，應放 `src/games/crown/`。若要留在 `entities/`，要在 §3.1 寫明預計共用的對象（例如 B 的大廳是否走路）。
   - `StatusEffect` 的 enum 放了搶蝸牛殼專屬的 `TimeBonus`、`Teleport`（而且只是為了顯示圖示）。建議共用 enum 只留通用的 SpeedUp／SlowDown／Blind／Invisible，「只顯示圖示 1.5 秒」交給 `CrownHud` 處理，避免以後每加一個道具都要改共用 `.h`。
5. 🟡 **範圍偏大，和 proposal §14 時程衝突**：§14 寫 11/22–11/30 要完成「框架 + 主選單 + **對打核心（走動／攻擊／死亡）**」，而半成品影片（12/14，組員 B 錄）要拍的是對打。001 本身約 35 個類別，再加上完整的截圖腳本系統。建議：
   - 把以下延後或簡化：`AboutScene` 的捲動（先固定一頁）、`ResultScene` 的勝者走路動畫（先放靜態圖）、`TitleScene` 與 `MainMenuScene` 合併、`--shot-at` 和 `--debug-draw`（等 002 需要時再加）、`CooldownIcon`（移到 002，第一個用到的計畫才做）。
   - 在 §6 寫明 001 → 003（對打核心）→ 002 的優先順序，或說明 002 在什麼情況下可以和 003 並行。
6. 🟡 **截圖驗收的可重現性**（§3.6）：
   - 截圖模式要忽略真實滑鼠位置與按鍵。目前選單支援滑鼠 hover，如果游標剛好停在視窗內，`menu` 截圖「第一個為 hover」會不穩定。
   - 寫明 `al_save_bitmap` 必須在 `al_flip_display()` **之前**呼叫（flip 之後 backbuffer 內容不保證）。
   - 定義 `tap`：第 f 幀按下、第 f+1 幀放開。
   - 寫明 `--set` 可以重複出現多次（002 驗收要連用好幾個 `--set`）。
   - `--shot-at` 的檔名規則要明確（`g.png` 會變成 `g_10.png`，不是 `g.png_10.png`）。
7. 🟡 **Makefile 細節**（§4 步驟 1、R3）：
   - GNU make 沒有遞迴 wildcard。要寫 `rwildcard` 函式，或明列 `src/*/ src/games/*/` 這些層級。
   - `SHELL=cmd.exe` 之下建立 `build/obj/...` 子資料夾要用 `if not exist $(subst /,\,$(@D)) mkdir $(subst /,\,$(@D))`；`clean` 用 `if exist build rmdir /s /q build`。
   - 只用相對路徑，不用 `$(CURDIR)`，因為 repo 路徑 `NTHU GRADE 3` 有空白，make 處理含空白的路徑會出錯。
   - 列出 pkg-config 的模組：`allegro-5 allegro_main-5 allegro_image-5 allegro_font-5 allegro_ttf-5 allegro_primitives-5 allegro_audio-5 allegro_acodec-5`。
   - §3.3 的 `applyDebugOption(const std::string& key, const std::string& value) {}` 在 `-Wextra` 下會出現 unused-parameter 警告，跟驗收的「0 warning」矛盾；參數名稱要省略或加 `/*key*/`。
8. 🟡 **素材路徑基準**：只說「`mingw32-make run`」不夠。若有人在 `build/` 裡直接雙擊 `game.exe`，相對路徑 `assets/...` 會找不到。建議 `Game` 啟動時用 `al_get_standard_path(ALLEGRO_RESOURCES_PATH)` 取得 exe 所在資料夾，再往上一層 `al_change_directory`；並在驗收加一條「從 `build/` 執行也能載入素材」。
9. 🟡 **操作表沒跟上 main 的 proposal §9**（§3.5）：main 上的 proposal 已改成 Action3 =「對打：技能」，防禦改為**按住 S／↓**，下穿為 **S+W／↓+↑**。請把 §3.5 表格與 §3.1 `InputManager` 說明同步，並寫明 `isDown(player, Down)` 和 `wasPressed(player, Up)` 可以同時查，供 003 組合鍵使用。另外要釐清選角時 P1 按 G：已確認時是「取消確認」，未確認時是「回上一頁」，不要和選單的「G 返回」衝突。
10. 🟡 **組員 B 接手點要更穩定**：
    - `LobbyScene` 寫死「對打、織圍巾灰色製作中」，003 完成時組員 A 就得去改 B 負責的大廳。建議 `SceneFactory` 提供 `bool isAvailable(GameId)`，大廳只讀這個函式。
    - `StoryFlow` 由誰維護要寫清楚（劇情是 B，關卡順序是 A），建議放進 R6。
    - `AudioManager` 補 `bgmVolume()`、`sfxVolume()` getter，讓 B 的 Settings 可以讀現在的值並存檔。
11. 🟡 **proposal §4「勝利／失敗表情」沒有歸屬**：ResultScene 只有勝者走路。請在 ResultScene 同時顯示敗者（例如失敗姿勢或變暗），或在 §2「不做」寫明由哪一份計畫負責。故事結局 `EndingScene`（proposal §10）也請在 `StoryFlow` 說明：001 先用 Placeholder，由 B 實作。
12. 🟢 R1 已解決：角色圖對應已確認（`Conan`=Student、`Angel`=Roachy、`Heiji`=Bob、`Kid`=Mystery，不用 `Kazuha`），§3.7 的「需組員 A 確認」與 R1 可以改成「已確認（2026-11-22）」。`CREDITS.md` 的角色與 UI 繪者可直接填「吳是悅（已同意沿用，無限制）」，不必寫「待補」。
13. 🟢 BGM 檔較大（mp3 數 MB），可以考慮改用 `al_load_audio_stream` 串流播放，避免整首解碼到記憶體；`AudioManager` 的介面不用變。
14. 🟢 `SceneManager::changeScene()` 請寫明「只記錄下一個場景，等目前的 `update()` 跑完才換」（截圖模式跳過淡入淡出時也一樣），避免場景在自己的 `update()` 裡被刪掉。
15. 🟢 狀態欄寫「組員 A 授權：審查通過即視為核准」，請在通過時把核准日期和授權來源（例如對話日期）填進「核准日期」，符合 `workflow.md` ⑥。
