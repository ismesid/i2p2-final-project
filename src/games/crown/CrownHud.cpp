#include "games/crown/CrownHud.h"

#include "core/AssetPaths.h"
#include "core/Game.h"
#include "core/ResourceManager.h"
#include "games/crown/CrownConfig.h"
#include "games/crown/CrownPlayer.h"
#include "ui/UiDraw.h"

#include <allegro5/allegro_primitives.h>

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace {
// 玩家面板的版面（螢幕座標）
constexpr float PANEL_MARGIN = 10;
constexpr float PANEL_Y = 8;
constexpr float PANEL_W = 330;
constexpr float PANEL_H = 76;
constexpr float PORTRAIT_SIZE = 58;
constexpr float BAR_W = 200;
constexpr float BAR_H = 20;
constexpr float CLOCK_W = 112;
constexpr float CLOCK_H = 38;
constexpr double SHELL_BLINK_PERIOD = 0.6;   // 持殼小圖示每 0.6 秒閃一次
constexpr float SKILL_ICON_SIZE = 52;
constexpr float SKILL_ICON_GAP = 10;
constexpr float SKILL_ICON_Y = PANEL_Y + PANEL_H + 8;
constexpr float STATUS_ICON_SIZE = 36;
constexpr float STATUS_ICON_GAP = 6;
constexpr float STATUS_ICON_Y = SKILL_ICON_Y + SKILL_ICON_SIZE + 10;
constexpr float LAYER_H = 260;                // 面板、技能、狀態圖示都在畫面最上面 260 px 內
constexpr float SEE_THROUGH_ALPHA = 0.35f;     // 角色在面板底下時，面板只剩 35% 不透明
constexpr float COUNTDOWN_Y_RATIO = 0.3f;     // 倒數大字放在畫面上方約 1/3，不蓋住開局中央的殼

ALLEGRO_COLOR playerColor(int playerIndex) {
    return playerIndex == 1 ? al_map_rgb(90, 160, 255) : al_map_rgb(255, 95, 95);
}
}  // namespace

CrownHud::CrownHud(ResourceManager& resources) : resources(resources), skillIcon(SKILL_ICON_SIZE) {}

CrownHud::~CrownHud() {
    if (layer) al_destroy_bitmap(layer);
}

Rect CrownHud::panelArea(int playerIndex) {
    const float x = (playerIndex == 1) ? PANEL_MARGIN : Game::SCREEN_W - PANEL_MARGIN - PANEL_W;
    return Rect(x, 0, PANEL_W, SKILL_ICON_Y + SKILL_ICON_SIZE);
}

void CrownHud::update(double dt) {
    for (std::vector<Flash>& list : flashes) {
        for (Flash& flash : list) flash.remaining -= dt;
        list.erase(std::remove_if(list.begin(), list.end(), [](const Flash& f) { return f.remaining <= 0; }),
                   list.end());
    }
}

void CrownHud::flashIcon(int playerIndex, const char* iconPath) {
    flashes[playerIndex - 1].push_back(Flash{iconPath, CrownConfig::HUD_FLASH_SECONDS});
}

void CrownHud::drawPlayerPanels(std::array<CrownPlayer, 2>& players, double elapsed, const std::array<bool, 2>& see) {
    // 1. 先畫到透明的 layer 上（換畫布前記下原本的畫布，畫完換回去；每張畫布有自己的 transform，不會互相影響）
    if (!layer) layer = al_create_bitmap(Game::SCREEN_W, static_cast<int>(LAYER_H));
    ALLEGRO_BITMAP* screen = al_get_target_bitmap();
    if (layer) {
        al_set_target_bitmap(layer);
        al_clear_to_color(al_map_rgba(0, 0, 0, 0));
    }

    const float p1X = PANEL_MARGIN;
    const float p2X = Game::SCREEN_W - PANEL_MARGIN - PANEL_W;
    drawPanel(players[0], p1X, elapsed);
    drawPanel(players[1], p2X, elapsed);
    // 技能圖示：P1 靠左、P2 靠右（各自貼齊自己面板的外側）
    drawSkillIcons(players[0], p1X);
    drawSkillIcons(players[1], p2X + PANEL_W - (SKILL_ICON_SIZE * 2 + SKILL_ICON_GAP));
    // 狀態圖示列在技能圖示下面：P1 從左往右排、P2 從右往左排
    drawStatusIcons(players[0], p1X, true);
    drawStatusIcons(players[1], p2X + PANEL_W - STATUS_ICON_SIZE, false);

    // 2. 左右兩半各自用自己的透明度貼回畫面
    if (!layer) return;   // 建立失敗：上面已經直接畫在畫面上了
    al_set_target_bitmap(screen);
    const float half = Game::SCREEN_W / 2.0f;
    for (int side = 0; side < 2; ++side) {
        const float a = see[side] ? SEE_THROUGH_ALPHA : 1.0f;
        al_draw_tinted_bitmap_region(layer, al_map_rgba_f(a, a, a, a), side * half, 0, half, LAYER_H, side * half, 0, 0);
    }
}

