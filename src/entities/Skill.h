#pragma once

#include "utils/Cooldown.h"

#include <string>

class Character;

// 技能的抽象父類別：每個角色的技能都是它的子類別（多型）
// 基底只管「冷卻」與「能不能用」，冷卻什麼時候開始由子類別決定
class Skill {
public:
    Skill(Character& owner, double cooldownSeconds, const std::string& iconPath);
    virtual ~Skill() = default;

    bool tryActivate();                    // canActivate() 為真才呼叫 activate()
    virtual void update(double dt);        // 預設：更新冷卻；子類別覆寫時要先呼叫父類別
    virtual void draw() {}                 // 技能自己的畫面（範圍圈、原點標記…）
    virtual void onOwnerStunned() {}       // 擁有者被暈眩時通知：中斷蓄力、衝刺、隱形…
    virtual bool isActive() const { return false; }   // HUD 顯示「使用中」

    double cooldownRatio() const;          // 0 = 可用，1 = 剛開始冷卻
    double cooldownRemaining() const;
    const std::string& iconPath() const;
    void resetCooldown();                  // 冷卻立即歸零（Demo 模式每幀呼叫，計畫 014）

protected:
    virtual bool canActivate() const;      // 預設：冷卻好且擁有者沒有暈眩
    virtual bool activate() = 0;           // 回傳是否真的發動
    void startCooldown();                  // 子類別決定何時開始冷卻

    Character& owner;
    Cooldown cooldown;

private:
    std::string icon;
};
