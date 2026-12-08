# 001 — 核心框架（主迴圈、場景系統、輸入、資源、選單流程、角色基底）

| 欄位 | 內容 |
|---|---|
| 狀態 | M1 已完成，由 PR #1 交付（核准：2026-11-22，AI 第 2 輪審查通過，依組員 A 授權） |
| 負責組員 | 組員 A |
| 撰寫 AI | Claude |
| 建立日期 | 2026-11-22 |
| 核准日期 | 2026-11-22（依組員 A 2026-11-22 對話授權：獨立 AI 審查通過即視為核准；第 2 輪判定通過） |
| 對應 proposal 章節 | §3 模式與流程、§4 角色（共用基底）、§8 系統功能、§9 操作方式、§10 程式架構 |
| 修訂 | v2（2026-11-22）：依第 1 輪審查修改，回覆見文末 |

> M1 試玩後的全螢幕與搶蝸牛殼結算演出見 [004 顯示與結算增補](004-fullscreen-crown-views.md)，已於 2026-11-22 核准。

## 1. 目標
建立整個合集共用的程式骨架，做完之後：
- `mingw32-make` 可在 PowerShell 與 Git Bash 編譯出 `build/game.exe`，`mingw32-make run` 直接執行；在 `build/` 裡雙擊 exe 也能找到素材。
- 正常啟動為無邊框全螢幕，畫面以 1280×720 的邏輯畫布等比放大（見 004）：開場畫面 → 主選單（Start / About / Settings / Leaderboard / Exit）→ 模式選擇（故事／自由）→ 角色選擇 → **搶蝸牛殼場景（本計畫為最小 stub，計畫 002 填滿）** → 結算畫面（Restart / 下一關或回大廳 / 主選單）。
- 所有場景切換都有淡入淡出；每個場景有對應 BGM；遊戲中 ESC 開暫停選單（繼續 / 重新開始 / 音量 / 回大廳或主選單）。
- 提供 `Character` 基底（HP、能量、暈眩、狀態效果、面向、技能、受傷掛勾），**介面已涵蓋對打（計畫 003）所需**；本計畫另在 `src/games/crown/` 實作 `TopDownCharacter`。
- 提供截圖除錯參數，讓看不到視窗的 AI 也能用 PNG 驗證畫面。

### 開發安排（組員 A 2026-11-22 決定）
001 與 002 由 AI 現在依序完成；003（對打核心）由組員 A 之後親自實作，建在本計畫的 `Character`、`MiniGame`、`ResultScene` 上。因此本計畫的共用介面要一次把 003 會用到的掛勾留好（§3.3）。

## 2. 範圍
- **要做**：
  - `Makefile`、`src/main.cpp`、`Game`（Allegro 初始化、事件佇列、**固定 60 FPS 更新**、素材路徑基準、固定全螢幕及滑鼠座標換算）。
  - `Scene` 抽象類別、`SceneManager`（延後切換 + 淡入淡出）、`MiniGame` 抽象類別（暫停處理、結束→結算）。
  - `InputManager`（依 proposal §9；ESC 暫停；選單也可用 Enter 與滑鼠）。
  - `ResourceManager`（圖片／字型／音效快取，缺檔用洋紅色佔位圖不當機）、`AudioManager`（BGM 串流切換、BGM/音效音量讀寫）。
  - 場景：`TitleScene`（開場畫面）、`MainMenuScene`（封面）、`AboutScene`（單頁，不捲動）、`ModeSelectScene`、`LobbyScene`（**最小佔位**）、`CharacterSelectScene`、`ResultScene`（勝／敗／平手／合作成功／合作失敗）、`PlaceholderScene`（Settings、Leaderboard、劇情、結局、未完成關卡）。
  - UI 元件：`Button`、`ButtonMenu`、`PauseMenu`。
  - 共用實體：`GameObject`、`Character`、`Skill`（抽象）、`Animation`、`CharacterInfo`、`StatusEffect`。
  - 搶蝸牛殼資料夾內：`TopDownWorld`（介面）、`TopDownCharacter`、`CrownGame` **stub**。
  - 工具：`Vec2`、`Rect`、`Cooldown`、`Random`（可設種子）。
  - 截圖除錯參數（§3.6）。
  - 複製本計畫需要的素材並登記 `assets/CREDITS.md`（§3.7）。
- **不做**（明確排除）：
  - Settings 內容與存檔、Leaderboard 內容、`SaveManager`、劇情系統、結局畫面 `EndingScene`、大廳細節 → **組員 B**；本計畫只做佔位畫面與介面（`AudioManager` 音量 getter/setter、`GameResult`、`StoryFlow`、`SceneFactory::isAvailable`）。
  - `PlatformCharacter` 與對打 → 計畫 003（組員 A）；本計畫只保證 `Character` 介面足夠。
  - 搶蝸牛殼完整玩法、`CooldownIcon`（第一個用到的是 002）→ 計畫 002。
  - About 頁捲動、手把、按鍵自訂、顯示模式切換。
  - 「勝利／失敗表情」：本計畫 ResultScene 以「勝者走路、敗者變暗站立」呈現；若之後補畫專用表情影格，由補畫素材的計畫（003 美術）替換圖片即可，不改程式結構。

## 3. 設計

### 3.1 檔案與類別
**標 ★ 者為共用介面（`src/core|entities|ui` 的 `.h`），之後修改需在計畫／PR 標註，讓組員 A 審查。**

