#pragma once

#include "games/fighting/UltimateCutIn.h"

// Mystery 大招《這題會考嗎？》（計畫 011）
// 起手：低頭捏住紅領帶 → 猛然拉正（白光一閃）→ 放手、歪頭，頭頂冒出越來越大的黃色「？」
// 滿版：壓成深紫黑 → 巨大黃色問號浮現 → 特寫從左滑入、拳頭逼近 → 問號變成驚嘆號 → 「會！」→ 黃黑閃一次硬切回戰場
class MysteryCutIn : public UltimateCutIn {
public:
    MysteryCutIn(ResourceManager& res, bool flip);

protected:
    double windupTime() const override;
    double sceneTime() const override;
    double holdAt() const override { return 0.56; }
    void drawWindupFx(double t, const Vec2& feet, int facing) override;
    void drawScene(double t) override;
};
