#include "scenes/MainMenuScene.h"

#include "core/AssetPaths.h"
#include "core/Game.h"
#include "scenes/AboutScene.h"
#include "scenes/ModeSelectScene.h"
#include "scenes/SceneFactory.h"
#include "scenes/TitleScene.h"

#include <memory>

namespace {
enum MenuItem { START = 0, ABOUT, SETTINGS, LEADERBOARD, EXIT };
}

MainMenuScene::MainMenuScene(Game& game) : Scene(game) {
    const char* labels[] = {"Start", "About", "Settings", "Leaderboard", "Exit"};
    for (int i = 0; i < 5; i++) {
        menu.addButton(Button(Rect(850, 160 + i * 100, 290, 88), labels[i], ButtonStyle::Red));
    }
}

void MainMenuScene::onEnter() { game.audio().playBgm(AssetPaths::BGM_MENU); }

void MainMenuScene::update(double /*dt*/) {
    int chosen = menu.update(game.input());
    if (chosen < 0) return;
    game.audio().playSfx(AssetPaths::SFX_CLICK);

    switch (chosen) {
    case START: game.scenes().changeScene(std::make_unique<ModeSelectScene>(game)); break;
    case ABOUT: game.scenes().changeScene(std::make_unique<AboutScene>(game)); break;
    case SETTINGS: game.scenes().changeScene(SceneFactory::createSettings(game)); break;
    case LEADERBOARD: game.scenes().changeScene(SceneFactory::createLeaderboard(game, false)); break;
    case EXIT: game.quit(); break;
    default: break;
    }
}

void MainMenuScene::draw() {
    TitleScene::drawCover(game, 0.8f, true);
    menu.draw(game.resources());
}
