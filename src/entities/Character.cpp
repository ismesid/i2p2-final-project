#include "entities/Character.h"

#include <algorithm>

Character::Character(int playerIndex, CharacterId id, int maxHp)
    : playerNumber(playerIndex), idValue(id), currentHp(maxHp), maximumHp(maxHp) {}

Character::~Character() = default;

void Character::update(double dt) {
    // 暈眩倒數
    if (stunTimer > 0) {
        stunTimer -= dt;
        if (stunTimer < 0) stunTimer = 0;
    }

    // 狀態效果倒數，時間到就移除
    for (StatusEffect& e : effectList) e.remaining -= dt;
    effectList.erase(std::remove_if(effectList.begin(), effectList.end(),
                                    [](const StatusEffect& e) { return e.remaining <= 0; }),
                     effectList.end());

    // 技能冷卻與持續效果
    for (auto& s : skills) {
        if (s) s->update(dt);
    }

    // 子類別的操作（暈眩中也呼叫，讓子類別能繼續套用重力、空中動畫等）
    updateControl(dt);
}

int Character::playerIndex() const { return playerNumber; }
CharacterId Character::characterId() const { return idValue; }

void Character::takeDamage(int amount) {
    int actual = modifyIncomingDamage(amount);
    currentHp = std::max(0, currentHp - actual);
}

void Character::heal(int amount) { currentHp = std::min(maximumHp, currentHp + amount); }
int Character::hp() const { return currentHp; }
int Character::maxHp() const { return maximumHp; }
bool Character::isDead() const { return currentHp <= 0; }

void Character::addEnergy(int amount) { currentEnergy = std::clamp(currentEnergy + amount, 0, MAX_ENERGY); }

bool Character::spendEnergy(int amount) {
    if (currentEnergy < amount) return false;
    currentEnergy -= amount;
    return true;
}

int Character::energy() const { return currentEnergy; }

void Character::stun(double seconds) {
    if (seconds > stunTimer) stunTimer = seconds;
    onStunned();
    for (auto& s : skills) {
        if (s) s->onOwnerStunned();
    }
}

bool Character::isStunned() const { return stunTimer > 0; }
double Character::stunRemaining() const { return stunTimer; }

void Character::addEffect(StatusType type, double seconds, double value, const std::string& source) {
    for (StatusEffect& e : effectList) {
        if (e.type == type && e.source == source) {
            // 同種同來源：只延長、不縮短
            e.remaining = std::max(e.remaining, seconds);
            e.value = std::max(e.value, value);
            return;
        }
    }
    effectList.push_back(StatusEffect{type, source, seconds, value});
}

bool Character::hasEffect(StatusType type) const { return effectRemaining(type) > 0; }

double Character::effectRemaining(StatusType type) const {
    double longest = 0;
    for (const StatusEffect& e : effectList) {
        if (e.type == type) longest = std::max(longest, e.remaining);
    }
    return longest;
}

void Character::clearEffect(StatusType type, const std::string& source) {
    effectList.erase(std::remove_if(effectList.begin(), effectList.end(),
                                    [&](const StatusEffect& e) { return e.type == type && e.source == source; }),
                     effectList.end());
}

const std::vector<StatusEffect>& Character::effects() const { return effectList; }

double Character::effectProduct(StatusType type, const std::string& skipSource) const {
    double product = 1.0;
    for (const StatusEffect& e : effectList) {
        if (e.type != type) continue;
        if (!skipSource.empty() && e.source == skipSource) continue;
        product *= e.value;
    }
    return product;
}

double Character::speedMultiplier() const {
    return effectProduct(StatusType::SpeedUp) / effectProduct(StatusType::SlowDown);
}

Vec2 Character::facing() const { return facingDir; }

void Character::setFacing(const Vec2& dir) {
    if (dir.length() > 0) facingDir = dir.normalized();
}

void Character::setSkill(int slot, std::unique_ptr<Skill> s) {
    if (slot < 0 || slot >= SKILL_SLOTS) return;
    skills[slot] = std::move(s);
}

Skill* Character::skill(int slot) {
    if (slot < 0 || slot >= SKILL_SLOTS) return nullptr;
    return skills[slot].get();
}
