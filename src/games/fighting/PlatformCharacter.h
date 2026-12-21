#pragma once

#include "entities/Character.h"
#include "games/fighting/FighterSprites.h"
#include "games/fighting/FightingConfig.h"
#include "games/fighting/FightingMap.h"
#include "utils/Rect.h"

#include <allegro5/allegro.h>

#include <memory>

class InputManager;
class ProjectileSpawner;

// 對打用的角色：有重力、會跳、站在平台上、可以出招
// 繼承 Character（HP、能量、硬直、技能欄都在父類別），這裡只寫「平台怎麼動、怎麼打」
// 覆寫的虛擬函式：updateControl（移動與出招）、applyKnockback（被打飛）、
//               modifyIncomingDamage（格擋減傷）、onStunned（被打中斷技能）
class PlatformCharacter : public Character {
public:
    PlatformCharacter(int playerIndex, CharacterId id, InputManager& input, const FightingMap& map,
                      ProjectileSpawner& spawner);

    void draw() override;

    // P1 紅、P2 藍：角色色塊、頭上標籤、HUD 都用同一組顏色
    static ALLEGRO_COLOR playerColor(int playerIndex);

    // 放到出生點，面向畫面中央（守護者交換出生點時也會朝向對手）
    void placeAt(const Vec2& spawn);
    // 裝上 H 技能（存一份指標給 HUD 讀冷卻）
    void installSkill(std::unique_ptr<Skill> skill);
    // 角色圖片（由 FightingGame 每場載入一次，所有回合共用；這裡只借用指標）
    void setSprites(const FighterSprites* sprites);

    // false = 忽略玩家輸入（回合開始倒數、勝負已定時），物理照常
    void setControlEnabled(bool enabled);

    // ── 給 FightingGame 做命中判定 ──
    Rect bodyRect() const;                    // 受擊框
    bool hasActiveHitbox() const;             // 近戰判定或衝刺判定出現中，且還沒打中過
    Rect attackHitbox() const;
    const AttackData& currentAttack() const;
    AttackKind currentKind() const;           // 這招是近戰、射擊、還是拉人（衝刺算近戰）
    void markAttackConnected();               // 這招已經打中，同一招不會打第二次
    bool isDashing() const;                   // Mystery 衝刺中
    void cancelDash();                        // 衝刺被格擋：立刻停下
    int facingSign() const;                   // +1 朝右、-1 朝左
    bool isAttacking() const;                 // 出招中（前搖／判定／後搖）或衝刺中
    bool isOnGround() const;
    const Platform* platformBelow() const;    // 站在哪塊平台上（在空中＝nullptr）
    bool isGuarding() const;
    double heavyCooldownRatio() const;        // 0 = 重攻擊冷卻好了，1 = 剛用完
    double skillCooldownRatio() const;        // 0 = 技能可用，1 = 剛用完
    void refillForDemo();                     // Demo 模式（計畫 014）：能量補滿、重攻擊與技能冷卻歸零
    void clearEnergyForDemoEnd();             // 關掉 Demo：能量歸零，要重新累積
    double heavyCooldownRemaining() const;    // 重攻擊冷卻剩幾秒（HUD 技能格顯示秒數，計畫 013）
    double skillCooldownRemaining() const;    // 技能冷卻剩幾秒
    // 這一幀發生的動作事件（給 FightingGame 播音效；角色本身不碰音效）
    bool jumpedThisFrame() const;
    bool groundJumpedThisFrame() const;       // 這一幀從地面起跳（二段跳不算）→ 冒灰塵
    bool landedThisFrame() const;             // 這一幀落地 → 冒灰塵
    bool swungThisFrame() const;              // 近戰／拉人出判定、或衝刺開始
    bool ultimateStartedThisFrame() const;    // 這一幀發動了大招（重攻擊，計畫 011）

    // ── 大招（計畫 011）──
    bool isUsingHeavy() const;                // 正在出重攻擊（不含 Mystery 衝刺）
    bool isInHeavyStartup() const;            // 重攻擊前搖中（大招演出要在這時才播）
    // 凍結演出時的起手影格：progress 0～1；傳負數＝不用起手影格
    void setUltimatePose(double progress);
    // 格擋高光（按住格擋時的小閃光；凍結時用冰藍色提示「擋得住」）
    void drawGuardGlint(ALLEGRO_COLOR color, float size) const;
    Vec2 guardAnchor() const;                 // 防守部位在畫面上的位置（擋下特效從這裡爆開）

    // 被打中：扣血、硬直、擊退、閃白。direction = 被打飛的水平方向（+1 / -1）
    // 回傳 true = 被正面格擋（只受少量傷害、不被擊退）
    // canBlock = false：這一擊不能格擋（對手凍結前沒在擋的大招，計畫 011）
    bool receiveHit(const AttackData& attack, int direction, bool canBlock = true);

    void applyKnockback(const Vec2& impulse) override;

