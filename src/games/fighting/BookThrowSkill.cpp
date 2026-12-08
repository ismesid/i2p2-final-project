#include "games/fighting/BookThrowSkill.h"

#include "games/fighting/PlatformCharacter.h"

using namespace FightingConfig;

BookThrowSkill::BookThrowSkill(PlatformCharacter& owner, double cooldownSeconds)
    : Skill(owner, cooldownSeconds, ""), fighter(owner) {}

bool BookThrowSkill::activate() {
    fighter.fireProjectile(BOOK_THROW, BOOK_SPEED, ProjectileType::Book);
    startCooldown();
    return true;
}
