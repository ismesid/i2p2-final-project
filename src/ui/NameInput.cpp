#include "ui/NameInput.h"

#include "core/AssetPaths.h"
#include "core/InputManager.h"
#include "core/ResourceManager.h"
#include "ui/UiDraw.h"

#include <allegro5/allegro_primitives.h>

void NameInput::open(const std::string& title) {
    heading = title;
    value.clear();
    elapsed = 0;
    active = true;
}

NameInput::Result NameInput::update(InputManager& input, double dt) {
    if (!active) return Result::None;
    // 避免跳過劇情或上一場的連按直接確認名字。
    elapsed += dt;
    if (elapsed <= LOCK_SECONDS) return Result::None;
    for (char c : input.typedText()) {
        if (value.size() >= 10) break;
        if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
            (c >= '0' && c <= '9') || c == ' ' || c == '-' || c == '_') value += c;
    }
    if (input.wasKeyPressed(ALLEGRO_KEY_BACKSPACE) && !value.empty()) value.pop_back();
    if (input.wasKeyPressed(ALLEGRO_KEY_ESCAPE)) {
        close();
        value.clear();
        return Result::Skipped;
    }
    if (!input.wasKeyPressed(ALLEGRO_KEY_ENTER)) return Result::None;
    close();
    value.erase(0, value.find_first_not_of(' '));
    if (value.empty()) return Result::Skipped;
    value.erase(value.find_last_not_of(' ') + 1);
    return Result::Confirmed;
}

void NameInput::draw(ResourceManager& res) const {
    if (!active) return;
    auto gold = al_map_rgb(255, 213, 100);
    auto white = al_map_rgb(255, 244, 221);
    auto gray = al_map_rgb(175, 168, 166);
    auto* hint = res.font(AssetPaths::FONT_NUMBER, 20);
    UiDraw::panel(240, 220, 800, 280, al_premul_rgba(36, 24, 30, 250), gold);
    al_draw_text(res.font(AssetPaths::FONT_NUMBER, 32), gold, 640, 254, ALLEGRO_ALIGN_CENTRE, heading.c_str());
    al_draw_text(hint, white, 640, 308, ALLEGRO_ALIGN_CENTRE, "Type your name (A-Z, 0-9, space, - or _)    Max 10");
    al_draw_filled_rectangle(400, 350, 880, 418, al_map_rgb(17, 13, 22));
    al_draw_rectangle(400, 350, 880, 418, gold, 2);
    bool locked = elapsed <= LOCK_SECONDS;
    std::string line = locked ? "..." : value + (static_cast<int>(elapsed * 2) % 2 ? "_" : " ");
    al_draw_text(res.font(AssetPaths::FONT_NUMBER, 36), locked ? gray : white, 640, 364,
                 ALLEGRO_ALIGN_CENTRE, line.c_str());
    al_draw_text(hint, gold, 640, 446, ALLEGRO_ALIGN_CENTRE, "Enter: OK      Esc: Skip");
}