void CrownHud::drawStatusIcons(const CrownPlayer& player, float x, bool growRight) {
    // 依序列出身上的狀態（剩餘秒數 > 0 才顯示）
    struct Status {
        const char* icon;
        double seconds;
    };
    const Status statuses[] = {
        {AssetPaths::ICON_DIZZY, player.stunRemaining()},
        {CrownConfig::BOOST_ICON, player.effectRemaining(StatusType::SpeedUp)},
        {CrownConfig::ICON_SLOW, player.effectRemaining(StatusType::SlowDown)},
        {CrownConfig::ICON_BLIND, player.effectRemaining(StatusType::Blind)},
        {CrownConfig::BOB_ICON, player.effectRemaining(StatusType::Invisible)},
    };
    const float step = (STATUS_ICON_SIZE + STATUS_ICON_GAP) * (growRight ? 1 : -1);
    for (const Status& status : statuses) {
        if (status.seconds <= 0) continue;
        drawStatusIcon(status.icon, x, status.seconds, true);
        x += step;
    }
    // +5 秒、瞬移：一次性的效果，只閃 1.5 秒、不顯示秒數
    for (const Flash& flash : flashes[player.playerIndex() - 1]) {
        drawStatusIcon(flash.iconPath, x, flash.remaining, false);
        x += step;
    }
}

void CrownHud::drawStatusIcon(const char* iconPath, float x, double seconds, bool showSeconds) {
    const float s = STATUS_ICON_SIZE;
    UiDraw::panel(x, STATUS_ICON_Y, s, s, al_premul_rgba(20, 16, 24, 200), al_map_rgb(200, 190, 175));
    UiDraw::fitImage(resources.bitmap(iconPath), x + s / 2, STATUS_ICON_Y + s / 2, s - 6, s - 6,
                     al_map_rgb(255, 255, 255));
    if (!showSeconds) return;
    // 剩餘秒數（一位小數）寫在圖示正下方
    char text[16];
    std::snprintf(text, sizeof(text), "%.1f", seconds);
    ALLEGRO_FONT* font = resources.font(AssetPaths::FONT_NUMBER, 16);
    UiDraw::outlinedText(font, al_map_rgb(255, 255, 255), al_map_rgb(15, 10, 20), x + s / 2,
                         STATUS_ICON_Y + s + 1, ALLEGRO_ALIGN_CENTRE, text, 2);
}

void CrownHud::drawSkillIcons(CrownPlayer& player, float x) {
    // 按鍵提示：P1 F／G、P2 ,／.
    const bool isP1 = player.playerIndex() == 1;
    const char* keys[2] = {isP1 ? "F" : ",", isP1 ? "G" : "."};
    const int slots[2] = {CrownPlayer::BOOST_SLOT, CrownPlayer::ULT_SLOT};
    ALLEGRO_FONT* font = resources.font(AssetPaths::FONT_NUMBER, 16);
    for (int i = 0; i < 2; ++i) {
        Skill* skill = player.skill(slots[i]);
        if (!skill) continue;
        const float iconX = x + i * (SKILL_ICON_SIZE + SKILL_ICON_GAP);
        skillIcon.draw(resources.bitmap(skill->iconPath()), iconX, SKILL_ICON_Y, skill->cooldownRatio(),
                       skill->cooldownRemaining(), skill->isActive(), keys[i], font);
    }
}