| 檔案 | 類別 | 職責 |
|---|---|---|
| `Makefile` | — | 見 §3.9 |
| `src/main.cpp` | — | 解析命令列 → `DebugOptions`，建立 `Game` 並 `run()` |
| ★ `src/core/Game.h/.cpp` | `Game` | Allegro 與 addon 初始化、設定素材路徑基準、視窗 1280×720、60 FPS timer、事件迴圈；擁有各 Manager 與 `GameSession` |
| ★ `src/core/Scene.h/.cpp` | `Scene`（抽象） | `onEnter/onExit/update(dt)/draw()`；`applyDebugOption(key,value)` 預設空實作 |
| ★ `src/core/SceneManager.h/.cpp` | `SceneManager` | `changeScene(unique_ptr<Scene>)` **只記錄下一個場景**，等目前 `update()` 跑完才換；正常模式 0.3 秒淡出 → 換 → 0.3 秒淡入，轉場中不更新場景 |
| ★ `src/core/MiniGame.h/.cpp` | `MiniGame : Scene`（抽象） | 三款小遊戲共同父類別：ESC 開關 `PauseMenu`、暫停時不呼叫 `updateGame`；`finish(GameResult)` 存結果並切到 `ResultScene`；純虛擬 `updateGame/drawGame` |
| ★ `src/core/InputManager.h/.cpp` | `InputManager` | 鍵盤事件 → 按鍵狀態；`isDown(player, Action)`、`wasPressed(player, Action)`（可同時查不同 Action，支援 003 的組合鍵）；`menuUp/Down/Left/Right/Confirm()`、`backPressed()`；滑鼠位置與點擊；`injectKey()` 給模擬輸入；`setRealInputEnabled(false)` 給截圖模式；`wasKeyPressed(int allegroKeycode)`（**僅除錯用**，例如 stub 的 `1`／`2` 鍵，003 測試也可用） |
| ★ `src/core/ResourceManager.h/.cpp` | `ResourceManager` | `bitmap(path)`、`font(path,size)`、`sample(path)`（音效），`std::map` 快取，解構時釋放 |
| ★ `src/core/AudioManager.h/.cpp` | `AudioManager` | `playBgm(path)`（`al_load_audio_stream` 串流、循環、同首不重播）、`stopBgm()`、`playSfx(path, gainScale)`、`setBgmVolume/bgmVolume()`、`setSfxVolume/sfxVolume()`（0~1，給 B 的 Settings 讀寫） |
| ★ `src/core/GameSession.h` | `GameMode`、`GameId`、`Outcome`（enum）、`GameResult`、`GameSession`（struct） | 跨場景資料，見 §3.3 |
| `src/core/DebugOptions.h/.cpp` | `DebugOptions` | 解析 §3.6 的參數 |
| `src/scenes/SceneFactory.h/.cpp` | `SceneFactory` | `createByName(name, game)`（截圖用）、`createMiniGame(GameId, game)`（大廳、Restart、StoryFlow 共用）、`isAvailable(GameId)`（大廳據此決定按鈕能不能按，003/B 完成時只改這個函式） |
| `src/scenes/StoryFlow.h/.cpp` | `StoryFlow` | 故事模式順序的唯一控制點：`start(game)`、`next(game)`。順序：劇情 0 → 搶蝸牛殼 → 劇情 1 → 對打 → 劇情 2 → 織圍巾 → 結局。本計畫中劇情、結局、對打、織圍巾都是 `PlaceholderScene` |
| `src/scenes/TitleScene.h/.cpp` | `TitleScene` | 開場畫面：封面 + 閃爍「按任意鍵開始」 |
| `src/scenes/MainMenuScene.h/.cpp` | `MainMenuScene` | 封面背景 + 標題 + 5 個按鈕 |
| `src/scenes/AboutScene.h/.cpp` | `AboutScene` | 製作人員與素材來源（讀 `assets/data/about.txt`，單頁） |
| `src/scenes/PlaceholderScene.h/.cpp` | `PlaceholderScene` | 通用佔位：標題 + 說明 + 「確認繼續」；建構時傳入「確認後做什麼」（`std::function<void()>`） |
| `src/scenes/ModeSelectScene.h/.cpp` | `ModeSelectScene` | 故事模式／自由模式／返回 |
| `src/scenes/LobbyScene.h/.cpp` | `LobbyScene` | **最小佔位大廳**（組員 B 之後重做）：三款小遊戲按鈕（依 `isAvailable` 顯示可按或灰色「製作中」）、排行榜（佔位）、回主選單 |
| `src/scenes/CharacterSelectScene.h/.cpp` | `CharacterSelectScene` | 雙人同時選角；兩人都確認 0.5 秒後進下一步 |
| `src/scenes/ResultScene.h/.cpp` | `ResultScene` | 共用結算，依 `Outcome` 顯示（§3.8）；Restart / 下一關（故事）或回大廳（自由）/ 主選單 |
| ★ `src/ui/Button.h/.cpp` | `Button` | 矩形 + 文字 + 三態底圖（normal/hover/pressed）+ 可停用（灰色）；`contains(x,y)` |
| ★ `src/ui/ButtonMenu.h/.cpp` | `ButtonMenu` | 一組按鈕的鍵盤（上下＋確認）與滑鼠操作，回傳被選中的索引；跳過停用按鈕 |
| ★ `src/ui/PauseMenu.h/.cpp` | `PauseMenu` | 遮罩 + 繼續 / 重新開始 / BGM 音量 ◀▶ / 音效音量 ◀▶ / 回大廳或主選單（依模式）；**暫停選單開著時按 ESC ＝ 繼續**（由 `MiniGame` 統一處理，`PauseMenu` 本身不讀 ESC） |
| ★ `src/entities/GameObject.h/.cpp` | `GameObject`（抽象） | 位置 `pos`（腳底點，**protected**，外部用 public `position()`／`setPosition()`）、`alive`（`isAlive()`／`kill()`）、`update/draw` 純虛擬、`sortY()` |
| ★ `src/entities/Character.h/.cpp` | `Character : GameObject`（抽象） | 見 §3.3 |
| ★ `src/entities/Skill.h/.cpp` | `Skill`（抽象） | 見 §3.3 |
| ★ `src/entities/StatusEffect.h` | `StatusType`（enum）、`StatusEffect`（struct） | 只放通用種類：`SpeedUp`、`SlowDown`、`Blind`、`Invisible`；欄位：種類、來源字串、剩餘秒數、數值 |
| ★ `src/entities/Animation.h/.cpp` | `Animation` | 一串影格 + fps；`update(dt)`、`reset()`、`currentFrame()` |
| ★ `src/entities/CharacterInfo.h/.cpp` | `CharacterId`（enum）、`CharacterInfo` | 4 角色資料表：顯示名稱、素材資料夾、定位、搶蝸牛殼大招說明、對打技能說明 |
| ★ `src/utils/Vec2.h/.cpp`、`Rect.h/.cpp`、`Cooldown.h/.cpp`、`Random.h/.cpp` | `Vec2`、`Rect`、`Cooldown`、`Random` | 向量、AABB、冷卻計時、可設種子的亂數 |
| `src/games/crown/TopDownWorld.h` | `TopDownWorld`（介面） | `virtual bool isBlocked(const Rect& feet, const TopDownCharacter& who) const = 0;` |
| `src/games/crown/TopDownCharacter.h/.cpp` | `TopDownCharacter : Character` | 俯視角 8 向移動（面向取最後移動方向）+ 4 方向走路動畫 + 大招影格、軸分離滑牆碰撞、透明度、暈眩星星 |
| `src/games/crown/CrownGame.h/.cpp` | `CrownGame : MiniGame, TopDownWorld` | **本計畫只做 stub**：草地 + 外框牆 + 兩名角色可走；除錯鍵 `1`/`2` 讓 P1/P2 直接獲勝（計畫 002 改寫） |

> M1 實作時另加兩個小工具（不影響其他介面）：★ `src/core/AssetPaths.h`（`AssetPaths`：共用素材路徑常數集中一處，素材改名只改這裡）、★ `src/ui/UiDraw.h/.cpp`（`UiDraw`：描邊文字、背景圖填滿、面板等靜態繪圖函式）。

> M1 素材路徑修正：共用標頭 ★ `src/core/AssetPaths.h` 的主選單、大廳與結算 BGM 常數改指向現有的 `.ogg` 檔案。

> `TopDownCharacter`／`TopDownWorld` 依 `AGENTS.md`「只有一款小遊戲用到 → `src/games/<遊戲>/`」放在搶蝸牛殼資料夾；若之後 B 的大廳要讓角色走動，再走計畫流程搬到 `entities/`。

### 3.2 類別關係
```
Game ─擁有→ SceneManager ─擁有→ Scene（目前場景）+ 待切換的下一個場景
     ├擁有→ InputManager / ResourceManager / AudioManager / Random
     └擁有→ GameSession（模式、角色、故事進度、最近結果）

Scene（抽象）
 ├ TitleScene / MainMenuScene / AboutScene / PlaceholderScene
 ├ ModeSelectScene / LobbyScene / CharacterSelectScene / ResultScene
 └ MiniGame（抽象，組合 PauseMenu）
     └ CrownGame（另實作 TopDownWorld）   ← 003：FightingGame；B：KnittingGame

GameObject（抽象）
 └ Character（抽象：HP、能量、暈眩、效果、面向、技能）
     ├ TopDownCharacter（本計畫，crown 資料夾）← 002：CrownPlayer
     └ PlatformCharacter（計畫 003）

Skill（抽象）← 002：BoostSkill、WoodWallSkill…；003：BookThrowSkill…
```
- **繼承**：所有畫面繼承 `Scene`，小遊戲繼承 `MiniGame`，角色繼承 `Character`。
- **多型**：`SceneManager` 只認得 `Scene*`；`Character::update()` 呼叫純虛擬 `updateControl()`；`Skill::activate()` 由子類別實作；`Character::modifyIncomingDamage()` 由對打角色覆寫成防禦減傷。
- **封裝**：成員變數 private/protected，外部只能透過 `stun()`、`addEffect()`、`takeDamage()` 等函式改狀態。

