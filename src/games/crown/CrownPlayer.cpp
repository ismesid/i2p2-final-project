#include "games/crown/CrownPlayer.h"

#include "core/AudioManager.h"
#include "core/InputManager.h"
#include "core/ResourceManager.h"
#include "games/crown/BobStealthSkill.h"
#include "games/crown/BoostSkill.h"
#include "games/crown/CrownConfig.h"
#include "games/crown/CrownGame.h"
#include "games/crown/MysteryDashSkill.h"
#include "games/crown/RoachPullSkill.h"
#include "games/crown/WoodWallSkill.h"
#include "ui/UiDraw.h"

#include <allegro5/allegro_primitives.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <memory>

namespace {
// 推出時的檢查順序固定：右、左、上、下，再來四個斜向；同一個距離先找到的方向就用它
const std::array<Vec2, 8> UNSTUCK_DIRECTIONS = {
    Vec2(1, 0), Vec2(-1, 0), Vec2(0, -1), Vec2(0, 1),
    Vec2(1, -1).normalized(), Vec2(-1, -1).normalized(),
    Vec2(1, 1).normalized(), Vec2(-1, 1).normalized()
};
}

CrownPlayer::CrownPlayer(int playerIndex, CharacterId id, InputManager& input, ResourceManager& resources,
                         CrownGame& game, const Vec2& spawn)
    : TopDownCharacter(playerIndex, id, input, resources, game), game(game), spawn(spawn) {
    setPosition(spawn);

    // 技能欄：slot 0 = 共通加速；slot 1 = 依角色的大招。
    // 這是整個遊戲裡唯一依角色分支的地方，之後一律透過 Skill* 呼叫（多型）。
    setSkill(BOOST_SLOT, std::make_unique<BoostSkill>(*this));
    switch (id) {
    case CharacterId::Student:
        setSkill(ULT_SLOT, std::make_unique<WoodWallSkill>(*this, game));
        break;
    case CharacterId::Roachy:
        setSkill(ULT_SLOT, std::make_unique<RoachPullSkill>(*this, game));
        break;
    case CharacterId::Bob:
        setSkill(ULT_SLOT, std::make_unique<BobStealthSkill>(*this, game));
        break;
    case CharacterId::Mystery:
        setSkill(ULT_SLOT, std::make_unique<MysteryDashSkill>(*this, game));
        break;
    }
}

void CrownPlayer::update(double dt) {
    Character::update(dt);   // 暈眩、狀態效果、技能 → updateControl()
    updateGhosts(dt);
    if (tauntTimer > 0) tauntTimer -= dt;
    if (tauntCooldown > 0) tauntCooldown -= dt;
}

void CrownPlayer::updateControl(double dt) {
    // 空中：不能操作，只照拋物線落下（暈眩中也會繼續落下，不會停在半空中）
    if (isAirborne()) {
        updateJump(dt);
        return;
    }

    TopDownCharacter::updateControl(dt);   // 方向鍵移動與動畫
    if (pulled) return;   // 被 Roachy 吸附中完全不能操作（連技能鍵也無效）
    updateFootsteps(dt);

    // 跳下高台：腳底在跳下帶內、而且按住「下」（被紅磚立面擋住時腳底剛好停在跳下帶裡）
    if (canMoveByInput() && input.isDown(playerIndex(), Action::Down)) {
        if (const CrownMap::Ledge* ledge = game.map().ledgeAt(position())) {
            startJump(ledge->landY);
            return;
        }
    }

    // 技能鍵：P1 F／G、P2 ,／.；能不能用（冷卻、暈眩）由 Skill::tryActivate() 判斷
    if (input.wasPressed(playerIndex(), Action::Action1) && skill(BOOST_SLOT)->tryActivate()) {
        game.audio().playSfx(CrownConfig::SFX_BOOST);
    }
    if (input.wasPressed(playerIndex(), Action::Action2) && skill(ULT_SLOT)->tryActivate()) {
        showUltPose(CrownConfig::ULT_POSE_SECONDS);   // 大招發動：換成大招姿勢
    }

    // 嘲諷（H／/）：頭上冒出表情 + 笑聲，冷卻 2 秒；純裝飾，不影響遊戲
    if (input.wasPressed(playerIndex(), Action::Action3) && tauntCooldown <= 0) {
        tauntTimer = CrownConfig::TAUNT_SECONDS;
        tauntCooldown = CrownConfig::TAUNT_COOLDOWN;
        game.audio().playSfx(CrownConfig::SFX_LAUGH);
    }
}

