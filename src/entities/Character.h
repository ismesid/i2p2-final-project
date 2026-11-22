#pragma once

#include "entities/CharacterInfo.h"
#include "entities/GameObject.h"
#include "entities/Skill.h"
#include "entities/StatusEffect.h"

#include <memory>
#include <string>
#include <vector>

// 角色的抽象父類別：放「搶蝸牛殼」與「對打」共通的東西
// （HP、能量、暈眩、狀態效果、面向、技能）；怎麼移動交給子類別
class Character : public GameObject {
public:
    static constexpr int SKILL_SLOTS = 3;
    static constexpr int MAX_ENERGY = 100;

    Character(int playerIndex, CharacterId id, int maxHp);
    ~Character() override;

    // 1. 更新暈眩、狀態效果、技能  2. 一律呼叫 updateControl()（暈眩中也會呼叫）
    void update(double dt) override;

    int playerIndex() const;
    CharacterId characterId() const;

    // HP（對打用）
    void takeDamage(int amount);    // 實際扣的量 = modifyIncomingDamage(amount)
    void heal(int amount);
    int hp() const;
    int maxHp() const;
    bool isDead() const;

    // 能量（對打用，上限 100）
    void addEnergy(int amount);
    bool spendEnergy(int amount);   // 不夠就回傳 false、不扣
    int energy() const;

    // 暈眩／受擊硬直
    void stun(double seconds);      // 取剩餘較長者；通知子類別與每個技能
    bool isStunned() const;
    double stunRemaining() const;

    // 狀態效果：以「種類 + 來源」區分，同來源只延長不縮短，不同來源並存
    void addEffect(StatusType type, double seconds, double value, const std::string& source);
    bool hasEffect(StatusType type) const;
    double effectRemaining(StatusType type) const;   // 同種取最長者（給 HUD）
    void clearEffect(StatusType type, const std::string& source);
    const std::vector<StatusEffect>& effects() const;
    // 預設：所有 SpeedUp 相乘 ÷ 所有 SlowDown 相乘；子類別可覆寫（例：持殼變慢）
    virtual double speedMultiplier() const;

    // 面向（單位向量）：俯視角 8 方向，平台只有左右
    Vec2 facing() const;

    // 擊退：預設不處理，對打的 PlatformCharacter 會覆寫
    virtual void applyKnockback(const Vec2& /*impulse*/) {}

    // 技能欄（最多 3 格）
    void setSkill(int slot, std::unique_ptr<Skill> skill);
    Skill* skill(int slot);

protected:
    virtual void updateControl(double dt) = 0;   // 子類別：讀輸入、移動、動畫；暈眩中自行忽略輸入
    virtual void onStunned() {}
    virtual int modifyIncomingDamage(int amount) { return amount; }   // 對打：防禦減傷、無敵

    // 某種效果所有數值相乘；skipSource 非空時略過該來源
    double effectProduct(StatusType type, const std::string& skipSource = "") const;
    void setFacing(const Vec2& dir);

private:
    int playerNumber;
    CharacterId idValue;
    int currentHp;
    int maximumHp;
    int currentEnergy = 0;
    double stunTimer = 0;
    std::vector<StatusEffect> effectList;
    Vec2 facingDir{0, 1};
    std::unique_ptr<Skill> skills[SKILL_SLOTS];
};
