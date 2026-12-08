#pragma once

#include "entities/Skill.h"

class PlatformCharacter;

// Mystery 技能：往前高速衝刺 300 px（0.25 s），路徑上撞到對手造成 15 傷害、擊退 500
// 每次衝刺只命中一次；被格擋就立刻停下
class DashStrikeSkill : public Skill {
public:
    DashStrikeSkill(PlatformCharacter& owner, double cooldownSeconds);

protected:
    bool activate() override;

private:
    PlatformCharacter& fighter;
};
