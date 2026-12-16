#pragma once

#include "games/fighting/UltimateCutIn.h"

// Bob 大招《限用 2B》（計畫 011）
// 起手：瞇眼檢查短鉛筆（頭上「HB ×」）→ 嫌棄丟掉（小鉛筆轉著飛走）→ 捧出超長藍鉛筆（「2B ✓」、筆尖閃光）
// 滿版：背景轉深紫藍、遠方夕陽 → 一條淺藍細線劃過 → 側臉特寫浮現 → 筆尖四芒星 → 「限用 2B」＋答案卡（B 被塗滿）
//      → 白色筆跡橫切畫面，上下兩半分開，露出戰場
class BobCutIn : public UltimateCutIn {
public:
    BobCutIn(ResourceManager& res, bool flip);

protected:
    double windupTime() const override;
    double sceneTime() const override;
    double holdAt() const override { return 0.40; }
    void drawWindupFx(double t, const Vec2& feet, int facing) override;
    void drawScene(double t) override;

private:
    void drawContent(double t);   // 分開之前的整個畫面（分開時上下兩半各畫一次）
};
