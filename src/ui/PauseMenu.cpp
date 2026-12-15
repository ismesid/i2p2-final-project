#include "ui/PauseMenu.h"

#include "core/AssetPaths.h"
#include "core/AudioManager.h"
#include "core/Game.h"
#include "core/InputManager.h"
#include "core/ResourceManager.h"
#include "ui/UiDraw.h"

#include <allegro5/allegro_primitives.h>

#include <cmath>

namespace {
const float PANEL_W = 520;
const float PANEL_X = (Game::SCREEN_W - PANEL_W) / 2;
const float ROW_H = 64;
const float FIRST_ROW_OFFSET = 110;   // 標題下面第一列的位置
const float BOTTOM_PADDING = 30;
}  // namespace

PauseMenu::PauseMenu(const std::string& exitLabel) : exitText(exitLabel) {}

void PauseMenu::open() { selected = 0; }   // 第 0 項一定是「繼續」

void PauseMenu::setHasControls(bool hasControls) {
    if (hasControls) {
        items = {RESUME, RESTART, CONTROLS, BGM, SFX, EXIT};
    } else {
        items = {RESUME, RESTART, BGM, SFX, EXIT};
    }
    selected = 0;
}

int PauseMenu::itemCount() const { return static_cast<int>(items.size()); }

float PauseMenu::panelHeight() const { return FIRST_ROW_OFFSET + itemCount() * ROW_H + BOTTOM_PADDING - 10; }
float PauseMenu::panelY() const { return (Game::SCREEN_H - panelHeight()) / 2; }

Rect PauseMenu::itemRect(int index) const {
    return Rect(PANEL_X + 40, panelY() + FIRST_ROW_OFFSET + index * ROW_H, PANEL_W - 80, ROW_H - 10);
}

void PauseMenu::changeVolume(Item item, int step, AudioManager& audio) {
    // 以 10% 為一格，四捨五入避免小數誤差
    if (item == BGM) {
        double v = std::round(audio.bgmVolume() * 10 + step) / 10.0;
        audio.setBgmVolume(v);
    } else if (item == SFX) {
        double v = std::round(audio.sfxVolume() * 10 + step) / 10.0;
        audio.setSfxVolume(v);
        audio.playSfx(AssetPaths::SFX_SELECT);   // 讓玩家聽到新的音效音量
    }
}

PauseMenu::Result PauseMenu::update(const InputManager& input, AudioManager& audio) {
    const int count = itemCount();
    if (input.menuUp()) selected = (selected + count - 1) % count;
    if (input.menuDown()) selected = (selected + 1) % count;
    if (input.menuLeft()) changeVolume(items[selected], -1, audio);
    if (input.menuRight()) changeVolume(items[selected], 1, audio);

    // 滑鼠
    int hovered = -1;
    for (int i = 0; i < count; i++) {
        if (itemRect(i).contains(input.mouseX(), input.mouseY())) hovered = i;
    }
    if (input.mouseMoved() && hovered >= 0) selected = hovered;
    if (input.mouseClicked() && hovered >= 0) {
        selected = hovered;
        if (items[hovered] == BGM || items[hovered] == SFX) {
            // 點左半邊減少、右半邊增加
            Rect r = itemRect(hovered);
            changeVolume(items[hovered], input.mouseX() < r.center().x ? -1 : 1, audio);
            return Result::None;
        }
    }

    bool confirm = input.menuConfirm() || (input.mouseClicked() && hovered >= 0);
    if (!confirm) return Result::None;
    audio.playSfx(AssetPaths::SFX_CLICK);
    switch (items[selected]) {
    case RESUME: return Result::Resume;
    case RESTART: return Result::Restart;
    case CONTROLS: return Result::Controls;
    case EXIT: return Result::Exit;
    default: return Result::None;   // 音量列按確認不做事
    }
}

void PauseMenu::draw(ResourceManager& resources, const AudioManager& audio) const {
    // 全畫面半透明黑色遮罩 + 中間面板
    al_draw_filled_rectangle(0, 0, Game::SCREEN_W, Game::SCREEN_H, al_premul_rgba(0, 0, 0, 128));
    const float panelTop = panelY();
    UiDraw::panel(PANEL_X, panelTop, PANEL_W, panelHeight(), al_premul_rgba(40, 28, 24, 235), al_map_rgb(230, 190, 120));

    ALLEGRO_FONT* titleFont = resources.font(AssetPaths::FONT_NUMBER, 36);
    ALLEGRO_FONT* font = resources.font(AssetPaths::FONT_NUMBER, 24);
    ALLEGRO_COLOR white = al_map_rgb(255, 245, 225);
    ALLEGRO_COLOR gold = al_map_rgb(255, 210, 90);
    ALLEGRO_COLOR dark = al_map_rgb(30, 15, 10);

    UiDraw::outlinedText(titleFont, gold, dark, Game::SCREEN_W / 2.0f, panelTop + 30, ALLEGRO_ALIGN_CENTRE, "Paused");

    for (int i = 0; i < itemCount(); i++) {
        Item item = items[i];
        Rect r = itemRect(i);
        bool isSel = (i == selected);
        if (isSel) {
            al_draw_filled_rounded_rectangle(r.x, r.y, r.right(), r.bottom(), 8, 8, al_premul_rgba(255, 220, 140, 60));
            al_draw_rounded_rectangle(r.x, r.y, r.right(), r.bottom(), 8, 8, gold, 2);
        }
        ALLEGRO_COLOR c = isSel ? gold : white;
        float textY = r.y + r.h / 2 - al_get_font_line_height(font) / 2.0f;

        std::string label;
        switch (item) {
        case RESUME: label = "Resume"; break;
        case RESTART: label = "Restart"; break;
        case CONTROLS: label = "Controls"; break;
        case BGM: label = "Music Volume"; break;
        case SFX: label = "Sound Volume"; break;
        default: label = exitText; break;
        }

        if (item == BGM || item == SFX) {
            // 音量列：左邊文字、右邊「◀ 70% ▶」（三角形用畫的，字型不一定有符號）
            double vol = (item == BGM) ? audio.bgmVolume() : audio.sfxVolume();
            UiDraw::outlinedText(font, c, dark, r.x + 20, textY, ALLEGRO_ALIGN_LEFT, label);
            std::string percent = std::to_string(static_cast<int>(std::round(vol * 100))) + "%";
            float cx = r.right() - 100;
            float cy = r.y + r.h / 2;
            UiDraw::outlinedText(font, c, dark, cx, textY, ALLEGRO_ALIGN_CENTRE, percent);
            al_draw_filled_triangle(cx - 70, cy, cx - 56, cy - 10, cx - 56, cy + 10, c);
            al_draw_filled_triangle(cx + 70, cy, cx + 56, cy - 10, cx + 56, cy + 10, c);
        } else {
            UiDraw::outlinedText(font, c, dark, r.center().x, textY, ALLEGRO_ALIGN_CENTRE, label);
        }
    }
}
