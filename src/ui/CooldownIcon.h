#pragma once

#include <allegro5/allegro.h>
#include <allegro5/allegro_font.h>

#include <string>

// 技能冷卻圖示（共用 UI 元件：搶蝸牛殼 HUD 使用，對打 HUD 也可以用）
//   - 方形底框 + 技能圖
//   - 冷卻中：從 12 點鐘方向順時針蓋一塊暗色扇形，剩越多扇形越大，中間顯示剩餘秒數
//   - 使用中（isActive）：外圈加亮框
//   - 右下角標按鍵（例如 F、G、, 、.）
class CooldownIcon {
public:
    explicit CooldownIcon(float size);

    // (x, y) 是左上角；cooldownRatio：0 = 可用、1 = 剛開始冷卻
    void draw(ALLEGRO_BITMAP* icon, float x, float y, double cooldownRatio, double remainingSeconds,
              bool isActive, const std::string& keyLabel, ALLEGRO_FONT* font) const;

    float size() const;

private:
    float iconSize;
};
