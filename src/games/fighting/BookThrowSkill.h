#pragma once

#include "entities/Skill.h"

class PlatformCharacter;

// Student 技能：朝前丟出原文書（飛行道具，速度 700、傷害 15、擊退 300）
class BookThrowSkill : public Skill {
public:
    BookThrowSkill(PlatformCharacter& owner, double cooldownSeconds);

protected:
    bool activate() override;

private:
    PlatformCharacter& fighter;   // Skill 基底存的是 Character&，這裡多存一份平台角色才能用它的函式
};
