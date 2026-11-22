#include "scenes/PlaceholderScene.h"

#include "core/AssetPaths.h"
#include "core/Game.h"
#include "ui/UiDraw.h"

#include <utility>

PlaceholderScene::PlaceholderScene(Game& game, const std::string& title, const std::string& message,
                                   std::function<void()> onConfirm)
    : Scene(game), title(title), message(message), onConfirm(std::move(onConfirm)) {
    menu.addButton(Button(Rect(Game::SCREEN_W / 2.0 - 140, 540, 280, 88), "Continue", ButtonStyle::Red));
}

void PlaceholderScene::update(double /*dt*/) {
    if (done) return;
    // 確認或 ESC 都執行同一個動作（佔位畫面只有一條路）
    if (menu.update(game.input()) >= 0 || game.input().backPressed()) {
        done = true;
        game.audio().playSfx(AssetPaths::SFX_CLICK);
        if (onConfirm) onConfirm();
    }
}

void PlaceholderScene::draw() {
    ResourceManager& res = game.resources();
    UiDraw::coverScreen(res.bitmap(AssetPaths::MENU_BACKGROUND), al_map_rgba_f(0.35f, 0.35f, 0.35f, 1));
    UiDraw::panel(190, 90, 900, 420, al_premul_rgba(30, 22, 30, 220), al_map_rgb(230, 190, 120));

    ALLEGRO_FONT* titleFont = res.font(AssetPaths::FONT_CHINESE, 56);
    ALLEGRO_FONT* font = res.font(AssetPaths::FONT_CHINESE, 30);
    UiDraw::outlinedText(titleFont, al_map_rgb(255, 210, 90), al_map_rgb(30, 15, 10), Game::SCREEN_W / 2.0f, 130,
                         ALLEGRO_ALIGN_CENTRE, title, 3);
    al_draw_multiline_text(font, al_map_rgb(255, 245, 225), Game::SCREEN_W / 2.0f, 250, 820,
                           al_get_font_line_height(font) + 12, ALLEGRO_ALIGN_CENTRE, message.c_str());
    menu.draw(res);
}
