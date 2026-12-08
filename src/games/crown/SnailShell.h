#pragma once

#include "entities/GameObject.h"
#include "utils/Cooldown.h"

struct ALLEGRO_BITMAP;
class CrownPlayer;
class ResourceManager;

// 蝸牛殼（舊作的皇冠）：不是在地上，就是被某位玩家持有。
// 在地上時 pos 是殼圖片的中心；被持有時跟著持有者，畫在他頭上。
class SnailShell : public GameObject {
public:
    SnailShell(ResourceManager& resources, const Vec2& spawn);

    void update(double dt) override;   // 搶奪冷卻倒數、跟著持有者
    void draw() override;
    // 在地上：用殼的底部排序；被持有：緊接在持有者之後畫（才會在他頭上）
    double sortY() const override;

    CrownPlayer* holder() const;       // 沒人持有時回傳 nullptr
    bool isOnGround() const;

    // 交給某位玩家（撿起、搶奪、除錯都用這個），會同步玩家的持殼狀態
    void giveTo(CrownPlayer& player);
    // 掉在地上的某個位置（M6 跳下高台時使用）
    void drop(const Vec2& groundPos);

    // 搶奪冷卻：只有「搶奪」會啟動，撿起地上的殼不會（同舊作 Crown.pickUp()）
    void startStealCooldown();
    bool canBeStolen() const;
    double stealCooldownRemaining() const;

private:
    ALLEGRO_BITMAP* image;
    CrownPlayer* holderPlayer = nullptr;
    Cooldown stealCooldown;
};
