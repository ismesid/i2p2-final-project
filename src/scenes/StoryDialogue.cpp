#include "scenes/StoryDialogue.h"

#include "core/AssetPaths.h"
#include "core/Game.h"
#include "ui/UiDraw.h"

#include <algorithm>
#include <utility>

namespace {
constexpr float PANEL_X = 118;
constexpr float PANEL_Y = 471;
constexpr float PANEL_WIDTH = 1044;
constexpr float PANEL_HEIGHT = 211;
constexpr float TEXT_X = PANEL_X + 34;
constexpr float TEXT_WIDTH = PANEL_WIDTH - 94;
constexpr float TEXT_Y = PANEL_Y + 58;
constexpr float CONTROLS_Y = PANEL_Y + 169;
constexpr double CHARACTERS_PER_SECOND = 23;
}

StoryDialogue::StoryDialogue(ALLEGRO_FONT* font)
    : font(font), skip(Rect(PANEL_X + PANEL_WIDTH - 171, CONTROLS_Y - 8, 143, 40), "Skip") {}

void StoryDialogue::reset(std::vector<StoryLine> script) {
    lines = std::move(script);
    lineIndex = 0;
    layoutLine();
}

void StoryDialogue::layoutLine() {
    visibleCharacters = 0;
    rows.clear();
    offsets.assign(1, 0);
    if (lineIndex >= lines.size()) return;

    ALLEGRO_USTR_INFO textInfo;
    const ALLEGRO_USTR* text = al_ref_cstr(&textInfo, lines[lineIndex].text);
    // 約束每個片段的頭尾，避免逐字切在多位元組字元中間。
    std::size_t rowStart = 0;
    int byte = 0;
    while (al_ustr_get_next(text, &byte) >= 0) {
        ALLEGRO_USTR_INFO fragmentInfo;
        const ALLEGRO_USTR* fragment = al_ref_ustr(&fragmentInfo, text, offsets[rowStart], byte);
        const std::size_t next = offsets.size() - 1;
        if (next > rowStart && al_get_ustr_width(font, fragment) > TEXT_WIDTH) {
            rows.push_back({rowStart, next});
            rowStart = next;
        }
        offsets.push_back(byte);
    }
    rows.push_back({rowStart, offsets.size() - 1});
}

bool StoryDialogue::update(Game& game, double dt) {
    if (lineIndex >= lines.size()) return true;

    const auto& input = game.input();
    if (input.backPressed() || (input.mouseClicked() && skip.contains(input.mouseX(), input.mouseY()))) {
        game.audio().playSfx(AssetPaths::SFX_CLICK);
        return true;
    }

    const double length = offsets.size() - 1;
    if (input.wasKeyPressed(ALLEGRO_KEY_SPACE)) {
        if (visibleCharacters < length) {
            visibleCharacters = length;
        } else {
            game.audio().playSfx(AssetPaths::SFX_SELECT);
            ++lineIndex;
            layoutLine();
        }
    } else {
        visibleCharacters = std::min(length, visibleCharacters + dt * CHARACTERS_PER_SECOND);
    }
    return lineIndex >= lines.size();
}

StorySpeaker StoryDialogue::speaker() const {
    return lineIndex < lines.size() ? lines[lineIndex].speaker : StorySpeaker::Narrator;
}

void StoryDialogue::draw(Game& game, const std::string& name, ALLEGRO_COLOR color) const {
    if (lineIndex >= lines.size()) return;
    const auto outline = al_map_rgb(16, 12, 22);
    UiDraw::panel(PANEL_X, PANEL_Y, PANEL_WIDTH, PANEL_HEIGHT, al_premul_rgba(20, 17, 28, 245), color);
    UiDraw::outlinedText(font, color, outline, TEXT_X, PANEL_Y + 12, 0, name);

    ALLEGRO_USTR_INFO textInfo;
    const ALLEGRO_USTR* text = al_ref_cstr(&textInfo, lines[lineIndex].text);
    const std::size_t visible = static_cast<std::size_t>(visibleCharacters);
    float y = TEXT_Y;
    for (const Row& row : rows) {
        if (visible <= row.first) break;
        ALLEGRO_USTR_INFO fragmentInfo;
        const ALLEGRO_USTR* fragment = al_ref_ustr(&fragmentInfo, text, offsets[row.first],
                                                  offsets[std::min(row.end, visible)]);
        al_draw_ustr(font, al_map_rgb(253, 244, 230), TEXT_X, y, 0, fragment);
        y += al_get_font_line_height(font) + 8;
    }

    auto& resources = game.resources();
    auto* hintFont = resources.font(AssetPaths::FONT_CHINESE, 18);
    const bool complete = visible == offsets.size() - 1;
    al_draw_text(hintFont, al_map_rgb(202, 190, 184), TEXT_X, CONTROLS_Y, 0,
                 complete ? "Space 下一句" : "Space 顯示整句");
    const auto& input = game.input();
    skip.draw(resources, skip.contains(input.mouseX(), input.mouseY()), false);
}
