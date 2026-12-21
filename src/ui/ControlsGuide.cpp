#include "ui/ControlsGuide.h"

#include "core/AssetPaths.h"
#include "core/Game.h"
#include "core/ResourceManager.h"
#include "ui/UiDraw.h"

#include <allegro5/allegro_primitives.h>

namespace {
// 版面（1280×720）
const float PANEL_X = 70;
const float PANEL_Y = 30;
const float PANEL_W = Game::SCREEN_W - 140;
const float PANEL_H = Game::SCREEN_H - 60;
const float COLUMN_Y = 145;
const float COLUMN_W = 530;
const float COLUMN_H = 455;
const float SHORT_COLUMN_H = 285;
const float READY_Y = 612;    // READY 徽章放在欄位下方，不會壓到按鍵列
const float KEY = 36;          // 鍵帽邊長
const float KEY_GAP = 6;
const float ROW_H = 50;        // 一般列高
const float PAD_ROW_H = 92;    // 倒 T 形方向鍵那列比較高
const float NAME_OFFSET = 150; // 動作名稱離欄位左緣多遠
const float TEXT_OFFSET = 245; // 效果文字離欄位左緣多遠

ALLEGRO_COLOR playerColor(int playerIndex) {
    return playerIndex == 0 ? al_map_rgb(110, 175, 255) : al_map_rgb(255, 120, 110);
}
}  // namespace

void ControlsGuide::open(const ControlsSheet& newSheet, CharacterId p1, CharacterId p2, Mode mode) {
    sheet = newSheet;
    chars[0] = p1;
    chars[1] = p2;
    currentMode = mode;
    opened = true;
    ready[0] = ready[1] = false;
    closeTimer = -1;
}

bool ControlsGuide::isOpen() const { return opened; }
ControlsGuide::Mode ControlsGuide::mode() const { return currentMode; }

void ControlsGuide::update(const InputManager& input, double dt) {
    if (!opened) return;

    if (currentMode == Mode::View) {
        // 查看模式：任一確認鍵、滑鼠左鍵或 ESC 關閉
        if (input.menuConfirm() || input.mouseClicked() || input.backPressed()) opened = false;
        return;
    }

    // Ready 模式：兩人都準備好後倒數一下才關閉，這段時間鎖定，不能再取消
    if (closeTimer >= 0) {
        closeTimer -= dt;
        if (closeTimer < 0) opened = false;
        return;
    }

    bool p1Pressed = input.wasPressed(1, Action::Action1);
    bool p2Pressed = input.wasPressed(2, Action::Action1);
    if (p1Pressed) ready[0] = !ready[0];
    if (p2Pressed) ready[1] = !ready[1];
    // menuConfirm() 也包含 Enter／空白鍵：不是 F、也不是 , 的確認鍵 → 兩人一起準備（一個人測試時方便）
    if (input.menuConfirm() && !p1Pressed && !p2Pressed) ready[0] = ready[1] = true;

    if (ready[0] && ready[1]) closeTimer = CLOSE_DELAY;
}

// ───────────────────────── 繪圖 ─────────────────────────

void ControlsGuide::draw(ResourceManager& resources) const {
    if (!opened) return;

    ALLEGRO_FONT* titleFont = resources.font(AssetPaths::FONT_CHINESE, 40);
    ALLEGRO_FONT* goalFont = resources.font(AssetPaths::FONT_CHINESE, 22);
    ALLEGRO_FONT* hintFont = resources.font(AssetPaths::FONT_CHINESE, 18);
    ALLEGRO_COLOR gold = al_map_rgb(255, 210, 90);
    ALLEGRO_COLOR white = al_map_rgb(255, 245, 225);
    ALLEGRO_COLOR dark = al_map_rgb(30, 15, 10);
    const float cx = Game::SCREEN_W / 2.0f;

    // 遊戲畫面還看得到 → 有「彈出視窗」的感覺（顏色和暫停選單一致）
    al_draw_filled_rectangle(0, 0, Game::SCREEN_W, Game::SCREEN_H, al_premul_rgba(0, 0, 0, 150));
    UiDraw::panel(PANEL_X, PANEL_Y, PANEL_W, PANEL_H, al_premul_rgba(40, 28, 24, 250), al_map_rgb(230, 190, 120));

    UiDraw::outlinedText(titleFont, gold, dark, cx, PANEL_Y + 14, ALLEGRO_ALIGN_CENTRE, sheet.title, 3);
    UiDraw::outlinedText(goalFont, white, dark, cx, PANEL_Y + 72, ALLEGRO_ALIGN_CENTRE, sheet.goal);

    // 左欄 P1、右欄 P2（和兩人坐的位置、鍵盤左右半邊一致）
    const float gap = PANEL_W - 2 * COLUMN_W - 60;
    const float leftX = PANEL_X + 30;
    const float rightX = leftX + COLUMN_W + gap;
    drawColumn(resources, 0, leftX, COLUMN_Y, COLUMN_W);
    drawColumn(resources, 1, rightX, COLUMN_Y, COLUMN_W);
    if (sheet.drawRules) {
        const float top = COLUMN_Y + SHORT_COLUMN_H + 10;
        sheet.drawRules(resources, Rect(leftX, top, rightX + COLUMN_W - leftX, COLUMN_Y + COLUMN_H - top));
    }

    std::string hint = (currentMode == Mode::Ready) ? "Enter：兩人一起準備　　ESC：暫停選單" : "按確認鍵或 ESC 返回";
    UiDraw::outlinedText(hintFont, al_map_rgb(200, 190, 170), dark, cx, PANEL_Y + PANEL_H - 26, ALLEGRO_ALIGN_CENTRE,
                         hint);
}

