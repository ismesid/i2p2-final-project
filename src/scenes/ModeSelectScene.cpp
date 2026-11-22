#include "scenes/ModeSelectScene.h"

#include "core/AssetPaths.h"
#include "core/Game.h"
#include "scenes/CharacterSelectScene.h"
#include "scenes/LobbyScene.h"
#include "scenes/MainMenuScene.h"
#include "scenes/SceneFactory.h"
#include "ui/UiDraw.h"

#include <memory>

namespace {
enum Item { STORY = 0, FREE, BACK };
}

ModeSelectScene::ModeSelectScene(Game& game) : Scene(game) {
    menu.addButton(Button(Rect(300, 290, 320, 120), "Story Mode", ButtonStyle::White));
    menu.addButton(Button(Rect(660, 290, 320, 120), "Free Play", ButtonStyle::White));
    menu.addButton(Button(Rect(505, 590, 270, 84), "Back", ButtonStyle::Red));
}

void ModeSelectScene::onEnter() { game.audio().playBgm(AssetPaths::BGM_LOBBY); }

void ModeSelectScene::update(double /*dt*/) {
    if (game.input().backPressed()) {
        game.scenes().changeScene(std::make_unique<MainMenuScene>(game));
        return;
    }
    int chosen = menu.update(game.input());
    if (chosen < 0) return;
    game.audio().playSfx(AssetPaths::SFX_CLICK);

    if (chosen == STORY) {
        // 故事模式：先選角色，再由 StoryFlow 帶著走完三關
        game.session().mode = GameMode::Story;
        game.session().currentGame = GameId::Crown;
        game.scenes().changeScene(std::make_unique<CharacterSelectScene>(game));
    } else if (chosen == FREE) {
        game.session().mode = GameMode::Free;
        game.scenes().changeScene(std::make_unique<LobbyScene>(game));
    } else {
        game.scenes().changeScene(std::make_unique<MainMenuScene>(game));
    }
}

void ModeSelectScene::draw() {
    ResourceManager& res = game.resources();
    UiDraw::coverScreen(res.bitmap(AssetPaths::MENU_BACKGROUND), al_map_rgba_f(0.55f, 0.55f, 0.6f, 1));
    UiDraw::fitImage(res.bitmap(AssetPaths::SELECT_MODE_TITLE), Game::SCREEN_W / 2.0f, 140, 420, 220,
                     al_map_rgb(255, 255, 255));
    menu.draw(res);

    // 目前選到的模式說明
    std::string desc;
    switch (menu.selected()) {
    case STORY:
        desc = SceneFactory::gameName(GameId::Crown) + " → " + SceneFactory::gameName(GameId::Fighting) +
               " → " + SceneFactory::gameName(GameId::Knitting) + "，關卡之間有劇情。";
        break;
    case FREE: desc = "進入大廳，自由選擇想玩的小遊戲、查看排行榜。"; break;
    default: desc = "回到主選單。"; break;
    }
    UiDraw::panel(100, 450, 1080, 90, al_premul_rgba(30, 22, 30, 200), al_map_rgb(230, 190, 120));
    ALLEGRO_FONT* font = res.font(AssetPaths::FONT_CHINESE, 26);
    al_draw_text(font, al_map_rgb(255, 245, 225), Game::SCREEN_W / 2.0f, 480, ALLEGRO_ALIGN_CENTRE, desc.c_str());
}
