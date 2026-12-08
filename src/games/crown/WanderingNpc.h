#pragma once

#include "entities/GameObject.h"
#include "utils/Rect.h"

class CrownGame;
class CrownPlayer;

// 會在地圖上走來走去的 NPC（抽象類別）：流浪狗 Dog 與舍監 DormSupervisor 共用。
//   基底負責「走一步、撞牆就換方向」；子類別覆寫：
//     think(dt)            這一幀要往哪走（狗：隨機亂跑；舍監：追最近的玩家）
//     onTouchPlayer(...)   碰到玩家時做什麼（狗：掉道具箱；舍監：讓人暈眩）
class WanderingNpc : public GameObject {
public:
    WanderingNpc(CrownGame& game, double speed, double feetW, double feetH);

    // 1. think() 決定方向  2. moveStep() 走一步  3. 撞牆 → onBlocked()
    void update(double dt) override;

    // 目前在不在場上（狗被碰到後會消失一段時間）；不在場上時不移動、不碰撞、不畫
    virtual bool isPresent() const { return true; }
    virtual void onTouchPlayer(CrownPlayer& player) = 0;

    Rect feetRect() const;   // 腳底碰撞框（pos 是腳底中心）

protected:
    virtual void think(double dt) = 0;
    // 撞牆時呼叫；預設是找一個能走的新方向
    virtual void onBlocked();

    // 往 direction 走 speed × dt；整步能站才移動。回傳 true = 被擋住（沒有移動）
    bool moveStep(double dt);
    // 試 12 個隨機方向（前方 24 px 與 90 px 都能站才算），找到就改方向並回傳 true；都不行就反向、回傳 false
    bool chooseFreeDirection();
    void setRandomDirection();
    // 這個腳底位置能不能站：預設「沒被牆、地圖外、木牆擋住」；
    // 舍監覆寫成「還要在 npc_area 內」，走出範圍就和撞牆一樣換方向
    virtual bool canStandAt(const Vec2& feet) const;
    Rect feetRectAt(const Vec2& feet) const;

    CrownGame& game;
    Vec2 direction{1, 0};   // 單位向量
    double speed;

private:
    double feetW;
    double feetH;
};