### 3.3 共用介面（草案，命名可微調、結構不變）
```cpp
// ---------- GameSession.h ----------
enum class GameMode { Story, Free };
enum class GameId { Crown, Fighting, Knitting };
enum class Outcome { P1Win, P2Win, Draw, CoopClear, CoopFail };

struct GameResult {
    GameId game = GameId::Crown;
    Outcome outcome = Outcome::Draw;
    CharacterId p1Char{}, p2Char{};
    double elapsedSeconds = 0;     // 排行榜：搶蝸牛殼最快獲勝時間
    int score = 0;                 // 排行榜：織圍巾分數
    // 結算畫面顯示用的「標籤, 數值」，例如 {"P1 持有秒數","30.0"}
    std::vector<std::pair<std::string, std::string>> stats;
};

struct GameSession {
    GameMode mode = GameMode::Free;
    CharacterId p1Char{}, p2Char{};
    GameId currentGame = GameId::Crown;
    int storyStep = 0;             // StoryFlow 使用
    GameResult lastResult;
};

// ---------- Scene.h ----------
class Scene {
public:
    explicit Scene(Game& game);
    virtual ~Scene() = default;
    virtual void onEnter() {}
    virtual void onExit() {}
    virtual void update(double dt) = 0;
    virtual void draw() = 0;
    virtual void applyDebugOption(const std::string& /*key*/, const std::string& /*value*/) {}
protected:
    Game& game;
};

// ---------- Skill.h ----------
class Skill {
public:
    Skill(Character& owner, double cooldownSeconds, const std::string& iconPath);
    virtual ~Skill() = default;
    bool tryActivate();                    // canActivate() 為真才呼叫 activate()
    virtual void update(double dt);        // 預設：更新冷卻；子類別覆寫時先呼叫父類別
    virtual void draw() {}                 // 技能自己的畫面（範圍圈、原點標記）
    virtual void onOwnerStunned() {}       // 擁有者被暈眩：中斷蓄力、衝刺、隱形…
    virtual bool isActive() const { return false; }  // HUD 顯示「使用中」
    double cooldownRatio() const;          // 0 = 可用，1 = 剛開始冷卻
    double cooldownRemaining() const;
    const std::string& iconPath() const;
protected:
    virtual bool canActivate() const;      // 預設：冷卻好且擁有者未暈眩；003 能量技能覆寫成「能量 ≥ 50」
    virtual bool activate() = 0;           // 回傳是否真的發動
    void startCooldown();                  // 由子類別決定何時開始冷卻（基底不自動開始）
    Character& owner;
    Cooldown cooldown;
};

// ---------- Character.h（節錄） ----------
class Character : public GameObject {
public:
    Character(int playerIndex, CharacterId id, int maxHp);
    void update(double dt) override;  // 1. 更新暈眩、效果、技能  2. 一律呼叫 updateControl(dt)（暈眩中也呼叫）
    void draw() override = 0;

    // HP（對打用）
    void takeDamage(int amount);                      // 實際扣 modifyIncomingDamage(amount)
    void heal(int amount);
    int hp() const; int maxHp() const; bool isDead() const;
    // 能量（對打用，上限 100）
    void addEnergy(int amount); bool spendEnergy(int amount); int energy() const;
    // 暈眩／硬直
    void stun(double seconds);                        // 取剩餘較長者；呼叫 onStunned() 與每個技能的 onOwnerStunned()
    bool isStunned() const; double stunRemaining() const;
    // 狀態效果
    void addEffect(StatusType type, double seconds, double value, const std::string& source);
    bool hasEffect(StatusType type) const;
    double effectRemaining(StatusType type) const;    // 同種取最長者，給 HUD
    void clearEffect(StatusType type, const std::string& source);
    virtual double speedMultiplier() const;           // 預設：所有 SpeedUp 數值相乘 ÷ 所有 SlowDown 數值相乘
    // 面向
    Vec2 facing() const;                              // 單位向量；俯視角 8 向、平台只有 ±x
    // 擊退（預設不處理；PlatformCharacter 覆寫成設定速度）
    virtual void applyKnockback(const Vec2& /*impulse*/) {}
    // 技能（最多 3 格）
    void setSkill(int slot, std::unique_ptr<Skill> skill);
    Skill* skill(int slot);
protected:
    virtual void updateControl(double dt) = 0;        // 子類別讀輸入、移動、動畫；暈眩中自行忽略輸入
    virtual void onStunned() {}
    virtual int modifyIncomingDamage(int amount) { return amount; }  // 003：防禦時 ×0.2、無敵時 0
    double effectProduct(StatusType type, const std::string& skipSource = "") const;  // 給子類別覆寫 speedMultiplier 用
    void setFacing(const Vec2& dir);
};
```
**狀態效果規則**（照舊作：不同來源的加速會相乘）：
- 效果以「種類 + 來源」區分。同種類同來源再次加入 → 剩餘時間與數值都取**較大者**（不會被較短的蓋掉）；不同來源各自計時並存。
- 例：加速技能（來源 `"boost"`，×1.5、1 秒）和道具加速（來源 `"item"`，×1.5、5 秒）同時存在時，速度 ×2.25，1 秒後只剩道具的 ×1.5。
- `speedMultiplier()` 是 `virtual`，002 的 `CrownPlayer` 覆寫成「持殼 ×0.85，且持殼時忽略來源為 `"item"` 的減速」（舊作行為）。
- **003 對打需要的掛勾**（依 `docs/design/fighting.md`）：HP 與 `takeDamage`、防禦減傷（`modifyIncomingDamage`）、Bob 瞬移後無敵（同上回傳 0）、擊退（`applyKnockback`）、能量（`addEnergy/spendEnergy`）、受擊硬直（`stun`，`updateControl` 暈眩中仍被呼叫以套用重力）、面向（`facing`）、能量技能（覆寫 `Skill::canActivate`）。**場外判定**屬於對打規則，由 `FightingGame` 用角色位置判斷，不放進 `Character`。

### 3.4 主迴圈（固定 60 FPS）
- `ALLEGRO_TIMER` 每 1/60 秒觸發一次；每個 timer 事件呼叫 `sceneManager.update(1.0/60)`（dt 固定），再 `input.endFrame()`，設 `redraw = true`。
- 事件佇列空了且 `redraw` 才畫一次。正常模式將畫布等比繪製至無邊框全螢幕後呼叫 `al_flip_display()`，滑鼠使用同一倍率與偏移反算座標。電腦慢時可跳過繪圖，更新仍以固定步長執行。
- `SceneManager::update()`：先更新目前場景，**之後**才處理待切換場景，避免場景在自己的 `update()` 裡被刪掉。
- 素材路徑基準：`Game` 初始化時用 `al_get_standard_path(ALLEGRO_RESOURCES_PATH)` 取得 exe 所在資料夾；若該處沒有 `assets/`，往上一層找（`build/game.exe` → repo 根目錄），找到後 `al_change_directory()`。之後程式內一律用 `assets/...` 相對路徑。

### 3.5 輸入對應（依 main 上 proposal §9）
| 動作 | P1 | P2 | 說明 |
|---|---|---|---|
| 上下左右 | W S A D | ↑ ↓ ← → | |
| Action1 | F | `,` | 對打：輕攻擊／搶蝸牛殼：加速 |
| Action2 | G | `.` | 對打：重攻擊／搶蝸牛殼：大招 |
| Action3 | H | `/` | 對打：技能（搶蝸牛殼：嘲諷，可刪） |
| 防禦（對打，按住） | S | ↓ | 即 `isDown(p, Down)` |
| 下穿平台（對打） | S + W | ↓ + ↑ | 即 `isDown(p, Down) && wasPressed(p, Up)` |
| 暫停 | ESC | ESC | |
- `InputManager` 不知道「防禦」「下穿」，只提供 Up/Down/Left/Right/Action1–3 的 `isDown`／`wasPressed`，組合由各遊戲判斷。
- **選單**：任一玩家的上下鍵移動游標；F、`,`、Enter、Space 確認；**ESC 返回上一頁**；滑鼠 hover + 左鍵點擊。（G、`.` 在選單中不做事，避免和選角的「取消確認」混淆。）
- **選角**：P1 用 A/D 換角、F 確認、G 取消自己的確認；P2 用 ←/→、`,` 確認、`.` 取消；**只有 ESC 會回上一頁**。允許兩人選同一角色（P1 藍框、P2 紅框）。

