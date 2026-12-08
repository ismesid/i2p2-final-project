#pragma once

#include "entities/Skill.h"

class PlatformCharacter;

// Roachy 技能：拍翅往上飛（450 px/s、0.6 s），掉出平台時可以飛回來
// 每次滯空只能用一次，落地才重置
class FlutterSkill : public Skill {
public:
    FlutterSkill(PlatformCharacter& owner, double cooldownSeconds);

    void update(double dt) override;

protected:
    bool canActivate() const override;
    bool activate() override;

private:
    PlatformCharacter& fighter;
    bool usedInAir = false;
};