void ControlsGuide::drawColumn(ResourceManager& resources, int playerIndex, float x, float y, float w) const {
    ALLEGRO_FONT* bigFont = resources.font(AssetPaths::FONT_CHINESE, 32);
    ALLEGRO_FONT* nameFont = resources.font(AssetPaths::FONT_CHINESE, 22);
    ALLEGRO_FONT* textFont = resources.font(AssetPaths::FONT_CHINESE, 18);
    ALLEGRO_COLOR color = playerColor(playerIndex);
    ALLEGRO_COLOR white = al_map_rgb(255, 245, 225);
    ALLEGRO_COLOR gold = al_map_rgb(255, 210, 90);
    ALLEGRO_COLOR dark = al_map_rgb(30, 15, 10);
    const int player = playerIndex + 1;

    // 欄位底色：淡淡的玩家色
    ALLEGRO_COLOR tint = playerIndex == 0 ? al_premul_rgba(60, 110, 200, 45) : al_premul_rgba(200, 70, 60, 45);
    const float bottom = y + (sheet.drawRules ? SHORT_COLUMN_H : COLUMN_H);
    al_draw_filled_rounded_rectangle(x, y, x + w, bottom, 10, 10, tint);
    al_draw_rounded_rectangle(x, y, x + w, bottom, 10, 10, color, 2);

    // 標頭：頭像 + 「P1」+ 角色名稱
    const CharacterInfo& info = CharacterInfo::get(chars[playerIndex]);
    UiDraw::fitImage(resources.bitmap(info.portraitPath(false)), x + 46, y + 42, 64, 64, al_map_rgb(255, 255, 255));
    UiDraw::outlinedText(bigFont, color, dark, x + 92, y + 10, ALLEGRO_ALIGN_LEFT, "P" + std::to_string(player));
    UiDraw::outlinedText(nameFont, white, dark, x + 150, y + 18, ALLEGRO_ALIGN_LEFT, info.displayName());

    // 每一列：按鍵 → 動作名稱 → 效果
    const float textOffset = sheet.drawRules ? TEXT_OFFSET + 16 : TEXT_OFFSET;
    const float textW = w - textOffset - 12;
    const float lineH = al_get_font_line_height(textFont) + 2;
    float rowTop = y + 82;
    for (const ControlRow& row : sheet.rows[playerIndex]) {
        float h = (row.style == ControlRow::Style::Pad) ? PAD_ROW_H : ROW_H;
        float cy = rowTop + h / 2;
        drawKeys(resources, row, player, x + 16, cy);

        float nameY = cy - al_get_font_line_height(nameFont) / 2.0f;
        UiDraw::outlinedText(nameFont, gold, dark, x + NAME_OFFSET, nameY, ALLEGRO_ALIGN_LEFT, row.name);

        // 效果文字太長就在「，」後面斷成兩行（上下置中）
        // 不用 al_draw_multiline_text 自動換行：它只在空白處斷行，中文句子沒有空白
        std::string line1 = row.text;
        std::string line2;
        const std::string comma = "，";
        size_t cut = row.text.find(comma);
        if (al_get_text_width(textFont, row.text.c_str()) > textW && cut != std::string::npos) {
            line1 = row.text.substr(0, cut + comma.size());
            line2 = row.text.substr(cut + comma.size());
        }
        float textY = line2.empty() ? cy - lineH / 2 : cy - lineH;
        al_draw_text(textFont, white, x + textOffset, textY, ALLEGRO_ALIGN_LEFT, line1.c_str());
        if (!line2.empty()) al_draw_text(textFont, white, x + textOffset, textY + lineH, ALLEGRO_ALIGN_LEFT, line2.c_str());
        rowTop += h;
    }

    if (currentMode == Mode::Ready) drawReadyBadge(resources, playerIndex, x + w / 2, READY_Y);
}