### 3.6 截圖除錯參數
```
build/game.exe --screenshot <scene> <frames> <out.png> [選項…]
  <scene>   title | menu | about | settings | leaderboard | mode | lobby | charselect | crown | result
  <frames>  要模擬的幀數（每幀 dt = 1/60）
選項（可任意順序，--set 可重複多次）：
  --p1 <student|roachy|bob|mystery>   --p2 <…>       角色（預設 student / roachy）
  --mode <story|free>                                 模式（預設 free）
  --seed <n>                                          亂數種子（預設 12345）
  --input "<幀>:<鍵>:<down|up|tap>;…"                 模擬輸入；<鍵> = P1_UP…P1_A3、P2_UP…P2_A3、ESC、ENTER
  --set <key>=<value>                                 交給目前場景的 applyDebugOption()
  --shot-at <f1,f2,…>                                 另存中間幀：out.png → out_<幀>.png（插在副檔名前）
  --debug-draw                                        畫碰撞框等除錯線條
```
- 截圖模式使用固定 1280×720 視窗，PNG 尺寸與螢幕解析度無關。
- **可重現性**：截圖模式**不註冊鍵盤與滑鼠事件來源**（`setRealInputEnabled(false)`），真實游標位置與按鍵都不影響畫面；只吃 `--input`。亂數固定種子；音量設 0；跳過淡入淡出（`changeScene` 仍延後到該幀 update 結束後才換）。
- `tap` 定義：第 f 幀開頭按下、第 f+1 幀開頭放開（`wasPressed` 在第 f 幀為真）。
- **`applyDebugOption()` 呼叫時機**：截圖模式依序「建構場景 → `onEnter()` → 依命令列順序呼叫每個 `--set` 的 `applyDebugOption()` → 開始第 1 幀」。因此各小遊戲**在建構子建立遊戲物件**（`onEnter()` 只負責 BGM 等不會覆蓋狀態的事），除錯設定不會被初始化蓋掉。暫停選單「重新開始」重建場景時**不重套**除錯設定。
- 每幀依序：套用該幀的模擬輸入 → update → draw →（若是要存的幀）`al_save_bitmap()` → `al_flip_display()`。**存檔一定在 flip 之前**。截圖模式不等 timer，盡快跑完。
- 若 backbuffer 存檔失敗或全黑：截圖模式改為先畫到 1280×720 離屏 bitmap，再存該 bitmap 並貼到 backbuffer。
- 存完最後一幀即結束，回傳碼 0；參數錯誤時印出用法、回傳碼 1。
- `result` 場景的 `--set`：`outcome=p1win|p2win|draw|coopclear|coopfail`、`game=crown|fighting|knitting`。

### 3.7 素材（來源均為 `reference/crown-cocos/assets/`）
> **2026-11-22 變更**：素材改由主對話**直接匯入 main**（讓組員 B 也能用），本計畫實作時**不自行複製**，改為 `git merge main` 取得 `assets/`；下表為預期用途，**實際路徑以 main 上的檔案為準**，若不同則程式配合 main。
**M1 實際使用的路徑（已對齊 main，2026-11-22；程式中集中在 `src/core/AssetPaths.h`）**
| 路徑（相對 `assets/`） | 用途 |
|---|---|
| `images/ui/title_king_of_the_house.png` | 封面標題圖 |
| `images/ui/mainmenu_background.png` | 封面背景（蝸牛殼房子），其他選單畫面也用暗化版本當背景 |
| `images/ui/select_mode_title.png` | 模式選擇標題 |
| `images/ui/character_select_background.png` | 角色選擇背景 |
| `images/ui/button_red[_hover\|_pressed].png` | 一般按鈕（主選單、大廳、結算…） |
| `images/ui/button_white[_hover\|_pressed].png` | 模式選擇按鈕 |
| `images/ui/portraits/<角色>[_selected].png` | 選角卡頭像 |
| `images/ui/icons/effect_dizzy.png` | 暈眩圖示（角色頭上） |
| `images/characters/<角色>/walk_<up\|down\|left\|right>_<0-3>.png`、`ult_<方向>_<0-3>.png` | 走路、大招姿勢 |
| `fonts/cubic_11.ttf`、`fonts/manaspace.ttf` | 中文像素字型、數字字型 |
| `audio/bgm/menu_1.ogg`（標題、主選單）、`menu_2.ogg`（模式、大廳、選角）、`game_over.ogg`（結算） | BGM（見 R2） |
| `audio/sfx/click.wav`、`select.wav` | 按鈕音效 |
| `data/about.txt` | About 頁文字（本計畫自寫） |
- 角色圖對照（Conan→student、Angel→roachy、Heiji→bob、Kid→mystery）與 `CREDITS.md` 由主對話匯入素材時處理。

### 3.8 畫面設計
- **TitleScene**：`menu_background` 等比放大裁切填滿 1280×720，左半部放 `title_king_of_the_house` 英文標題圖，底部閃爍 `Press any key`。
- **MainMenuScene**：同背景稍暗、左側標題縮小，右側直列 `Start`、`About`、`Settings`、`Leaderboard`、`Exit`。
- **ModeSelectScene**：`Story Mode`、`Free Play` 兩個寬按鈕 + 說明文字。
- **LobbyScene（佔位）**：標題為 `Free Play Lobby`，下方是小遊戲清單。右下角標示大廳細節由組員 B 實作。
- **CharacterSelectScene**：`select_background`；4 張角色卡（`walk_down_0` 放大 + 名稱 + 定位）；P1 藍框、P2 紅框；下方各自顯示目前角色的搶蝸牛殼大招說明與確認狀態。
- **ResultScene**（依 `Outcome`）：
  - `P1Win`／`P2Win`：搶蝸牛殼結算中，勝者從中央戴著蝸牛殼向左走出畫面（見 004）。其餘對戰結算的勝者走到中央偏左後停下。敗者站在右側並變暗，上方顯示勝者。
  - `Draw`：兩人並排站立、`Draw!`。
  - `CoopClear`／`CoopFail`：兩人並排（失敗時變暗）、`Co-op Clear!`／`Co-op Failed`。
  - 下方列出 `stats` 的每一行（標籤 + 數值）與用時。
- **PauseMenu**：全畫面黑色 50% 遮罩 + 置中面板。
- 組員 A 指定介面上的遊戲名稱及按鈕改用英文。三款小遊戲在選單顯示為 `Snail Scramble`、`Shell Showdown`、`Winter Knitting`，英文按鈕使用 Manaspace。

### 3.9 Makefile
- Windows 下 `SHELL := cmd.exe`，讓 PowerShell 與 Git Bash 呼叫 `mingw32-make` 時行為一致。
- 原始碼清單用遞迴 wildcard 函式：`rwildcard = $(foreach d,$(wildcard $(1:=/*)),$(call rwildcard,$d,$2) $(filter $(subst *,%,$2),$d))`，`SRCS := $(call rwildcard,src,*.cpp)`。
- 物件檔 `build/obj/<同路徑>.o`；建立資料夾：`@if not exist $(subst /,\,$(@D)) mkdir $(subst /,\,$(@D))`；`clean`：`@if exist build rmdir /s /q build`。
- **只用相對路徑**，不用 `$(CURDIR)`（repo 路徑 `NTHU GRADE 3` 含空白）。
- `CXXFLAGS := -std=c++17 -Wall -Wextra -O2 -MMD -MP $(shell pkg-config --cflags allegro-5 allegro_main-5 allegro_image-5 allegro_font-5 allegro_ttf-5 allegro_primitives-5 allegro_audio-5 allegro_acodec-5)`；`LDLIBS` 同模組 `--libs`。
- 目標：`all`（預設，產生 `build/game.exe`）、`run`（編譯後執行 `build\game.exe`）、`clean`。`-include` 依賴檔 `.d`。

