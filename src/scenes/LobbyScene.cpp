#include "scenes/LobbyScene.h"

#include "core/AssetPaths.h"
#include "core/Game.h"
#include "scenes/CharacterSelectScene.h"
#include "scenes/MainMenuScene.h"
#include "scenes/SceneFactory.h"
#include "ui/UiDraw.h"

#include <allegro5/allegro_primitives.h>
#include <memory>

namespace {
const GameId GAMES[] = {GameId::Crown, GameId::Fighting, GameId::Dandori};
const char* const PREVIEWS[] = {
    "assets/images/ui/lobby/snail_scramble.png",
    "assets/images/ui/lobby/shell_showdown.png",
    "assets/images/ui/lobby/dorm_supply_showdown.png"
};
constexpr int IMAGE_H = 216;
constexpr int GAP = 8;

Rect cardBounds(const Button& button) {
    const Rect& r = button.rect();
    return Rect(r.x, r.y - GAP - IMAGE_H, r.w, IMAGE_H + GAP + r.h).inflated(6);
}

enum Item { GAME_0 = 0, GAME_1, GAME_2, LEADERBOARD, BACK };
}  // namespace

LobbyScene::LobbyScene(Game& game) : Scene(game) {
    for (int i = 0; i < 3; i++) {
        bool ok = SceneFactory::isAvailable(GAMES[i]);
        std::string label = SceneFactory::gameName(GAMES[i]) + (ok ? "" : " (WIP)");
        Button b(Rect(32 + i * 416, 392, 384, 82), label, ButtonStyle::Red);
        b.setEnabled(ok);
        menu.addButton(b);
        auto* image = game.resources().bitmap(PREVIEWS[i]);
        // 缺圖時 ResourceManager 會給 64×64 替代圖，這時只顯示名稱按鈕。
        if (image && al_get_bitmap_width(image) == 640 && al_get_bitmap_height(image) == 360)
            previews[i] = image;
    }
    menu.addButton(Button(Rect(324, 550, 296, 80), "Leaderboard"));
    menu.addButton(Button(Rect(660, 550, 296, 80), "Main Menu"));
}

void LobbyScene::onEnter() {
    game.session().mode = GameMode::Free;
    game.audio().playBgm(AssetPaths::BGM_LOBBY);
}

void LobbyScene::moveInRow(int first, int count, int step) {
    int col = menu.selected() - first;
    for (int i = 0; i < count; ++i) {
        col = (col + step + count) % count;
        if (menu.button(first + col).enabled()) {
            menu.setSelected(first + col);
            break;
        }
    }
}

void LobbyScene::update(double /*dt*/) {
    if (leaving) return;
    auto& input = game.input();
    if (input.backPressed()) {
        leaving = true;
        game.scenes().changeScene(std::make_unique<MainMenuScene>(game));
        return;
    }
    // ButtonMenu 預設為單列，這裡保留兩列各自最近一次的選擇。
    int before = menu.selected();
    bool games = before <= GAME_2;
    if (input.menuUp() || input.menuDown()) {
        menu.setSelected(games ? lastAction : lastGame);
    } else if (input.menuLeft() || input.menuRight()) {
        moveInRow(games ? GAME_0 : LEADERBOARD, games ? 3 : 2, input.menuLeft() ? -1 : 1);
    }

    bool clicked = false;
    if (input.mouseMoved() || input.mouseClicked()) {
        for (int i = 0; i < menu.count(); ++i) {
            const Button& button = menu.button(i);
            Rect hit = i <= GAME_2 ? cardBounds(button) : button.rect();
            if (button.enabled() && hit.contains(input.mouseX(), input.mouseY())) {
                menu.setSelected(i);
                clicked = input.mouseClicked();
                break;
            }
        }
    }
    int chosen = menu.selected();
    if (chosen <= GAME_2) lastGame = chosen;
    else lastAction = chosen;
    if (chosen != before) game.audio().playSfx(AssetPaths::SFX_SELECT);
    if ((!clicked && !input.menuConfirm()) || !menu.button(chosen).enabled()) return;
    leaving = true;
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
    ALLEGRO_FONT* titleFont = res.font(AssetPaths::FONT_NUMBER, 42);
    UiDraw::outlinedText(titleFont, al_map_rgb(255, 236, 190), al_map_rgb(60, 30, 50), Game::SCREEN_W / 2.0f, 50,
                         ALLEGRO_ALIGN_CENTRE, "Free Play Lobby", 4);
    for (int i = 0; i < menu.count(); ++i) {
        const Button& button = menu.button(i);
        bool selected = menu.selected() == i;
        if (i <= GAME_2) {
            Rect card = cardBounds(button);
            Rect r = button.rect();
            auto edge = selected ? al_map_rgb(255, 222, 76) : al_map_rgb(161, 101, 49);
            const auto base = al_map_rgb(47, 25, 30);
            constexpr float radius = 16;
            al_draw_filled_rounded_rectangle(card.x, card.y, card.right(), card.bottom(), radius, radius, base);
            if (previews[i]) {
                float top = r.y - GAP - IMAGE_H;
                al_draw_scaled_bitmap(previews[i], 0, 0, 640, 360, r.x, top, r.w, IMAGE_H, 0);
                // 用卡片底色收圓縮圖四角，保留原圖比例。
                al_draw_rounded_rectangle(r.x - 2, top - 2, r.right() + 2, top + IMAGE_H + 2,
                                          12, 12, base, 8);
            }
            button.draw(res, selected, selected && leaving);
            al_draw_rounded_rectangle(card.x, card.y, card.right(), card.bottom(), radius, radius,
                                      edge, selected ? 6 : 2);
        } else {
            button.draw(res, selected, selected && leaving);
        }
    }
}
