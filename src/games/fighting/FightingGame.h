#pragma once

#include "core/MiniGame.h"
#include "games/fighting/FightingHud.h"
#include "games/fighting/FightingMap.h"
#include "games/fighting/HitSpark.h"
#include "games/fighting/PlatformCharacter.h"
#include "games/fighting/Projectile.h"
#include "games/fighting/ProjectileSpawner.h"
#include "games/fighting/UltimateCutIn.h"

#include <memory>
#include <string>
#include <vector>

// 蝸牛殼保衛戰（橫向平台對打）
// 繼承 MiniGame：暫停選單、Restart、結束後跳結算畫面都由父類別處理，這裡只寫對打本身
// 同時實作 ProjectileSpawner 介面：角色和技能透過它生成飛行道具，飛行道具由這裡統一更新與判定
// 負責：選地圖、回合流程（三戰兩勝）、計時、命中判定、命中停頓、場外與勝負
class FightingGame : public MiniGame, public ProjectileSpawner {
public:
    explicit FightingGame(Game& game);

    void onEnter() override;
    // 截圖除錯：map=lakeside|rooftop（要寫在最前面）、
    //           p1hp=、p2hp=、p1pos=x,y、p2pos=x,y、p1energy=、p2energy=、time=
    void applyDebugOption(const std::string& key, const std::string& value) override;

    // ProjectileSpawner
    void spawnProjectile(Character& owner, const AttackData& attack, const Vec2& center, int direction,
                         double speed, ProjectileType type) override;
    int countOwnedBy(const Character& owner, ProjectileType type) const override;

protected:
    void updateGame(double dt) override;
    void drawGame() override;
    ControlsSheet controlsSheet() const override;   // 開場按鍵說明（計畫 010）
    bool supportsDemoMode() const override { return true; }   // 按 0 切換 Demo 模式（計畫 014）
    void onDemoModeChanged(bool on) override;                 // 關掉 Demo 時兩人能量歸零

private:
    // MapSelect：自由模式進場先選地圖（只畫卡片，角色還沒建立）
    // Intro：「Round N / Fight!」倒數，不能操作
    // Fighting：對戰中
    // RoundOver：勝負已定，顯示勝者（忽略輸入與命中，角色只跑物理）
    enum class RoundState { MapSelect, Intro, Fighting, RoundOver };
    static constexpr int MAP_LAKESIDE = 0;
    static constexpr int MAP_ROOFTOP = 1;

    void updateMapSelect();
    void drawMapSelect();
    void beginMatch(int mapIndex);   // 設定地圖 → 從第 1 回合開始
    void startRound();
    std::unique_ptr<Skill> createSkill(PlatformCharacter& p);
    double computeWorldDt(double dt);   // 命中停頓 → 0、KO 慢動作 → 變慢、其他 → 原本的 dt
    void startShake();
    void updateWorld(double worldDt);   // 地圖（移動平台）→ 角色 → 飛行道具
    void updateFighting(double dt);
    void separateBodies();
    static double pushRoom(const PlatformCharacter& p, int dir);   // 這個方向還能被推多遠
    void checkHits();
    void checkProjectileHits();
    // where = 命中點（畫火花）；canBlock = false 時無視格擋（大招）；回傳是否被格擋
    bool applyHit(int attackerIndex, const AttackData& attack, int direction, const Vec2& where, bool canBlock);
    void removeDeadProjectiles();
    void checkRoundEnd();
    void onTimeUp();
    void endRound(int winner);   // 0 = 平手、1 = P1、2 = P2
    void finishMatch();
    void setControl(bool enabled);

    // ── 大招演出（計畫 011）──
    void checkUltimateEvents();      // updateFighting 結尾：有人發動大招 → 凍結全場、開始演出
    void startCutIn(int playerIndex);
    void updateCutIn(double dt);     // 演出中只跑這個：其他東西全部凍結
    void drawWindupLayer();          // 起手段：遮罩 → 發動者 → 對手格擋提示 → 起手特效
    void drawHeavyTelegraph(const PlatformCharacter& p);   // 大招前搖的攻擊範圍預告

    // 跨場次記憶（Restart 會重新建立 FightingGame，所以用 static）
    static int lastMapChoice;   // 自由模式上次選的地圖：選地圖游標預設停在這裡

    FightingMap map;
    FightingMap previews[2];   // 選地圖畫面的兩張預覽（湖畔、頂樓），建構時載入圖片
    int mapIndex = MAP_LAKESIDE;
    int mapCursor = MAP_LAKESIDE;
    FightingHud hud;
    std::unique_ptr<PlatformCharacter> players[2];
    std::unique_ptr<FighterSprites> sprites[2];   // 角色圖片：整場只載入一次，每回合重建角色時借給新角色
    std::vector<std::unique_ptr<Projectile>> projectiles;
    // 特效（命中火花、格擋爆開…）：都是 GameObject，統一 update / draw / 移除（多型）
    // 用真實時間播放：命中停頓時畫面凍結，特效照樣綻開；大招演出時才一起停
    std::vector<std::unique_ptr<GameObject>> effects;

    std::unique_ptr<UltimateCutIn> cutIn;   // 正在播的大招演出（nullptr = 沒有）
    int cutInPlayer = 0;                    // 誰的大招（0 = P1、1 = P2）
    int pendingUltimate = -1;               // 兩人同一幀發動：另一個人排隊等著播
    bool ultimatePierce[2] = {false, false};   // 這次大招能不能無視格擋（凍結前對手沒在擋 → true）

    RoundState state = RoundState::MapSelect;
    double stateTimer = 0;
    int roundNumber = 0;
    int wins[2] = {0, 0};
    int roundWinner = 0;
    double timeLeft = 0;
    bool overtime = false;
    double overtimeBannerTimer = 0;
    double hitstopTimer = 0;     // 命中停頓剩餘時間
    double slowmoTimer = 0;      // KO 慢動作剩餘時間（真實秒數）
    double shakeTimer = 0;       // 畫面震動剩餘時間
    Vec2 shakeOffset;
    double elapsed = 0;          // 整場秒數（結算用）
    int damageDealt[2] = {0, 0};
};
