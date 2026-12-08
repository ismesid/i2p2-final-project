#pragma once

#include "entities/Animation.h"
#include "entities/Character.h"
#include "games/crown/TopDownWorld.h"

struct ALLEGRO_BITMAP;
class InputManager;
class ResourceManager;

// 俯視角角色：8 方向移動、4 方向走路動畫、撞牆沿牆滑
class TopDownCharacter : public Character {
public:
    static constexpr double FEET_W = 50;      // 腳底碰撞框
    static constexpr double FEET_H = 28;
    static constexpr double BASE_SPEED = 300; // 每秒移動像素
    static constexpr double STUN_ICON_SIZE = 40;  // 頭上暈眩星星的大小

    TopDownCharacter(int playerIndex, CharacterId id, InputManager& input, ResourceManager& resources,
                     TopDownWorld& world);

    void draw() override;

    Rect feetRect() const;
    Rect feetRectAt(const Vec2& p) const;

    void setInputEnabled(bool enabled);
    void setAlpha(double value);            // 1 = 不透明，0 = 看不見
    void showUltPose(double seconds);       // 接下來幾秒顯示大招姿勢
    bool isMoving() const;
    int animationFrame() const;
    // 目前影格的頭頂 y（世界座標），讓頭上的物件（例如蝸牛殼）知道要畫在哪
    double headTopY() const;
    double alphaValue() const;

protected:
    void updateControl(double dt) override;
    // 頭上額外放了東西時，P1／P2 標記要往上移多少；預設 0，CrownPlayer 持殼時覆寫
    virtual double headDecorationHeight() const { return 0; }
    // 這一幀能不能用鍵盤移動；預設「有開啟輸入且沒有暈眩」，CrownPlayer 會再加上技能造成的鎖定
    virtual bool canMoveByInput() const;

    // 依輸入算出移動方向（未正規化，例如 (1,-1)）
    Vec2 readInputDirection() const;
    // 軸分離移動：先動 x、再動 y，被擋的那一軸取消（所以能沿牆滑）；回傳是否有被擋
    bool moveBy(const Vec2& delta);

    InputManager& input;
    ResourceManager& resources;
    TopDownWorld& world;

    // 目前要畫的影格（走路或大招姿勢）；CrownPlayer 畫加速殘影時也用它
    ALLEGRO_BITMAP* currentFrame() const;

private:
    enum Dir { DIR_UP = 0, DIR_DOWN = 1, DIR_LEFT = 2, DIR_RIGHT = 3 };

    Animation walk[4];
    Animation ult[4];
    int dirIndex = DIR_DOWN;
    bool moving = false;
    bool inputEnabled = true;
    double alpha = 1.0;
    double ultPoseTimer = 0;
    double stunSpin = 0;      // 暈眩星星的晃動
};
