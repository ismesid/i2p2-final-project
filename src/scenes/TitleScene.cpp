#include "scenes/TitleScene.h"

#include "core/AssetPaths.h"
#include "core/Game.h"
#include "scenes/MainMenuScene.h"
#include "ui/UiDraw.h"

#include <cmath>
#include <memory>

TitleScene::TitleScene(Game& game) : Scene(game) {}

void TitleScene::onEnter() { game.audio().playBgm(AssetPaths::BGM_MENU); }

void TitleScene::update(double dt) {
    timer += dt;
    InputManager& in = game.input();
    if (in.anyKeyPressed() || in.mouseClicked()) {
        game.audio().playSfx(AssetPaths::SFX_CLICK);
        game.scenes().changeScene(std::make_unique<MainMenuScene>(game));
    }
}

void TitleScene::drawCover(Game& game, float dim, bool compact) {
    ResourceManager& res = game.resources();
    // 背景：蝸牛殼小屋（等比例蓋滿畫面）
    UiDraw::coverScreen(res.bitmap(AssetPaths::MENU_BACKGROUND), al_map_rgba_f(dim, dim, dim, 1));

    // 封面與主選單共用 King of the House 標題圖。
    float cx = compact ? 330.0f : 360.0f;
    float imageSize = compact ? 420.0f : 500.0f;
    float imageY = compact ? 360.0f : 340.0f;
    UiDraw::fitImage(res.bitmap(AssetPaths::TITLE_IMAGE), cx, imageY, imageSize, imageSize, al_map_rgb(255, 255, 255));
}

void TitleScene::draw() {
    drawCover(game, 1.0f, false);

    // 閃爍的提示文字（每 0.6 秒亮暗切換）
    bool visible = std::fmod(timer, 1.2) < 0.8;
    if (visible) {
        ALLEGRO_FONT* font = game.resources().font(AssetPaths::FONT_NUMBER, 24);
        UiDraw::outlinedText(font, al_map_rgb(255, 255, 255), al_map_rgb(40, 20, 40), 360, 640,
                             ALLEGRO_ALIGN_CENTRE, "Press any key", 3);
    }
}
