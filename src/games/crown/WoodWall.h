#pragma once

#include "entities/GameObject.h"
#include "utils/Rect.h"

struct ALLEGRO_BITMAP;
class CrownPlayer;

// Student 大招放出的木牆：一個會擋路的矩形障礙物。
// 牆存在多久由 WoodWallSkill 決定（時間到或提早收回時呼叫 kill()），
// 這個類別只記住位置、誰放的、以及「是否已經撞暈過對手」（每面牆只暈一次）。
class WoodWall : public GameObject {
public:
    // center：碰撞框中心（放置者腳底 + 面向 × 150）
    WoodWall(ALLEGRO_BITMAP* image, const Vec2& center, const CrownPlayer& owner);

    void update(double dt) override;
    void draw() override;
    double sortY() const override;   // 用碰撞框底部排序（站在牆下方的人畫在牆前面）

    const Rect& box() const;          // 碰撞框 300×60（世界座標）
    const CrownPlayer& owner() const;

    bool hasStunnedOpponent() const;
    void markStunnedOpponent();

private:
    ALLEGRO_BITMAP* image;
    Rect collision;
    const CrownPlayer& placedBy;
    bool stunnedOpponent = false;
};
