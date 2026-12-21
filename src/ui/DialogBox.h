#pragma once

#include "ui/TypewriterText.h"

#include <allegro5/allegro.h>
#include <allegro5/allegro_font.h>

#include <string>

// 立繪放在對話框的哪一邊
enum class PortraitSide { None, Left, Right };

// 劇情對話框（計畫 012）：底板、名牌、打字機字幕、打完後閃爍的 ▼
// 立繪由 StoryScene 畫（立繪有動畫，屬於角色），對話框只告訴它「立繪要畫在哪裡」。
//
// 版面（1280×720）：
//   對話框底板 x 30–1250、y 530–705
//   立繪 240×240，底邊貼齊對話框底邊，往上超出對話框（視覺小說常見做法）
//     左：x 40–280；右：x 1000–1240
//   文字區：有左立繪 → x 300 起；有右立繪 → 到 x 980 為止；沒有立繪 → 左右各留 80
//   名牌：文字區左上方，y 492–532
//   右下角 ▼：整句打完才出現，0.5 秒閃一次（用三角形畫，不靠字型）
class DialogBox {
public:
    static constexpr float BOX_X = 30;
    static constexpr float BOX_Y = 530;
    static constexpr float BOX_W = 1220;
    static constexpr float BOX_H = 175;
    static constexpr float PORTRAIT_SIZE = 240;

    // 換一句新的對話
    // name 空字串 = 不畫名牌；narration = 旁白（淡金色、置中、沒有名牌與立繪）
    void setLine(ALLEGRO_FONT* textFont, const std::string& name, const std::string& text, PortraitSide side,
                 bool narration, double charsPerSecond);

    int update(double dt);                     // 回傳這一幀新出現幾個字
    void showAll();
    bool isDone() const;
    const TypewriterText& text() const;

    // 立繪的左上角（StoryScene 依此畫立繪）；side 為 None 時回傳 false
    bool portraitTopLeft(float& x, float& y) const;

    // 分兩次畫，讓立繪夾在中間：底板 → （StoryScene 畫立繪）→ 名牌與文字
    void drawBox() const;
    void drawText(ALLEGRO_FONT* nameFont) const;

private:
    float textLeft() const;
    float textRight() const;

    TypewriterText typewriter;
    ALLEGRO_FONT* font = nullptr;
    std::string speakerName;
    PortraitSide portraitSide = PortraitSide::None;
    bool isNarration = false;
    double arrowTimer = 0;     // ▼ 閃爍用
};
