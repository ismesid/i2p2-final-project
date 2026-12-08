#pragma once

#include "entities/Character.h"
#include "games/fighting/FightingConfig.h"
#include "games/fighting/FightingMap.h"
#include "utils/Rect.h"

#include <allegro5/allegro.h>

class InputManager;

// 對打用的角色：有重力、會跳、站在平台上、可以出招
// 繼承 Character（HP、能量、硬直都在父類別），這裡只寫「平台怎麼動、怎麼打」
// 覆寫的虛擬函式：updateControl（移動與出招）、applyKnockback（被打飛）、modifyIncomingDamage（格擋減傷）
class PlatformCharacter : public Character {
public:
    PlatformCharacter(int playerIndex, CharacterId id, InputManager& input, const FightingMap& map);

    void draw() override;

    // P1 紅、P2 藍：角色色塊、頭上標籤、HUD 都用同一組顏色
    static ALLEGRO_COLOR playerColor(int playerIndex);

    // false = 忽略玩家輸入（回合開始倒數、勝負已定時），物理照常
    void setControlEnabled(bool enabled);

    // ── 給 FightingGame 做命中判定 ──
    Rect bodyRect() const;                    // 受擊框
    bool hasActiveHitbox() const;             // 現在是不是在「判定」階段，且這招還沒打中過
    Rect attackHitbox() const;
    const AttackData& currentAttack() const;
    void markAttackConnected();               // 這招已經打中，同一招不會打第二次
    int facingSign() const;                   // +1 朝右、-1 朝左
    bool isAttacking() const;                 // 出招中（前搖／判定／後搖）
    const Platform* platformBelow() const;    // 站在哪塊平台上（在空中＝nullptr）
    bool isGuarding() const;
    double heavyCooldownRatio() const;        // 0 = 重攻擊冷卻好了，1 = 剛用完

    // 被打中：扣血、硬直、擊退、閃白。direction = 被打飛的水平方向（+1 / -1）
    // 回傳 true = 被正面格擋（只受少量傷害、不被擊退）
    bool receiveHit(const AttackData& attack, int direction);

    void applyKnockback(const Vec2& impulse) override;

protected:
    // 每幀由 Character::update 呼叫；dt = 0 代表「命中停頓中」：只記錄按鍵，不動
    void updateControl(double dt) override;
    // 格擋擋下這一擊時，傷害只剩 20%（至少 1）；其他時候照原本傷害
    int modifyIncomingDamage(int amount) override;

private:
    enum class AttackPhase { None, Startup, Active, Recovery };

    void recordInput();                       // 記下跳躍／攻擊的緩衝
    void updateTimers(double dt);
    void jump();
    void updateJump();
    void updateWalk(double dt);
    void updateGuard();
    void updateAttack(double dt);
    void startAttack(const AttackData& data);
    void applyGravity(double dt);
    void moveAndCollide(double dt);
    bool isActing() const;                    // 出招中、受擊硬直、格擋硬直中，不能自由行動

    InputManager& input;
    const FightingMap& map;
    bool controlEnabled = false;

    Vec2 velocity;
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
    const AttackData* attack = &FightingConfig::LIGHT_ATTACK;
    bool attackConnected = false;
    double attackBufferTimer = 0;
    double heavyBufferTimer = 0;
    double heavyCooldown = 0;

    bool guarding = false;
    double guardStunTimer = 0;                // 格擋硬直：擋下攻擊後短暫不能動（但仍在格擋）
    bool blockingThisHit = false;             // receiveHit 判定為格擋時暫時設成 true，給 modifyIncomingDamage 用

    double flashTimer = 0;
};