## 4. 實作步驟（里程碑）
整個專案的實作切成 **M1–M6 六個可試玩里程碑**：本計畫 = **M1**，計畫 002 = M2–M6。
**里程碑規則**：每個里程碑結束時都必須能用 `mingw32-make` 編譯（0 warning）並開起來玩；AI 先用 `--screenshot` 自行驗證 → commit（`feat: M1 …`）→ 回報並**停下**，等組員 A 依「試玩清單」實機試玩、回饋後才開始下一個里程碑。

### M1：流程跑通（開視窗 → 封面 → 模式 → 大廳 → 選角 → 空白遊戲場景 → 結算 → 主選單，ESC 暫停）
內部順序（M1 中途不需停下，但每步都先截圖確認）：
1. **Makefile + 空視窗**（§3.9）：1280×720、60 FPS timer、關閉視窗結束；PowerShell 與 Git Bash 都編譯一次。
2. **utils**：`Vec2`、`Rect`、`Cooldown`、`Random`。
3. **core**：`InputManager`、`ResourceManager`（洋紅佔位圖）、`AudioManager`（`al_reserve_samples(16)`；BGM 串流）、`Scene`、`SceneManager`、`GameSession`、`Game`（含素材路徑基準）。
4. **DebugOptions + 截圖模式**：先用測試畫面存出 PNG，確認存檔流程（失敗則換離屏方案）。
5. **複製素材**、登記 `CREDITS.md`、寫 `about.txt`；測試 mp3 串流（不行見 R2）。
6. **UI 元件**：`Button`、`ButtonMenu`、`PauseMenu`。
7. **場景**：`TitleScene` → `MainMenuScene` → `AboutScene` → `PlaceholderScene` → `ModeSelectScene` → `LobbyScene` → `SceneFactory`、`StoryFlow`。
8. **entities**：`GameObject`、`Animation`、`CharacterInfo`、`StatusEffect`、`Skill`、`Character`；crown 資料夾的 `TopDownWorld`、`TopDownCharacter`。
9. **CharacterSelectScene**、`MiniGame`、`CrownGame` stub（草地 + 外框 + 兩名角色可走）、`ResultScene`，串起故事與自由兩條流程。
10. **BGM 與按鈕音效**。
11. §5 驗收全部通過、清警告 → commit `feat: M1 核心框架與選單流程` → 回報並停下。`Plan.md` 由主對話更新。

**M1 試玩清單（組員 A）**
1. `mingw32-make run` → 全螢幕出現蝸牛殼房子封面與 `King of the House` 標題，按任意鍵 → 主選單 5 個按鈕，滑鼠與 W/S 都能移動游標，切換時有淡入淡出與選單 BGM。
2. 主選單選 `About` → 製作人員顯示 `Linda` 與「組員（姓名待補）」、素材來源含吳是悅。按 ESC 回主選單。`Settings`／`Leaderboard` 各顯示「由組員 B 實作」的佔位畫面。
3. `Start` → `Free Play` → 大廳（`Shell Showdown`、`Winter Knitting` 為灰色）→ `Snail Scramble` → 選角：P1 用 A/D + F、P2 用 ←/→ + `,` 各自選角，G／`.` 可取消確認，兩人確認後進遊戲。
4. 空白遊戲場景中 P1 用 WASD、P2 用方向鍵走動，有 4 方向走路動畫、不會走出外框；ESC → 暫停選單，調 BGM 音量立刻有變化，繼續後角色沒有在暫停時移動。
5. 按 `1` → 結算顯示 `P1 Wins!`，勝者從中央戴著殼走出畫面左側，敗者變暗。按 `Restart` → 同角色重新開始。再按 `2` → 換 P2 戴著殼離場，按 `Back to Lobby` 回大廳。
6. 故事模式走一輪：劇情佔位 → 搶蝸牛殼 → 結算選 `Next Stage` → 對打／織圍巾／結局佔位 → 回主選單。

## 5. 驗收方式
- [ ] `mingw32-make` 在 PowerShell（PATH 含 `C:\msys64\ucrt64\bin`）與 Git Bash 都能編譯，**0 warning**；`mingw32-make clean` 清掉 `build/`。
- [ ] repo 內新增原始碼只有 `.cpp/.h`；沒有 commit 腳本、`build/`、`*.exe`。
- [ ] 從 repo 根目錄執行 `build/game.exe`，以及 `cd build` 後執行 `game.exe`，都能載入素材（截圖不出現洋紅方塊）。
- [ ] 正常啟動為固定無邊框全螢幕，滑鼠能點中畫面顯示的按鈕。跨比例與切換視窗的驗收見 004 §5。
- [ ] `--screenshot title 30 t.png` → 蝸牛殼房子背景、`King of the House` 標題圖與 `Press any key` 提示。
- [ ] `--screenshot menu 30 m.png` → 5 個按鈕文字正確，第 1 個 hover（與真實滑鼠位置無關：執行時把游標放在視窗內第 4 個按鈕上，結果仍相同）。
- [ ] `--screenshot menu 30 m2.png --input "5:P1_DOWN:tap;10:P1_DOWN:tap"` → hover 在第 3 個（設定）。
- [ ] `--screenshot settings 10 s.png`、`leaderboard`、`lobby` → 佔位畫面清楚標示「由組員 B 實作」；大廳中搶蝸牛殼可按、對打與織圍巾為灰色。
- [ ] `--screenshot about 10 a.png` → 製作人員與素材來源（含吳是悅）。
- [ ] `--screenshot mode 10 mo.png` → 兩個模式按鈕 + 說明。
- [ ] `--screenshot charselect 40 c.png --input "5:P1_RIGHT:tap;8:P2_LEFT:tap;12:P1_A1:tap"` → P1 框在 Roachy 且「已確認」，P2 框在 Mystery（從 Student 往左繞回）。
- [ ] `--screenshot charselect 40 c2.png --input "5:P1_A1:tap;10:P1_A2:tap"` → P1 回到「未確認」，畫面仍在選角。
- [ ] `--screenshot crown 60 g.png --set countdown=0 --input "1:P1_RIGHT:down;1:P2_UP:down" --shot-at 10,20` → `g_10.png`、`g_20.png`、`g.png` 中 P1 逐漸往右、P2 往上，且 `g_10` 與 `g_20` 的腳步影格不同。
- [ ] `--screenshot crown 30 p.png --input "5:ESC:tap"` → 暫停選單出現（002 M3 起搶蝸牛殼有開場倒數，需要移動的截圖都加 `--set countdown=0`）；`--screenshot crown 60 p2.png --set countdown=0 --input "1:P1_RIGHT:down;5:ESC:tap;40:ESC:tap" --shot-at 6` → `p2_6.png` 與 `p2.png` 中 P1 位置只差約 20 幀的移動量（暫停期間沒動）。
- [ ] `--screenshot result 200 r.png --set outcome=p2win --p2 bob --shot-at 1,90` → Bob 頭上有殼，從中央走出左側。第 200 幀只剩敗者、`P2 Wins!`、數據與三個按鈕等結算內容。
- [ ] `--screenshot result 30 r2.png --set outcome=coopclear` → 兩人並排、`Co-op Clear!`；`--set outcome=draw` → `Draw!`。
- [ ] 手動實機（組員 A）：故事模式 標題→主選單→故事→選角→（劇情佔位）→搶蝸牛殼 stub→按 `1`→結算→下一關→（劇情佔位）→（對打佔位）→…→（結局佔位）→主選單；自由模式 主選單→大廳→搶蝸牛殼→選角→stub→按 `2`→結算→Restart（同遊戲同角色）→ESC→回大廳。每次切換有淡入淡出、BGM 依場景切換且同首不重播。
- [ ] 暫停選單調整 BGM 音量時，正在播放的 BGM 立即變化；`AudioManager::bgmVolume()` 回傳新值。
- [ ] 刪掉（改名）一張圖片時程式不當機，畫面出現洋紅方塊並在 stderr 印出缺少的路徑。
- [ ] 每個類別都能用一兩句話說明職責（見 §7）。

