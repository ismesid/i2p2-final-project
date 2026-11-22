#pragma once

#include "utils/Vec2.h"

// 所有遊戲物件的抽象父類別：有位置、會更新、會畫出來
class GameObject {
public:
    virtual ~GameObject() = default;

    virtual void update(double dt) = 0;
    virtual void draw() = 0;

    // 位置是「腳底中心」，俯視角用它的 y 決定誰畫在前面
    Vec2 position() const;
    void setPosition(const Vec2& p);
    virtual double sortY() const;

    bool isAlive() const;
    void kill();   // 標記為死亡，由擁有者之後移除

protected:
    Vec2 pos;
    bool alive = true;
};
