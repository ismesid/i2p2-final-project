#include "scenes/AboutScene.h"

#include "core/AssetPaths.h"
#include "core/Game.h"
#include "scenes/MainMenuScene.h"
#include "ui/UiDraw.h"

#include <fstream>
#include <memory>

AboutScene::AboutScene(Game& game) : Scene(game) {
    std::ifstream file(AssetPaths::ABOUT_TEXT);
    std::string line;
    while (std::getline(file, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();   // Windows 換行
        lines.push_back(line);
    }
    if (lines.empty()) lines.push_back("（找不到 assets/data/about.txt）");
}

void AboutScene::update(double /*dt*/) {
    InputManager& in = game.input();
    if (in.backPressed() || in.menuConfirm() || in.mouseClicked()) {
        game.audio().playSfx(AssetPaths::SFX_CLICK);
        game.scenes().changeScene(std::make_unique<MainMenuScene>(game));
    }
}

void AboutScene::draw() {
    ResourceManager& res = game.resources();
    UiDraw::coverScreen(res.bitmap(AssetPaths::MENU_BACKGROUND), al_map_rgba_f(0.3f, 0.3f, 0.3f, 1));
    UiDraw::panel(140, 40, 1000, 640, al_premul_rgba(30, 22, 30, 225), al_map_rgb(230, 190, 120));

    ALLEGRO_FONT* titleFont = res.font(AssetPaths::FONT_NUMBER, 42);
    ALLEGRO_FONT* font = res.font(AssetPaths::FONT_CHINESE, 24);
    UiDraw::outlinedText(titleFont, al_map_rgb(255, 210, 90), al_map_rgb(30, 15, 10), Game::SCREEN_W / 2.0f, 60,
                         ALLEGRO_ALIGN_CENTRE, "About", 3);

    // 以「#」開頭的行當小標題（金色）
    float y = 140;
    float lineH = al_get_font_line_height(font) + 8.0f;
    for (const std::string& line : lines) {
        if (!line.empty() && line[0] == '#') {
            al_draw_text(font, al_map_rgb(255, 210, 90), 190, y, 0, line.substr(1).c_str());
        } else {
            al_draw_text(font, al_map_rgb(240, 232, 220), 210, y, 0, line.c_str());
        }
        y += lineH;
    }

    al_draw_text(font, al_map_rgb(200, 190, 180), Game::SCREEN_W / 2.0f, 640, ALLEGRO_ALIGN_CENTRE,
                 "按 ESC 或確認鍵返回");
}
