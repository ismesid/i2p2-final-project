#include "ui/DialogBox.h"

#include "core/Game.h"
#include "ui/UiDraw.h"

#include <allegro5/allegro_primitives.h>

#include <algorithm>
#include <cmath>

namespace {
// 版面數字（和 DialogBox.h 的註解一致）
constexpr float TEXT_MARGIN = 80;         // 沒有立繪時，文字離螢幕左右邊緣的距離
constexpr float TEXT_LEFT_WITH_PORTRAIT = 300;   // 左立繪時，文字從這裡開始
constexpr float TEXT_RIGHT_WITH_PORTRAIT = 980;  // 右立繪時，文字到這裡為止
constexpr float TEXT_TOP_PAD = 30;        // 文字離底板上緣的距離
constexpr float LINE_GAP = 10;            // 行與行之間多留的空隙
constexpr float NAME_PLATE_Y = 492;       // 名牌上緣
constexpr float NAME_PLATE_H = 40;
}  // namespace

void DialogBox::setLine(ALLEGRO_FONT* textFont, const std::string& name, const std::string& text,
                        PortraitSide side, bool narration, double charsPerSecond) {
    font = textFont;
    isNarration = narration;
    speakerName = narration ? "" : name;               // 旁白沒有名牌
    portraitSide = narration ? PortraitSide::None : side;  // 旁白沒有立繪
    arrowTimer = 0;

    // 文字區寬度要預留一個全形字：標點不能在行首，會被擠回上一行，多出來的寬度就用這個空隙吸收
    float spare = (font != nullptr) ? static_cast<float>(al_get_text_width(font, "字")) : 0;
    typewriter.start(font, text, textRight() - textLeft() - spare, charsPerSecond);
}

int DialogBox::update(double dt) {
    int newChars = typewriter.update(dt);
    if (typewriter.isDone()) arrowTimer += dt;  // 整句打完才開始算 ▼ 的閃爍
    return newChars;
}

void DialogBox::showAll() { typewriter.showAll(); }

bool DialogBox::isDone() const { return typewriter.isDone(); }

const TypewriterText& DialogBox::text() const { return typewriter; }

bool DialogBox::portraitTopLeft(float& x, float& y) const {
    if (portraitSide == PortraitSide::None) return false;
    y = BOX_Y + BOX_H - PORTRAIT_SIZE;  // 立繪底邊貼齊對話框底邊
    x = (portraitSide == PortraitSide::Left) ? 40.0f : 1000.0f;
    return true;
}

float DialogBox::textLeft() const {
    return (portraitSide == PortraitSide::Left) ? TEXT_LEFT_WITH_PORTRAIT : TEXT_MARGIN;
}

float DialogBox::textRight() const {
    return (portraitSide == PortraitSide::Right) ? TEXT_RIGHT_WITH_PORTRAIT : Game::SCREEN_W - TEXT_MARGIN;
}

void DialogBox::drawBox() const {
    ALLEGRO_COLOR gold = al_map_rgb(226, 184, 108);
    UiDraw::panel(BOX_X, BOX_Y, BOX_W, BOX_H, al_premul_rgba(20, 16, 28, 225), gold);
    // 內側再畫一圈很淡的細線，讓邊框有層次
    al_draw_rounded_rectangle(BOX_X + 7, BOX_Y + 7, BOX_X + BOX_W - 7, BOX_Y + BOX_H - 7, 8, 8,
                              al_premul_rgba(226, 184, 108, 90), 1);
}

void DialogBox::drawText(ALLEGRO_FONT* nameFont) const {
    if (font == nullptr) return;
    float left = textLeft();
    float right = textRight();
    float lineHeight = static_cast<float>(al_get_font_line_height(font)) + LINE_GAP;
    // 底板最多剛好放 3 行；萬一台詞超過 3 行，就把行距縮小，字才不會掉出底板
    float maxTextHeight = BOX_H - TEXT_TOP_PAD - 10;
    int lineCount = std::max(1, typewriter.lineCount());
    if (lineHeight * lineCount > maxTextHeight) lineHeight = maxTextHeight / lineCount;

    // 名牌：文字區左上方的小面板（旁白、或沒給名字就不畫）
    if (!isNarration && !speakerName.empty() && nameFont != nullptr) {
        float plateW = std::max(120.0f, static_cast<float>(al_get_text_width(nameFont, speakerName.c_str())) + 40);
        float plateX = left - 10;
        UiDraw::panel(plateX, NAME_PLATE_Y, plateW, NAME_PLATE_H, al_premul_rgba(70, 44, 26, 240),
                      al_map_rgb(226, 184, 108));
        float nameY = NAME_PLATE_Y + (NAME_PLATE_H - al_get_font_line_height(nameFont)) / 2.0f;
        UiDraw::outlinedText(nameFont, al_map_rgb(255, 255, 255), al_map_rgb(40, 24, 14), plateX + plateW / 2, nameY,
                             ALLEGRO_ALIGN_CENTRE, speakerName, 2);
    }

    // 字幕：旁白＝淡金色、整段（以最寬那一行計算）置中、上下也置中；台詞＝暖白色、靠左
    ALLEGRO_COLOR color;
    float textX = left;
    float textY = BOX_Y + TEXT_TOP_PAD;
    if (isNarration) {
        color = al_map_rgb(255, 226, 150);
        textX = (left + right) / 2 - typewriter.widestLineWidth() / 2;
        textY = BOX_Y + (BOX_H - lineHeight * lineCount) / 2;
    } else {
        color = al_map_rgb(255, 246, 232);
    }
    typewriter.draw(textX + 2, textY + 2, al_premul_rgba(0, 0, 0, 170), lineHeight);  // 先畫一層陰影，字比較清楚
    typewriter.draw(textX, textY, color, lineHeight);

    // 整句打完：右下角閃爍的 ▼（0.5 秒亮、0.5 秒暗；用三角形畫，不靠字型）
    if (typewriter.isDone() && !typewriter.isEmpty() && std::fmod(arrowTimer, 1.0) < 0.5) {
        float cx = right + 8;
        float cy = BOX_Y + BOX_H - 28;
        al_draw_filled_triangle(cx - 11, cy - 7, cx + 11, cy - 7, cx, cy + 8, al_map_rgb(255, 226, 150));
    }
}