## 6. 風險與待決問題
- **R1 角色素材資料夾**：已確認（2026-11-22）使用 `Conan/Angel/Heiji/Kid` 的圖，改名為四位角色。
- **R2 mp3 支援**：M1 實測確認 MSYS2 的 Allegro acodec 無法讀取 mp3。BGM 素材已轉成 Ogg，選單、大廳及結算直接讀取 `.ogg`。
- **R3 Makefile shell 差異**：以 `SHELL := cmd.exe` 固定；兩種終端機都要測。
- **R4 截圖存 backbuffer**：備案為離屏 bitmap（§3.6）。
- **R5 鍵盤鬼鍵**：兩人同時按多鍵可能吃鍵；Demo 前實機測，必要時調整按鍵並同步 proposal §9。
- **R6 共用介面與分工**：B 的 Settings、Leaderboard、Lobby、劇情、結局接在 `Scene`、`AudioManager`、`GameSession`、`StoryFlow`、`SceneFactory` 上。合併後這些 `.h` 要改需走計畫流程並在 PR 標註。**`StoryFlow` 的關卡順序由組員 A 維護，劇情與結局場景由組員 B 實作**——B 只需把 `StoryFlow` 中對應的 `PlaceholderScene` 換成自己的場景。
- **R7 字型缺字**：About 現採 Linda 與待補署名，M1 使用 Cubic 11 與 Manaspace。為舊署名準備的 Noto Sans TC 單字備用字型保留於原搶蝸牛殼分支，素材登記完成後可另行納入。
- **R8 時程**：proposal §14 的對打核心（11/30 前）與半成品影片（12/14，拍對打）依賴計畫 003，由組員 A 親自做；本計畫先完成讓 003 有基礎可用。若 003 進度落後，半成品影片可能來不及，屬組員 A 的排程決定。

## 7. Demo 解說重點
- **主迴圈**：「Allegro timer 每 1/60 秒送一個事件，每個事件固定更新一次，遊戲速度不受電腦快慢影響；畫面在事件處理完才畫。」
- **場景系統（多型）**：「所有畫面繼承抽象類別 `Scene`，`SceneManager` 只存 `Scene` 指標，呼叫 `update/draw` 時跑到子類別的版本。切場景時先記下下一個場景，等這一幀更新完才換，避免物件在自己的函式裡被刪掉。」
- **MiniGame**：「三款小遊戲都繼承 `MiniGame`，暫停和跳結算只寫一次。」
- **角色繼承**：「`Character` 放兩款遊戲共通的東西（HP、能量、暈眩、狀態效果、技能），`TopDownCharacter` 負責俯視角走路，對打的 `PlatformCharacter` 負責重力與跳躍；防禦減傷是覆寫 `modifyIncomingDamage` 的虛擬函式。」
- **狀態效果**：「效果用『種類＋來源』記錄，不同來源的加速會相乘，同來源只延長不縮短，所以按加速技能不會把道具加速蓋掉。」
- **Skill**：「技能基底只管冷卻與『能不能用』，冷卻何時開始由子類別決定，所以木牆可以等牆消失才開始冷卻。」
- **資源快取**：「同一張圖只載入一次，`std::map` 記住，結束時統一釋放。」
- **輸入**：「按鍵轉成『玩家 1 的 Action1』這種抽象動作，換鍵只改一張表；對打的防禦、下穿是用這些動作組合出來的。」
- **截圖除錯模式**：「固定亂數種子和模擬輸入，可以重現同一個畫面來除錯。」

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
   - **回覆**：已修改（§3.3「狀態效果規則」）：採 (b) 的「種類 + 來源」：同種同來源取較長時間與較大數值（不會縮短），不同來源各自計時並存；`speedMultiplier()` 為 virtual，預設所有 SpeedUp 相乘 ÷ 所有 SlowDown 相乘。選 (b) 是因為組員 A 裁示「與舊作不同處以舊作為準」，舊作的加速技能、Roachy 加速、道具加速是分開相乘的。持殼 ×0.85 由 002 的 `CrownPlayer` 覆寫 `speedMultiplier()` 掛上。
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
   - **回覆**：已修改（§3.3 `Skill`、`Character`）：`Skill` 補 `onOwnerStunned()`、`draw()`、`isActive()`、`protected startCooldown()`（基底不自動冷卻）、`virtual canActivate()`；`activate()` 改回傳 bool。`Character` 寫明暈眩中仍呼叫 `updateControl()`；受傷改為 `takeDamage()` 呼叫 virtual `modifyIncomingDamage()`；`speedMultiplier()` 改 virtual 並提供 `effectProduct()` 輔助；面向放在 `Character`（`facing()`／`setFacing()`）；另依組員 A 指示為 003 補能量（`addEnergy/spendEnergy`）與 `applyKnockback()` 虛擬函式；場外判定說明由 `FightingGame` 負責。
3. 🔴 **★ `GameResult`／`ResultScene` 不能表示合作關和平手，組員 B 接不了**（§3.1 `GameSession.h`、`ResultScene`；§3.8）。目前 ResultScene 只有「勝者走路 + P1 獲勝」。織圍巾是合作（成功／失敗，proposal §7），對打可能平手（`fighting.md` §1）；排行榜要「最快獲勝時間」「各角色勝場」「織圍巾最高分」（proposal §8）。這些是 B 直接依賴的共用 struct，之後再改就是跨人改介面。
   - 改法：在 §3.3 列出 `GameResult` 欄位，例如 `GameId game`、`enum class Outcome { P1Win, P2Win, Draw, CoopClear, CoopFail }`、`CharacterId p1Char, p2Char`、`double elapsedSeconds`、`int score`、`std::vector<std::pair<std::string,std::string>> stats`（顯示用的標籤與數值）；`GameId` 的 enum 也定在同一個檔。ResultScene 的驗收加一條 `--set outcome=coopclear`：兩人一起顯示「合作成功」。
   - **回覆**：已修改（§3.3 `GameSession.h`、§3.8、§5）：`GameResult` 改為 `GameId`、`Outcome { P1Win, P2Win, Draw, CoopClear, CoopFail }`、雙方角色、`elapsedSeconds`、`score`、`stats`（標籤／數值）；`ResultScene` 依 `Outcome` 顯示；驗收加 `outcome=coopclear`、`draw`。
4. 🟡 **資料夾位置**：
   - `MiniGame` 是三款小遊戲（含 B 的 `KnittingGame`）的共同父類別，但放在 `src/scenes/`，不屬於 `AGENTS.md` 定義的共用介面範圍（`src/core|entities|ui` 的 `.h`），修改時不會被規則強制標註。建議移到 `src/core/MiniGame.h/.cpp`。
   - 反過來，`TopDownCharacter`、`TopDownWorld` 目前只有搶蝸牛殼用。依 `AGENTS.md`「只有一款小遊戲用到 → `src/games/<遊戲>/`；不確定就先放小遊戲資料夾」，應放 `src/games/crown/`。若要留在 `entities/`，要在 §3.1 寫明預計共用的對象（例如 B 的大廳是否走路）。
   - `StatusEffect` 的 enum 放了搶蝸牛殼專屬的 `TimeBonus`、`Teleport`（而且只是為了顯示圖示）。建議共用 enum 只留通用的 SpeedUp／SlowDown／Blind／Invisible，「只顯示圖示 1.5 秒」交給 `CrownHud` 處理，避免以後每加一個道具都要改共用 `.h`。
   - **回覆**：已修改（§3.1）：`MiniGame` 移到 `src/core/`；`TopDownCharacter`、`TopDownWorld` 移到 `src/games/crown/`（附說明）；`StatusType` 只留 SpeedUp／SlowDown／Blind／Invisible，+5 秒與瞬移的短暫圖示改由 002 的 `CrownHud` 處理。