    // ── 給技能（Skill 子類別）用 ──
    // 從胸口、身體前緣射出飛行道具
    void fireProjectile(const AttackData& attack, double speed, ProjectileType type);
    // 強制位移：這段時間速度固定、不吃走路輸入、不受重力；steerable = 可以左右微調（拍翅）
    void startForcedMove(const Vec2& velocity, double seconds, bool steerable = false);
    // 攻擊被格擋：在 GUARD_PUSHBACK_TIME 秒內往 dir 方向滑開 distance（不影響出招計時）
    void startPushback(double distance, int dir);
    // 衝刺攻擊：這段時間身前有判定框（只命中一次）
    void startDashAttack(const AttackData& attack, double seconds);

protected:
    // 每幀由 Character::update 呼叫；dt = 0 代表「命中停頓中」：只記錄按鍵，不動
    void updateControl(double dt) override;
    // 格擋擋下這一擊時，傷害只剩 20%（至少 1）；其他時候照原本傷害
    int modifyIncomingDamage(int amount) override;
    // 被打中（硬直）：中斷強制位移與衝刺
    void onStunned() override;

private:
    enum class AttackPhase { None, Startup, Active, Recovery };

    void recordInput();                       // 記下跳躍／攻擊／技能的緩衝
    void updateTimers(double dt);
    void rideMovingPlatform();                // 站在移動平台上 → 跟著平台移動
    void updateForcedMove(double dt);
    void jump();
    void updateJump();
    void updateWalk(double dt);
    void updatePushback(double dt);
    void updateGuard();
    void updateAttack(double dt);
    void tryStartAttack();
    bool lightBlockedByPen() const;           // Bob：場上已有筆 → 輕攻擊暫時不能用
    void startAttack(const Move& move);
    void applyGravity(double dt);
    void moveAndCollide(double dt);
    bool isActing() const;                    // 出招、受擊硬直、格擋硬直、強制位移中，不能自由行動
    void drawAttack() const;
    FighterAction currentAction(int& index) const;   // 現在演哪個動作、第幾格
    void drawSprite(ALLEGRO_BITMAP* bmp, double centerX, ALLEGRO_COLOR tint) const;

    InputManager& input;
    const FightingMap& map;
    ProjectileSpawner& spawner;
    MoveSet moves;                            // 這個角色的輕／重攻擊
    Skill* mySkill = nullptr;                 // 技能本體由 Character 的技能欄擁有，這裡只是讀冷卻用
    bool controlEnabled = false;

    Vec2 velocity;
    double pushSpeed = 0;                     // 被格擋推開的滑動速度（px/s，帶方向）
    double pushTimer = 0;                     // 推開還要滑多久
    bool onGround = false;
    const Platform* standingOn = nullptr;     // 現在站在哪塊平台上
    int airJumpsLeft = FightingConfig::AIR_JUMPS;
    double coyoteTimer = 0;
    double jumpBufferTimer = 0;
    bool jumpCutAvailable = false;            // 這次跳躍還能不能「放開按鍵變矮」
    double dropTimer = 0;                     // 下穿中：忽略可下穿平台
    const Platform* droppingFrom = nullptr;

    AttackPhase phase = AttackPhase::None;
    double phaseTimer = 0;
    const Move* move = nullptr;               // 正在出的招（指向 moves.light 或 moves.heavy）
    bool attackConnected = false;
    double attackBufferTimer = 0;
    double heavyBufferTimer = 0;
    double skillBufferTimer = 0;
    double heavyCooldown = 0;

    // 技能用：強制位移與衝刺判定
    Vec2 forcedVelocity;
    double forcedTimer = 0;
    bool forcedSteerable = false;
    const AttackData* dashAttack = nullptr;
    double dashTimer = 0;
    bool dashConnected = false;

    bool guarding = false;
    double guardStunTimer = 0;                // 格擋硬直：擋下攻擊後短暫不能動（但仍在格擋）
    bool blockingThisHit = false;             // receiveHit 判定為格擋時暫時設成 true，給 modifyIncomingDamage 用

    double flashTimer = 0;
    bool jumpEvent = false;
    bool groundJumpEvent = false;
    bool landEvent = false;
    bool heavyHitTaken = false;               // 這次硬直是被重攻擊／衝刺打的 → 演強受擊圖（fight_hit_1）
    // 起跳／落地壓扁拉伸（只影響繪製，碰撞框不變）
    enum class Squash { None, Jump, Land };
    Squash squashKind = Squash::None;
    double squashTimer = 0;
    void squashScale(double& sx, double& sy) const;
    bool swingEvent = false;
    bool ultimateEvent = false;
    double ultimatePose = -1;                 // 凍結演出的起手影格進度（負數＝沒有）
    double blockRecoilTimer = 0;              // 剛擋下：畫面往後縮一點（只影響繪製）

    // 動畫
    const FighterSprites* sprites = nullptr;
    double animTime = 0;                      // 循環動作（待機、走路）用的累計時間
    double skillAnimTimer = 0;                // 技能動畫剩餘時間
    double skillAnimTotal = 1;
};
