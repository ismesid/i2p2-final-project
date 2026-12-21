#pragma once

#include "core/MiniGame.h"
#include "games/crown/CrownCamera.h"
#include "games/crown/CrownHud.h"
#include "games/crown/CrownMap.h"
#include "games/crown/CrownPlayer.h"
#include "games/crown/Dog.h"
#include "games/crown/DormSupervisor.h"
#include "games/crown/EffectSprite.h"
#include "games/crown/FloatingText.h"
#include "games/crown/SplashParticle.h"
#include "games/crown/ItemBox.h"
#include "games/crown/SnailShell.h"
#include "games/crown/TopDownWorld.h"
#include "games/crown/WoodWall.h"

#include <array>
#include <memory>
#include <vector>

class AudioManager;
class GameObject;
class Random;

// 搶蝸牛殼整場流程：開場倒數 → 遊戲 → 勝利橫幅 → finish() 進結算。
// 擁有地圖、兩名玩家、蝸牛殼、兩隻狗、舍監、道具箱、木牆、漂浮文字、光效、兩個鏡頭與 HUD；
// 每種互動寫成一個 private 函式（順序見計畫 002 §3.9）。
class CrownGame : public MiniGame, public TopDownWorld {
public:
    explicit CrownGame(Game& game);

    void onEnter() override;
    bool isBlocked(const Rect& feet, const TopDownCharacter& who) const override;
    void applyDebugOption(const std::string& key, const std::string& value) override;

    // ---- 技能透過這些公開函式操作世界（計畫 002 §3.2）----
    CrownPlayer& opponentOf(const CrownPlayer& player);
    SnailShell& shell();
    const CrownMap& map() const;
    // 放一面木牆（物件由 CrownGame 擁有，回傳參考讓 WoodWallSkill 之後收回）
    WoodWall& addWoodWall(const Vec2& center, const CrownPlayer& owner);
    // 木牆剛放下：若壓到對手，把對手推出去並暈眩（這面牆算已經暈過）
    void onWoodWallPlaced(WoodWall& wall);

    // ---- 狗、道具透過這些公開函式操作世界（M5）----
    Random& random();
    // 這塊區域有沒有被擋（地圖牆、地圖外、木牆）：NPC 與道具箱用
    bool isAreaBlocked(const Rect& area) const;
    // 狗出現／重生的位置：地圖邊緣隨機點，被擋就重試（最多 20 次），都不行就用殼的出生點
    Vec2 randomDogSpot();
    // 狗被碰到：在 pos 周圍 100 px 內隨機放一個隨機效果的道具箱（被擋則找最近的空位）
    void spawnItemNear(const Vec2& pos);
    void addItemBox(const Vec2& ground, std::unique_ptr<ItemEffect> effect);
    // 在某位玩家的 HUD 狀態列短暫顯示圖示（+5 秒、瞬移）
    void flashHudIcon(const CrownPlayer& player, const char* iconPath);

    // ---- 舍監、音效、光效（M6）----
    CrownPlayer& player(int index);   // index 1 = P1、2 = P2（舍監找最近的玩家用）
    AudioManager& audio();            // 音量由設定／暫停選單控制，這裡只負責播放
    ResourceManager& resources();     // 技能自己畫圖時用（例：神秘人地上問號）
    enum GlowColor { TELEPORT_GLOW, DASH_GLOW };
    // 在地上放一圈一次性光效；owner 是造成光效的玩家（Bob 隱形時對手那側不畫）
    void addEffectSprite(const Vec2& ground, GlowColor glow, const CrownPlayer* owner);
    // 在腳底濺一團水花（SPLASH_COUNT 顆水滴，計畫 008）；owner 是踩水的玩家
    void addSplash(const Vec2& feet, const CrownPlayer& owner);

protected:
    void updateGame(double dt) override;
    void drawGame() override;
    ControlsSheet controlsSheet() const override;   // 開場按鍵說明（計畫 010）
    bool supportsDemoMode() const override { return true; }   // 按 0 切換 Demo 模式（計畫 014）

private:
    // 一場遊戲的三個階段
    enum class Phase { Countdown, Playing, WinBanner };

    void updatePlaying(double dt);
    void handleShell();                   // 撿殼與搶殼
    void handleWoodWalls();               // 對手撞到木牆 → 暈眩（每面牆一次）
    void updateDogTimer(double dt);       // 開局 10 秒後放出兩隻狗
    void releaseDogs();
    void handleDogs();                    // 玩家碰到狗 → 狗掉道具箱、消失
    void handleItems();                   // 玩家撿道具箱 → 效果 apply()、頭上漂浮文字
    void handleSupervisor();              // 舍監碰到玩家 → 暈眩 2 秒（不掉殼）
    Vec2 findFreeSpot(const Vec2& ground, double w, double h) const;
    void removeDeadObjects();
    void updateHoldTime(double dt);       // 持有秒數累加、勝利判定
    void startWinBanner(int player);
    void finishGame();

    // viewer：從哪位玩家的鏡頭看（1、2）；0 = 全圖除錯，兩人都顯示
    void drawWorld(int viewer);
    std::vector<GameObject*> buildDrawOrder(int viewer);
    // 某位玩家造成的東西（漂浮文字、光效）要不要對 viewer 隱藏：Bob 隱形中且 viewer 是對手
    bool isHiddenFrom(int ownerIndex, int viewer) const;
    void drawHud();
    // 這個鏡頭裡有沒有角色被 viewer 那側的 HUD 面板擋住（要在 camera.apply() 之後呼叫）
    bool isUnderHudPanel(int viewer) const;

    CrownMap campusMap;
    std::array<CrownPlayer, 2> players;
    SnailShell snailShell;
    std::vector<std::unique_ptr<WoodWall>> woodWalls;   // unique_ptr：vector 變動時牆的位址不變
    std::array<Dog, 2> dogs;
    DormSupervisor supervisor;
    std::vector<std::unique_ptr<ItemBox>> itemBoxes;
    std::vector<std::unique_ptr<FloatingText>> floatingTexts;
    std::vector<std::unique_ptr<EffectSprite>> effectSprites;
    std::vector<std::unique_ptr<SplashParticle>> splashes;
    std::array<CrownCamera, 2> cameras;
    CrownCamera overviewCamera;
    CrownHud hud;
    std::array<bool, 2> hudSeeThrough = {false, false};   // 哪一側的 HUD 面板底下有角色（變半透明）
    bool showOverview = false;
    double zoom;

    Phase phase = Phase::Countdown;
    double countdownTimer;        // 倒數剩幾秒
    double goTextTimer = 0;       // 「開始！」還要顯示幾秒
    double bannerTimer = 0;       // 勝利橫幅還要顯示幾秒
    int winner = 0;               // 1 或 2
    double elapsed = 0;           // 比賽用時（倒數不算）
    double dogTimer;              // 狗還要幾秒才出現
    bool dogsReleased = false;
};