void ControlsGuide::drawReadyBadge(ResourceManager& resources, int playerIndex, float cx, float y) const {
    ALLEGRO_FONT* font = resources.font(AssetPaths::FONT_CHINESE, 24);
    ALLEGRO_COLOR dark = al_map_rgb(30, 15, 10);

    if (ready[playerIndex]) {
        // 已準備：綠色徽章
        al_draw_filled_rounded_rectangle(cx - 90, y, cx + 90, y + 42, 10, 10, al_map_rgb(70, 170, 90));
        al_draw_rounded_rectangle(cx - 90, y, cx + 90, y + 42, 10, 10, al_map_rgb(200, 255, 200), 2);
        UiDraw::outlinedText(font, al_map_rgb(255, 255, 255), dark, cx, y + 21 - al_get_font_line_height(font) / 2.0f,
                             ALLEGRO_ALIGN_CENTRE, "READY!");
        return;
    }

    // 還沒準備：「[F] 準備」，鍵帽和文字一起置中
    const std::string text = "準備";
    float textW = al_get_text_width(font, text.c_str());
    float total = KEY + 12 + textW;
    float left = cx - total / 2;
    drawKeyCap(resources, InputManager::keyLabel(playerIndex + 1, Action::Action1), left, y + 2);
    UiDraw::outlinedText(font, al_map_rgb(230, 220, 200), dark, left + KEY + 12,
                         y + 20 - al_get_font_line_height(font) / 2.0f, ALLEGRO_ALIGN_LEFT, text);
}

void ControlsGuide::drawKeys(ResourceManager& resources, const ControlRow& row, int player, float x, float cy) {
    const float capY = cy - KEY / 2 - 2;   // 鍵帽底下有 4 px 陰影，往上挪一點看起來才置中

    if (row.style == ControlRow::Style::Pad && row.keys.size() == 4) {
        // 倒 T：上排中間一個，下排左、下、右
        drawKeyCap(resources, InputManager::keyLabel(player, row.keys[0]), x + KEY + 4, cy - KEY - 4);
        for (int i = 1; i < 4; ++i) {
            drawKeyCap(resources, InputManager::keyLabel(player, row.keys[i]), x + (i - 1) * (KEY + 4), cy + 2);
        }
        return;
    }

    float cursor = x;
    for (size_t i = 0; i < row.keys.size(); ++i) {
        if (i > 0 && row.style == ControlRow::Style::Combo) {
            ALLEGRO_FONT* font = resources.font(AssetPaths::FONT_CHINESE, 22);
            al_draw_text(font, al_map_rgb(255, 245, 225), cursor + 8, cy - al_get_font_line_height(font) / 2.0f,
                         ALLEGRO_ALIGN_CENTRE, "+");
            cursor += 16;
        }
        drawKeyCap(resources, InputManager::keyLabel(player, row.keys[i]), cursor, capY);
        cursor += KEY + KEY_GAP;
    }
}

void ControlsGuide::drawKeyCap(ResourceManager& resources, const std::string& label, float x, float y) {
    // 鍵帽：深色陰影 + 淺色鍵面，看起來像鍵盤上的按鍵
    al_draw_filled_rounded_rectangle(x, y + 4, x + KEY, y + KEY + 4, 6, 6, al_map_rgb(70, 66, 80));
    al_draw_filled_rounded_rectangle(x, y, x + KEY, y + KEY, 6, 6, al_map_rgb(238, 236, 242));
    al_draw_rounded_rectangle(x, y, x + KEY, y + KEY, 6, 6, al_map_rgb(120, 116, 132), 2);

    const float cx = x + KEY / 2;
    const float cy = y + KEY / 2;
    const float s = 8;
    ALLEGRO_COLOR ink = al_map_rgb(35, 30, 40);
    // 方向鍵畫三角形（字型不一定有箭頭字）
    if (label == "↑") {
        al_draw_filled_triangle(cx, cy - s, cx - s, cy + s * 0.7f, cx + s, cy + s * 0.7f, ink);
    } else if (label == "↓") {
        al_draw_filled_triangle(cx, cy + s, cx - s, cy - s * 0.7f, cx + s, cy - s * 0.7f, ink);
    } else if (label == "←") {
        al_draw_filled_triangle(cx - s, cy, cx + s * 0.7f, cy - s, cx + s * 0.7f, cy + s, ink);
    } else if (label == "→") {
        al_draw_filled_triangle(cx + s, cy, cx - s * 0.7f, cy - s, cx - s * 0.7f, cy + s, ink);
    } else {
        ALLEGRO_FONT* font = resources.font(AssetPaths::FONT_CHINESE, 22);
        al_draw_text(font, ink, cx, cy - al_get_font_line_height(font) / 2.0f, ALLEGRO_ALIGN_CENTRE, label.c_str());
    }
}
