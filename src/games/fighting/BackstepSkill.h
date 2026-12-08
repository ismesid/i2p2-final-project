#pragma once

#include "entities/Skill.h"

class PlatformCharacter;

// Bob 技能：往面向的反方向閃 200 px（0.15 s），拉開近身距離
class BackstepSkill : public Skill {
public:
    BackstepSkill(PlatformCharacter& owner, double cooldownSeconds);

protected:
    bool activate() override;

private:
    PlatformCharacter& fighter;
};