5. 🟡 **範圍偏大，和 proposal §14 時程衝突**：§14 寫 11/22–11/30 要完成「框架 + 主選單 + **對打核心（走動／攻擊／死亡）**」，而半成品影片（12/14，組員 B 錄）要拍的是對打。001 本身約 35 個類別，再加上完整的截圖腳本系統。建議：
   - 把以下延後或簡化：`AboutScene` 的捲動（先固定一頁）、`ResultScene` 的勝者走路動畫（先放靜態圖）、`TitleScene` 與 `MainMenuScene` 合併、`--shot-at` 和 `--debug-draw`（等 002 需要時再加）、`CooldownIcon`（移到 002，第一個用到的計畫才做）。
   - 在 §6 寫明 001 → 003（對打核心）→ 002 的優先順序，或說明 002 在什麼情況下可以和 003 並行。
   - **回覆**：部分修改：組員 A 已裁示 001+002 由 AI 現在完成、003 對打由組員 A 之後親自做，所以不改成 001→003→002 的順序（§1「開發安排」、§6 R8 寫明）。採納的簡化：`AboutScene` 不捲動、`CooldownIcon` 移到 002。不採納的：`TitleScene` 保留（proposal §3 流程有「開場畫面」，成本很低）；勝者走路動畫保留（同時用來呈現 🟡11 的勝敗表情）；`--shot-at`、`--debug-draw` 保留（002 緊接著由同一個 AI 實作，驗收大量依賴）。另依組員 A 追加要求，實作切成 M1–M6 可試玩里程碑，本計畫為 M1（§4，附試玩清單）。
6. 🟡 **截圖驗收的可重現性**（§3.6）：
   - 截圖模式要忽略真實滑鼠位置與按鍵。目前選單支援滑鼠 hover，如果游標剛好停在視窗內，`menu` 截圖「第一個為 hover」會不穩定。
   - 寫明 `al_save_bitmap` 必須在 `al_flip_display()` **之前**呼叫（flip 之後 backbuffer 內容不保證）。
   - 定義 `tap`：第 f 幀按下、第 f+1 幀放開。
   - 寫明 `--set` 可以重複出現多次（002 驗收要連用好幾個 `--set`）。
   - `--shot-at` 的檔名規則要明確（`g.png` 會變成 `g_10.png`，不是 `g.png_10.png`）。
   - **回覆**：已修改（§3.6）：截圖模式不註冊鍵盤／滑鼠事件來源，只吃 `--input`；存檔在 `al_flip_display()` 之前；`tap` 定義為第 f 幀按下、第 f+1 幀放開；`--set` 可重複；`--shot-at` 檔名為 `out_<幀>.png`。驗收的 menu 項加「游標放在第 4 鈕上結果不變」。
7. 🟡 **Makefile 細節**（§4 步驟 1、R3）：
   - GNU make 沒有遞迴 wildcard。要寫 `rwildcard` 函式，或明列 `src/*/ src/games/*/` 這些層級。
   - `SHELL=cmd.exe` 之下建立 `build/obj/...` 子資料夾要用 `if not exist $(subst /,\,$(@D)) mkdir $(subst /,\,$(@D))`；`clean` 用 `if exist build rmdir /s /q build`。
   - 只用相對路徑，不用 `$(CURDIR)`，因為 repo 路徑 `NTHU GRADE 3` 有空白，make 處理含空白的路徑會出錯。
   - 列出 pkg-config 的模組：`allegro-5 allegro_main-5 allegro_image-5 allegro_font-5 allegro_ttf-5 allegro_primitives-5 allegro_audio-5 allegro_acodec-5`。
   - §3.3 的 `applyDebugOption(const std::string& key, const std::string& value) {}` 在 `-Wextra` 下會出現 unused-parameter 警告，跟驗收的「0 warning」矛盾；參數名稱要省略或加 `/*key*/`。
   - **回覆**：已修改（§3.9）：`rwildcard` 遞迴取得 `.cpp`；cmd 語法的 `mkdir`／`rmdir`；只用相對路徑；列出 8 個 pkg-config 模組；`applyDebugOption` 參數名改為註解形式，避免 unused-parameter 警告。
8. 🟡 **素材路徑基準**：只說「`mingw32-make run`」不夠。若有人在 `build/` 裡直接雙擊 `game.exe`，相對路徑 `assets/...` 會找不到。建議 `Game` 啟動時用 `al_get_standard_path(ALLEGRO_RESOURCES_PATH)` 取得 exe 所在資料夾，再往上一層 `al_change_directory`；並在驗收加一條「從 `build/` 執行也能載入素材」。
   - **回覆**：已修改（§3.4、§5）：`Game` 啟動時以 `al_get_standard_path(ALLEGRO_RESOURCES_PATH)` 找 exe 所在資料夾，沒有 `assets/` 就往上一層，再 `al_change_directory()`；驗收加「從 `build/` 執行也能載入素材」。
9. 🟡 **操作表沒跟上 main 的 proposal §9**（§3.5）：main 上的 proposal 已改成 Action3 =「對打：技能」，防禦改為**按住 S／↓**，下穿為 **S+W／↓+↑**。請把 §3.5 表格與 §3.1 `InputManager` 說明同步，並寫明 `isDown(player, Down)` 和 `wasPressed(player, Up)` 可以同時查，供 003 組合鍵使用。另外要釐清選角時 P1 按 G：已確認時是「取消確認」，未確認時是「回上一頁」，不要和選單的「G 返回」衝突。
   - **回覆**：已修改（§3.5）：操作表同步 main 的 proposal §9（Action3＝對打技能、防禦按住 S／↓、下穿 S+W／↓+↑），寫明 `isDown` 與 `wasPressed` 可同時查不同動作；選單中 G／`.` 不做事，**只有 ESC 回上一頁**；選角中 G／`.` 只負責取消自己的確認。驗收加 c2 截圖。
10. 🟡 **組員 B 接手點要更穩定**：
    - `LobbyScene` 寫死「對打、織圍巾灰色製作中」，003 完成時組員 A 就得去改 B 負責的大廳。建議 `SceneFactory` 提供 `bool isAvailable(GameId)`，大廳只讀這個函式。
    - `StoryFlow` 由誰維護要寫清楚（劇情是 B，關卡順序是 A），建議放進 R6。
    - `AudioManager` 補 `bgmVolume()`、`sfxVolume()` getter，讓 B 的 Settings 可以讀現在的值並存檔。
   - **回覆**：已修改：`SceneFactory::isAvailable(GameId)`，大廳只讀它（§3.1）；`StoryFlow` 的關卡順序由組員 A 維護、劇情與結局場景由 B 實作（R6）；`AudioManager` 補 `bgmVolume()`、`sfxVolume()`。
11. 🟡 **proposal §4「勝利／失敗表情」沒有歸屬**：ResultScene 只有勝者走路。請在 ResultScene 同時顯示敗者（例如失敗姿勢或變暗），或在 §2「不做」寫明由哪一份計畫負責。故事結局 `EndingScene`（proposal §10）也請在 `StoryFlow` 說明：001 先用 Placeholder，由 B 實作。
   - **回覆**：已修改：ResultScene 勝者走路、敗者變暗站立，平手／合作各有版面（§3.8）；專用表情影格歸補畫素材的計畫（§2 不做）；`EndingScene` 由 B 實作，001 在 `StoryFlow` 中以 `PlaceholderScene` 代替（§2、§3.1）。
