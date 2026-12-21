#pragma once

#include "entities/Animation.h"
#include "entities/Character.h"
#include "games/crown/TopDownWorld.h"

struct ALLEGRO_BITMAP;
class InputManager;
class ResourceManager;

// 俯視角角色：8 方向移動、4 方向走路動畫、撞牆沿牆滑、貼牆與轉角修正（計畫 008）
class TopDownCharacter : public Character {
public:
    static constexpr double FEET_W = 50;      // 腳底碰撞框
    static constexpr double FEET_H = 28;
    static constexpr double BASE_SPEED = 300; // 每秒移動像素
    static constexpr float STUN_STAR_SCALE = 2.0f;     // 暈眩漩渦放大倍率（原圖 15×12）
    static constexpr double STUN_SWAY_DEGREES = 8;     // 暈眩時左右搖晃的角度

    TopDownCharacter(int playerIndex, CharacterId id, InputManager& input, ResourceManager& resources,
                     TopDownWorld& world);

    void draw() override;

    Rect feetRect() const;
    Rect feetRectAt(const Vec2& p) const;

    void setInputEnabled(bool enabled);
    void setAlpha(double value);            // 1 = 不透明，0 = 看不見
    void showUltPose(double seconds);       // 接下來幾秒顯示大招姿勢
    // 抱著蝸牛殼（計畫 013 M3）：有整組 carry_* 圖就換成抱殼走路，否則在胸前畫殼
    void setCarrying(bool value);
    bool isMoving() const;
    int animationFrame() const;
    // 目前影格的頭頂 y（世界座標），讓頭上的東西（例如嘲諷表情、撿道具的浮字）知道要畫在哪
    double headTopY() const;
    double alphaValue() const;
    double drawScale() const;   // 圖片放大倍率：讓四個角色畫出來一樣高

protected:
    void updateControl(double dt) override;
    // 這一幀能不能用鍵盤移動；預設「有開啟輸入且沒有暈眩」，CrownPlayer 會再加上技能造成的鎖定
    virtual bool canMoveByInput() const;

    // 依輸入算出移動方向（未正規化，例如 (1,-1)）
    Vec2 readInputDirection() const;
    // 軸分離移動：先動 x、再動 y（所以能沿牆滑）。整步會撞到的那一軸改成一次 1 px 前進到貼牆為止。
    // 回傳是否有被擋（任何一軸沒走完整步）
    bool moveBy(const Vec2& delta);
    // 轉角修正：只按一個方向、被轉角擋住時，若往旁邊偏 CORNER_NUDGE px 內就能過，這一幀往那邊滑一點
    void tryCornerSlide(const Vec2& dir, double stepLength);

    InputManager& input;
    ResourceManager& resources;
    TopDownWorld& world;

    // 目前要畫的影格（走路、抱殼走路或大招姿勢）；CrownPlayer 畫加速殘影時也用它
    ALLEGRO_BITMAP* currentFrame() const;

private:
    // 暈眩漩渦：front = false 畫頭後面那半圈、true 畫前面那半圈
    void drawStunStars(float centerX, float headTop, float spriteW, bool front) const;
    // moveBy() 的一軸：能整步就整步，否則一次 1 px 貼過去；回傳是否走完整步
    bool moveAxis(double amount, bool horizontal);
    // 這一幀的圖裡沒有殼、要用程式在胸前補畫（沒有抱殼圖，或正在擺大招姿勢）
    bool needsChestShell() const;
    // 殼畫在腰部高度；sizeScale = 相對 SHELL_HELD_W/H 的放大倍率
    void drawChestShell(float bob, float sizeScale) const;

    enum Dir { DIR_UP = 0, DIR_DOWN = 1, DIR_LEFT = 2, DIR_RIGHT = 3 };

    Animation walk[4];
    Animation ult[4];
    Animation carry[4];
    bool hasCarryFrames = false;   // 這個角色 16 張 carry_* 是否全部存在
    bool carrying = false;
    int dirIndex = DIR_DOWN;
    bool moving = false;
    bool inputEnabled = true;
    double alpha = 1.0;
    double scale = 1.0;   // 見 drawScale()
    double ultPoseTimer = 0;
    double stunSpin = 0;      // 暈眩動畫的計時
};
