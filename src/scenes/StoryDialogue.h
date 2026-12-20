#pragma once

#include "scenes/StoryScript.h"
#include "ui/Button.h"

#include <allegro5/allegro_font.h>

#include <cstddef>
#include <string>
#include <vector>

class Game;

// 固定對話排版，逐字只改變已顯示的 UTF-8 字元數。
class StoryDialogue {
public:
    explicit StoryDialogue(ALLEGRO_FONT* font);
    void reset(std::vector<StoryLine> script);
    bool update(Game& game, double dt);
    void draw(Game& game, const std::string& speaker, ALLEGRO_COLOR color) const;
    StorySpeaker speaker() const;

private:
    void layoutLine();

    struct Row {
        std::size_t first;
        std::size_t end;
    };

    ALLEGRO_FONT* font;
    Button skip;
    std::vector<StoryLine> lines;
    std::vector<int> offsets;
    std::vector<Row> rows;
    std::size_t lineIndex = 0;
    double visibleCharacters = 0;
};