void CrownPlayer::startJump(double landY) {
    // 持殼跳下：殼留在起跳點（高台邊緣），讓對手有機會上去撿
    if (holdingShell) game.shell().drop(position() - Vec2(0, CrownConfig::SHELL_DROP_LIFT));
    airTimer = CrownConfig::JUMP_SECONDS;
    jumpStartY = pos.y;
    jumpLandY = landY;
}

void CrownPlayer::updateJump(double dt) {
    airTimer = std::max(airTimer - dt, 0.0);
    // 腳底 y 線性移到落地點（會「穿過」紅磚立面，所以空中不做卡牆保險）；跳躍高度只在畫圖時加上
    const double t = 1.0 - airTimer / CrownConfig::JUMP_SECONDS;   // 0 → 1
    pos.y = jumpStartY + (jumpLandY - jumpStartY) * t;
    if (airTimer <= 0) {
        // 落地：速度 ×0.5、1.5 秒；來源 "ledge"，持殼與否都會套用（舊作 FloorTrigger）
        addEffect(StatusType::SlowDown, CrownConfig::LEDGE_SLOW_SECONDS, CrownConfig::LEDGE_SLOW_DIVISOR, "ledge");
    }
}

void CrownPlayer::updateFootsteps(double dt) {
    if (!isMoving()) {
        footstepTimer = 0;   // 停下來再走，第一步馬上有聲音
        return;
    }
    footstepTimer -= dt;
    if (footstepTimer <= 0) {
        game.audio().playSfx(CrownConfig::SFX_FOOTSTEP, CrownConfig::FOOTSTEP_GAIN);
        footstepTimer = CrownConfig::FOOTSTEP_INTERVAL;
    }
}

void CrownPlayer::updateGhosts(double dt) {
    for (Ghost& ghost : ghosts) ghost.age += dt;
    ghosts.erase(std::remove_if(ghosts.begin(), ghosts.end(),
                                [](const Ghost& g) { return g.age >= CrownConfig::GHOST_SECONDS; }),
                 ghosts.end());

    // 加速技能使用中、而且有在移動 → 每 0.05 秒在目前位置留一個殘影
    if (!skill(BOOST_SLOT)->isActive() || !isMoving()) return;
    ghostTimer -= dt;
    if (ghostTimer <= 0) {
        ghosts.push_back(Ghost{position(), currentFrame(), 0});
        ghostTimer = CrownConfig::GHOST_INTERVAL;
    }
}

void CrownPlayer::draw() {
    const float a = static_cast<float>(alphaValue());   // Bob 隱形時己方畫面是半透明

    // 1. 加速殘影：越舊越淡，帶一點藍色
    for (const Ghost& ghost : ghosts) {
        if (!ghost.frame) continue;
        const float k = static_cast<float>(CrownConfig::GHOST_ALPHA * (1.0 - ghost.age / CrownConfig::GHOST_SECONDS)) * a;
        const float w = static_cast<float>(al_get_bitmap_width(ghost.frame));
        const float h = static_cast<float>(al_get_bitmap_height(ghost.frame));
        al_draw_tinted_bitmap(ghost.frame, al_map_rgba_f(0.5f * k, 0.8f * k, k, k),
                              static_cast<float>(ghost.feet.x) - w / 2, static_cast<float>(ghost.feet.y) - h, 0);
    }

    // 2. 角色本體。空中時：地上畫影子，圖片往上抬「拋物線高度」。
    //    做法：暫時把 pos 往上移再呼叫父類別的 draw()，畫完馬上還原（pos 本身仍是地面上的位置）
    double lift = 0;
    if (isAirborne()) {
        const double t = 1.0 - airTimer / CrownConfig::JUMP_SECONDS;
        lift = 4 * CrownConfig::JUMP_HEIGHT * t * (1 - t);   // t = 0.5 時最高
        // 影子：離地越高越小（預乘 alpha，黑色只要設 a）
        const float shrink = static_cast<float>(1.0 - 0.4 * lift / CrownConfig::JUMP_HEIGHT);
        al_draw_filled_ellipse(static_cast<float>(pos.x), static_cast<float>(pos.y) - 4, 34 * shrink, 12 * shrink,
                               al_map_rgba_f(0, 0, 0, 0.6f * a));
    }
    const Vec2 ground = pos;
    pos.y -= lift;
    TopDownCharacter::draw();
    const float headTop = static_cast<float>(headTopY());
    pos = ground;

    // 3. 嘲諷表情：畫在頭的右上方，不和殼、星星、P 標記疊在一起
    if (tauntTimer > 0) drawTaunt(headTop);
}