void CrownHud::drawPanel(const CrownPlayer& player, float x, double elapsed) {
    const int index = player.playerIndex();
    const ALLEGRO_COLOR color = playerColor(index);
    UiDraw::panel(x, PANEL_Y, PANEL_W, PANEL_H, al_premul_rgba(20, 16, 24, 200), color);

    // 頭像：走路朝下第 0 格的上半部（只取頭和肩膀）
    const CharacterInfo& info = CharacterInfo::get(player.characterId());
    ALLEGRO_BITMAP* frame = resources.bitmap(info.framePath("walk", "down", 0));
    const float frameW = al_get_bitmap_width(frame);
    const float halfH = al_get_bitmap_height(frame) / 2.0f;
    const float scale = std::min(PORTRAIT_SIZE / frameW, PORTRAIT_SIZE / halfH);
    const float portraitX = x + 10 + (PORTRAIT_SIZE - frameW * scale) / 2;
    const float portraitY = PANEL_Y + (PANEL_H - halfH * scale) / 2;
    al_draw_scaled_bitmap(frame, 0, 0, frameW, halfH, portraitX, portraitY, frameW * scale, halfH * scale, 0);

    // 名字：「P1 Student 學生」
    const float textX = x + 20 + PORTRAIT_SIZE;
    ALLEGRO_FONT* nameFont = resources.font(AssetPaths::FONT_CHINESE, 20);
    char name[64];
    std::snprintf(name, sizeof(name), "P%d %s", index, info.displayName().c_str());
    UiDraw::outlinedText(nameFont, color, al_map_rgb(15, 10, 20), textX, PANEL_Y + 8, 0, name, 2);

    // 持有秒數條：滿 30 秒就是整條
    const double held = std::min(player.holdTime(), CrownConfig::WIN_HOLD_SECONDS);
    const float barY = PANEL_Y + 42;
    const float fill = static_cast<float>(held / CrownConfig::WIN_HOLD_SECONDS) * BAR_W;
    al_draw_filled_rectangle(textX, barY, textX + BAR_W, barY + BAR_H, al_map_rgb(45, 40, 50));
    al_draw_filled_rectangle(textX, barY, textX + fill, barY + BAR_H, color);
    al_draw_rectangle(textX, barY, textX + BAR_W, barY + BAR_H, al_map_rgb(235, 225, 210), 2);
    char seconds[32];
    std::snprintf(seconds, sizeof(seconds), "%.1f / %.1f", held, CrownConfig::WIN_HOLD_SECONDS);
    ALLEGRO_FONT* numberFont = resources.font(AssetPaths::FONT_NUMBER, 16);
    UiDraw::outlinedText(numberFont, al_map_rgb(255, 255, 255), al_map_rgb(15, 10, 20),
                         textX + BAR_W / 2, barY + 1, ALLEGRO_ALIGN_CENTRE, seconds, 2);

    // 持殼中：秒數條右邊閃一個小蝸牛殼
    if (player.isHoldingShell() && std::fmod(elapsed, SHELL_BLINK_PERIOD) < SHELL_BLINK_PERIOD * 0.65) {
        ALLEGRO_BITMAP* shell = resources.bitmap(CrownConfig::SHELL_IMAGE);
        UiDraw::fitImage(shell, textX + BAR_W + 26, barY + BAR_H / 2, 38, 32, al_map_rgb(255, 255, 255));
    }
}

void CrownHud::drawClock(double elapsed) {
    const float x = (Game::SCREEN_W - CLOCK_W) / 2;
    UiDraw::panel(x, PANEL_Y, CLOCK_W, CLOCK_H, al_premul_rgba(20, 16, 24, 210), al_map_rgb(230, 190, 120));
    const int total = static_cast<int>(elapsed);
    char text[16];
    std::snprintf(text, sizeof(text), "%02d:%02d", total / 60, total % 60);
    ALLEGRO_FONT* font = resources.font(AssetPaths::FONT_NUMBER, 24);
    UiDraw::outlinedText(font, al_map_rgb(255, 215, 90), al_map_rgb(40, 20, 10), Game::SCREEN_W / 2.0f,
                         PANEL_Y + 6, ALLEGRO_ALIGN_CENTRE, text, 2);
}

void CrownHud::drawCountdown(double remaining) {
    // 剩 2.4 秒顯示「3」、剩 0.4 秒顯示「1」
    char text[8];
    std::snprintf(text, sizeof(text), "%d", static_cast<int>(std::ceil(remaining)));
    drawCenterText(text, 140, false);
}

void CrownHud::drawGoText() { drawCenterText("開始！", 96, true); }

void CrownHud::drawWinBanner(int winner) {
    // 橫跨整個畫面的半透明帶子，中間是大字
    const float top = Game::SCREEN_H / 2.0f - 70;
    al_draw_filled_rectangle(0, top, Game::SCREEN_W, top + 140, al_premul_rgba(20, 12, 8, 200));
    al_draw_line(0, top, Game::SCREEN_W, top, al_map_rgb(255, 215, 90), 4);
    al_draw_line(0, top + 140, Game::SCREEN_W, top + 140, al_map_rgb(255, 215, 90), 4);
    char text[64];
    std::snprintf(text, sizeof(text), "P%d 搶到入住憑證！", winner);
    ALLEGRO_FONT* font = resources.font(AssetPaths::FONT_CHINESE, 64);
    UiDraw::outlinedText(font, playerColor(winner), al_map_rgb(20, 10, 0), Game::SCREEN_W / 2.0f,
                         Game::SCREEN_H / 2.0f - 36, ALLEGRO_ALIGN_CENTRE, text, 4);
}

void CrownHud::drawCenterText(const char* text, int fontSize, bool chinese) {
    ALLEGRO_FONT* font = resources.font(chinese ? AssetPaths::FONT_CHINESE : AssetPaths::FONT_NUMBER, fontSize);
    const float y = Game::SCREEN_H * COUNTDOWN_Y_RATIO - al_get_font_line_height(font) / 2.0f;
    UiDraw::outlinedText(font, al_map_rgb(255, 230, 120), al_map_rgb(40, 20, 10), Game::SCREEN_W / 2.0f, y,
                         ALLEGRO_ALIGN_CENTRE, text, 5);
}
