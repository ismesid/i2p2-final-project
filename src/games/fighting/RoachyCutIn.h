#pragma once

#include "games/fighting/UltimateCutIn.h"

// Roachy 大招《誰開燈的！》（計畫 011）
// 起手：偷偷蹲低 → 燈一亮（一束燈光罩住）嚇到舉手投降 → 燈滅，黑暗中只剩橘色眼睛、張翅準備撲
// 滿版：全黑中一對橘眼逼近 → 燈亮，特寫猛然彈出（140% → 105% → 115%）→ 歪斜的「誰開燈的！」→ 速度線拉回戰場
class RoachyCutIn : public UltimateCutIn {
public:
    RoachyCutIn(ResourceManager& res, bool flip);

protected:
    double windupTime() const override;
    double sceneTime() const override;
    double holdAt() const override { return 0.4; }
    void drawWindupFx(double t, const Vec2& feet, int facing) override;
    void drawScene(double t) override;
};
