#include "scenes/LobbyScene.h"

#include "core/AssetPaths.h"
#include "core/Game.h"
#include "scenes/CharacterSelectScene.h"
#include "scenes/MainMenuScene.h"
#include "scenes/SceneFactory.h"
#include "ui/UiDraw.h"

#include <memory>

namespace {
const GameId GAMES[] = {GameId::Crown, GameId::Fighting, GameId::Knitting};
enum Item { GAME_0 = 0, GAME_1, GAME_2, LEADERBOARD, BACK };
}  // namespace

LobbyScene::LobbyScene(Game& game) : Scene(game) {
    for (int i = 0; i < 3; i++) {
        bool ok = SceneFactory::isAvailable(GAMES[i]);
        std::string label = SceneFactory::gameName(GAMES[i]) + (ok ? "" : "（製作中）");
        Button b(Rect(440, 150 + i * 96, 400, 84), label, ButtonStyle::Red);
        b.setEnabled(ok);
        menu.addButton(b);
    }
    menu.addButton(Button(Rect(440, 150 + 3 * 96, 400, 84), "排行榜", ButtonStyle::Red));
    menu.addButton(Button(Rect(440, 150 + 4 * 96, 400, 84), "回主選單", ButtonStyle::Red));
}

void LobbyScene::onEnter() {
    game.session().mode = GameMode::Free;
    game.audio().playBgm(AssetPaths::BGM_LOBBY);
}

void LobbyScene::update(double /*dt*/) {
    if (game.input().backPressed()) {
        game.scenes().changeScene(std::make_unique<MainMenuScene>(game));
        return;
    }
    int chosen = menu.update(game.input());
    if (chosen < 0) return;
    game.audio().playSfx(AssetPaths::SFX_CLICK);

    if (chosen <= GAME_2) {
        game.session().currentGame = GAMES[chosen];
        game.scenes().changeScene(std::make_unique<CharacterSelectScene>(game));
    } else if (chosen == LEADERBOARD) {
        game.scenes().changeScene(SceneFactory::createLeaderboard(game, true));
    } else {
        game.scenes().changeScene(std::make_unique<MainMenuScene>(game));
    }
}

void LobbyScene::draw() {
    ResourceManager& res = game.resources();
    UiDraw::coverScreen(res.bitmap(AssetPaths::MENU_BACKGROUND), al_map_rgba_f(0.5f, 0.5f, 0.55f, 1));
    ALLEGRO_FONT* titleFont = res.font(AssetPaths::FONT_CHINESE, 56);
    UiDraw::outlinedText(titleFont, al_map_rgb(255, 236, 190), al_map_rgb(60, 30, 50), Game::SCREEN_W / 2.0f, 50,
                         ALLEGRO_ALIGN_CENTRE, "大廳（自由模式）", 4);
    menu.draw(res);

    ALLEGRO_FONT* small = res.font(AssetPaths::FONT_CHINESE, 22);
    UiDraw::outlinedText(small, al_map_rgb(230, 230, 230), al_map_rgb(20, 20, 20), Game::SCREEN_W - 20, 680,
                         ALLEGRO_ALIGN_RIGHT, "大廳細節由組員 B 實作", 2);
}
