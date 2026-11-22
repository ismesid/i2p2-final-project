#pragma once

#include "games/crown/TopDownCharacter.h"

// 屋頂玩家沿用四向動畫與滑牆移動，另外能從障礙物中脫困。
class CrownPlayer : public TopDownCharacter {
public:
    CrownPlayer(int playerIndex, CharacterId id, InputManager& input, ResourceManager& resources,
                TopDownWorld& world, const Vec2& spawn);

    void resolveStuck();

private:
    Vec2 spawn;
};
