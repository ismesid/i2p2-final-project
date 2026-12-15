#pragma once

#include "entities/GameObject.h"
#include "utils/Rect.h"

#include <allegro5/allegro.h>

class PlatformCharacter;

// 揮擊範圍特效（計畫 011 試玩回饋）：近戰招式進入判定階段時，在判定框上畫一道月牙形刀光，
// 月牙的大小剛好等於判定框 → 玩家看得出「打得到哪裡」。
// 刀光跟著出招者移動（輕攻擊可以邊走邊打），0.14 秒（重攻擊 0.22 秒）後自己 kill()。
class SwingArc : public GameObject {
public:
    SwingArc(const PlatformCharacter& owner, bool heavy, ALLEGRO_COLOR color);

    void update(double dt) override;
    void draw() override;

private:
    const PlatformCharacter& owner;   // 每回合重建角色時特效也會清掉，所以參考一定有效
    Rect offset;                      // 判定框相對出招者腳底的位置
    int facing;
    bool heavy;
    ALLEGRO_COLOR color;
    double life;
    double timer = 0;
};
