#pragma once

#include "games/fighting/UltimateCutIn.h"

// Student 大招《證明從略》（計畫 011）
// 起手：攤開原文書 → 臉埋進書裡（頭上冒「…」「???」）→ 猛然闔書噴出紙片
// 滿版：一大張書頁翻過蓋滿畫面 → 特寫推近 → 「證明從略」砸下＋紅色底線 → 暗紅書封掃過切回戰場
class StudentCutIn : public UltimateCutIn {
public:
    StudentCutIn(ResourceManager& res, bool flip);

protected:
    double windupTime() const override;
    double sceneTime() const override;
    double holdAt() const override { return 0.45; }
    void drawWindupFx(double t, const Vec2& feet, int facing) override;
    void drawScene(double t) override;

private:
    void drawPaper(float rightEdge) const;   // 書頁：從畫面左邊鋪到 rightEdge（翻轉時從右邊鋪）
};