12. 🟢 R1 已解決：角色圖對應已確認（`Conan`=Student、`Angel`=Roachy、`Heiji`=Bob、`Kid`=Mystery，不用 `Kazuha`），§3.7 的「需組員 A 確認」與 R1 可以改成「已確認（2026-11-22）」。`CREDITS.md` 的角色與 UI 繪者可直接填「吳是悅（已同意沿用，無限制）」，不必寫「待補」。
   - **回覆**：已修改：§3.7 與 R1 改為「已確認（2026-11-22）」；CREDITS 繪者填「吳是悅（已同意沿用，無限制）」。
13. 🟢 BGM 檔較大（mp3 數 MB），可以考慮改用 `al_load_audio_stream` 串流播放，避免整首解碼到記憶體；`AudioManager` 的介面不用變。
   - **回覆**：已修改：BGM 改用 `al_load_audio_stream` 串流（`AudioManager` 介面不變；`ResourceManager::sample` 只給音效用）。
14. 🟢 `SceneManager::changeScene()` 請寫明「只記錄下一個場景，等目前的 `update()` 跑完才換」（截圖模式跳過淡入淡出時也一樣），避免場景在自己的 `update()` 裡被刪掉。
   - **回覆**：已修改（§3.1 `SceneManager`、§3.4、§3.6）：`changeScene()` 只記錄下一個場景，目前 `update()` 跑完才換；截圖模式跳過淡入淡出時也一樣。
15. 🟢 狀態欄寫「組員 A 授權：審查通過即視為核准」，請在通過時把核准日期和授權來源（例如對話日期）填進「核准日期」，符合 `workflow.md` ⑥。
   - **回覆**：已修改：「核准日期」欄位改為「審查通過時填入日期 + 依組員 A 2026-11-22 對話授權」。

### 第 2 輪審查

| 欄位 | 內容 |
|---|---|
| 審查者 | Claude 獨立子代理（第 2 輪） |
| 日期 | 2026-11-22 |
| 判定 | 通過 |

> 審查依據：`AGENTS.md`、`docs/workflow.md`、`docs/rules/project_rule.md`、`docs/proposal/proposal.md`、`docs/design/crown.md`、`docs/design/fighting.md`、`Plan.md`、計畫 002 v2；抽查舊作 `PlayerController.ts`、`Crown.ts`。依組員 A 裁示，不再討論 001/002 與 003 的先後順序。

#### 第 1 輪 🔴 逐條確認
| 第 1 輪 | 結果 | 本文對應位置 |
|---|---|---|
| 🔴1 狀態效果互相覆蓋 | ✅ 已解決 | §3.3 `addEffect(type, sec, value, source)`、「狀態效果規則」：同種同來源取較大時間與數值、不同來源並存相乘；`speedMultiplier()` 為 virtual，`effectProduct(type, skipSource)` 讓 002 能「持殼時略過來源 item 的減速」。與 002 §3.4、§3.7 的來源字串（`boost`／`roach`／`item`／`ledge`）一致。 |
| 🔴2 `Skill`／`Character` 掛勾不足 | ✅ 已解決 | §3.3：`Skill` 有 `onOwnerStunned()`、`draw()`、`isActive()`、`protected startCooldown()`、`virtual canActivate()`、`activate()` 回傳 bool；`Character` 寫明暈眩中仍呼叫 `updateControl()`、`modifyIncomingDamage()`、virtual `speedMultiplier()`、`facing()/setFacing()`，另補能量與 `applyKnockback()`。逐一對照 002 §3.0 的依賴清單與 4 個大招的冷卻起點（按下／木牆消失／隱形結束／開始回程），介面都足夠，002 不需改共用 `.h`。對照 `fighting.md` 的防禦、Bob 無敵、能量技能、硬直，003 也有掛勾。 |
| 🔴3 `GameResult` 無法表示合作／平手 | ✅ 已解決 | §3.3 `Outcome { P1Win, P2Win, Draw, CoopClear, CoopFail }`、`elapsedSeconds`、`score`、`stats`；§3.8 各 Outcome 版面；§5 加 `coopclear`／`draw` 截圖驗收。 |

第 1 輪 🟡／🟢 的回覆也都能在本文找到對應修改（`MiniGame` 移 `core/`、`TopDown*` 移 `games/crown/`、截圖可重現性、Makefile、素材路徑基準、`isAvailable`、音量 getter 等）。

#### 檢查清單
- [x] 規則：只用 Allegro + C++、有 OOP、無抄襲／模板相似風險
- [x] 與 proposal 一致（§3 流程、§8 系統、§9 操作、§10 架構；B 的部分只做佔位與介面）
- [x] 時程可行、沒有過度設計（組員 A 已裁示順序；M1 範圍明確）
- [x] 檔案放在正確資料夾、命名符合 `AGENTS.md`
- [x] 不會破壞對方負責的模組；共用介面變更已說明（★ 標記、R6）
- [x] 組員能在 Demo 時解釋（§7）
- [x] 驗收方式具體可檢查（§5 截圖指令＋M1 試玩清單「做什麼 → 看到什麼」）

#### 里程碑（M1）確認
- M1 結束時可編譯、可從封面一路玩到結算並回主選單，試玩清單 6 條都具體（按鍵 → 預期畫面）。
- M1 內部步驟順序正確（utils → core → 截圖 → 素材 → UI → 場景 → entities → 選角／MiniGame／stub／結算），步驟 8 的 `TopDownCharacter` 在步驟 9 的 stub 之前完成。
- M1 提供的介面已涵蓋 002 M2–M6 所需（見上表 🔴2），M2 可直接接上。

#### 意見
1. 🟡 **`applyDebugOption()` 的呼叫時機沒寫**（§3.1 `Scene`、§3.6）。002 的 `--set holder=1`、`p1pos=`、`spawnitem=` 都必須在場景物件建立**之後**套用，且不能被 `onEnter()` 的初始化蓋掉；另外 PauseMenu「重新開始」重建場景時，這些除錯設定要不要保留也要決定。建議在 §3.6 寫明：截圖模式「建構場景 → `onEnter()` → 依序呼叫 `applyDebugOption()` → 開始第 1 幀」，且各小遊戲在建構子（不是 `onEnter`）建立物件；重新開始時不重套除錯設定。
   - **回覆**：已修改（§3.6）：截圖模式依序「建構場景 → `onEnter()` → 依序 `applyDebugOption()` → 第 1 幀」；小遊戲在建構子建立物件；重新開始不重套除錯設定。
2. 🟡 **stub 的除錯鍵 `1`／`2` 讀不到**（§3.1 `CrownGame`、§3.5）。`InputManager` 只提供 Up/Down/Left/Right/Action1–3 與選單查詢，沒有查原始按鍵的函式；之後再加就要改 ★ `InputManager.h`。建議現在就在介面加一個 `bool wasKeyPressed(int allegroKeycode) const`（註明「僅除錯用」），003 測試時也用得到。
   - **回覆**：已修改（§3.1 `InputManager`）：新增 `wasKeyPressed(int allegroKeycode)`，註明僅除錯用。
3. 🟢 `GameObject::pos` 的存取權限沒寫。002 的技能要移動擁有者與對手（衝刺、瞬移、吸附、`TeleportEffect`），建議寫明 `pos` 為 protected 並提供 public `position()`／`setPosition()`，維持 §3.2「封裝」的說法。
   - **回覆**：已修改（§3.1 `GameObject`）：`pos` 為 protected，提供 public `position()`／`setPosition()`；`alive` 以 `isAlive()`／`kill()` 存取。
4. 🟢 §3.5 寫「選單中 ESC 返回上一頁」，`MiniGame` 又是「ESC 開關 PauseMenu」，暫停選單內的 ESC 行為（＝繼續）可在 §3.1 `PauseMenu` 補一句，避免實作時兩邊各自處理。
   - **回覆**：已修改（§3.1 `PauseMenu`）：暫停選單開著時 ESC＝繼續，由 `MiniGame` 統一處理。