void CrownPlayer::drawTaunt(float headTop) {
    ALLEGRO_BITMAP* emote = resources.bitmap(CrownConfig::TAUNT_IMAGE);
    const float size = static_cast<float>(CrownConfig::TAUNT_SIZE);
    const float a = static_cast<float>(alphaValue());
    // 剛出現時從小彈到正常大小（前 0.15 秒）
    const double shown = CrownConfig::TAUNT_SECONDS - tauntTimer;
    const float pop = static_cast<float>(std::min(shown / 0.15, 1.0));
    UiDraw::fitImage(emote, static_cast<float>(pos.x) + 48, headTop + 10, size * pop, size * pop,
                     al_map_rgba_f(a, a, a, a));
}

bool CrownPlayer::canMoveByInput() const {
    return TopDownCharacter::canMoveByInput() && !pulled && !skillMoving && !isAirborne();
}

void CrownPlayer::resolveStuck() {
    // Mystery 回程中會穿牆，這時不能推出，否則每幀被推回去、永遠回不到原點（同舊作 isReturning）
    // 空中也一樣：腳底正在「穿過」紅磚立面，落地後才恢復
    if (passingThroughWalls || isAirborne()) return;
    if (!world.isBlocked(feetRect(), *this)) return;

    // 先查離現在最近的一圈，測到能容納完整腳底框的位置就移過去。
    for (int distance = CrownConfig::UNSTUCK_STEP; distance <= CrownConfig::UNSTUCK_DISTANCE;
         distance += CrownConfig::UNSTUCK_STEP) {
        for (const Vec2& direction : UNSTUCK_DIRECTIONS) {
            const Vec2 candidate = position() + direction * distance;
            if (!world.isBlocked(feetRectAt(candidate), *this)) {
                setPosition(candidate);
                return;
            }
        }
    }

    // 除錯若把人放到屋頂太遠的地方，以可站的出生點恢復。
    if (!world.isBlocked(feetRectAt(spawn), *this)) setPosition(spawn);
}

bool CrownPlayer::canStandAt(const Vec2& feet) const { return !world.isBlocked(feetRectAt(feet), *this); }

bool CrownPlayer::tryStep(const Vec2& delta) {
    const Vec2 target = position() + delta;
    if (!canStandAt(target)) return false;
    setPosition(target);
    return true;
}

void CrownPlayer::pushBy(const Vec2& delta) { moveBy(delta); }
void CrownPlayer::setPulled(bool value) { pulled = value; }
void CrownPlayer::setSkillMoving(bool value) { skillMoving = value; }
void CrownPlayer::setPassingThroughWalls(bool value) { passingThroughWalls = value; }
bool CrownPlayer::isPassingThroughWalls() const { return passingThroughWalls; }

bool CrownPlayer::isInHiddenPhase() const {
    const double remaining = effectRemaining(StatusType::Invisible);
    if (remaining <= 0) return false;
    // 從發動起算第幾個 0.5 秒：第 0、2、4… 段隱形，第 1、3、5… 段現形（舊作從隱形開始）
    const double elapsed = CrownConfig::BOB_SKILL_SECONDS - remaining;
    const int segment = static_cast<int>(std::floor(elapsed / CrownConfig::BOB_BLINK_SECONDS));
    return segment % 2 == 0;
}

void CrownPlayer::setHoldingShell(bool holding) { holdingShell = holding; }
bool CrownPlayer::isHoldingShell() const { return holdingShell; }

double CrownPlayer::holdTime() const { return heldSeconds; }
void CrownPlayer::addHoldTime(double seconds) { heldSeconds += seconds; }
void CrownPlayer::setHoldTime(double seconds) { heldSeconds = seconds; }

bool CrownPlayer::canTouchShell() const { return !isStunned() && !isAirborne(); }
bool CrownPlayer::canTouchObjects() const { return !isAirborne(); }

bool CrownPlayer::isAirborne() const { return airTimer > 0; }
Vec2 CrownPlayer::landingPoint() const { return isAirborne() ? Vec2(pos.x, jumpLandY) : pos; }

double CrownPlayer::speedMultiplier() const {
    const double speedUp = effectProduct(StatusType::SpeedUp);
    if (holdingShell) {
        // 持殼：變慢 15%，而且略過來源為 "item" 的減速（舊作的平衡設計）
        return speedUp * CrownConfig::HOLDER_SPEED / effectProduct(StatusType::SlowDown, "item");
    }
    return speedUp / effectProduct(StatusType::SlowDown);
}

double CrownPlayer::headDecorationHeight() const {
    if (!holdingShell) return 0;
    // 頭上的殼高度加上間隔，P1／P2 標記就畫在殼的上面
    return CrownConfig::SHELL_HEAD_H + CrownConfig::SHELL_HEAD_GAP;
}
