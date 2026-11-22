#include "games/crown/CrownGame.h"

#include "core/AssetPaths.h"
#include "core/Game.h"
#include "scenes/SceneFactory.h"
#include "ui/UiDraw.h"

#include <allegro5/allegro_primitives.h>

#include <algorithm>
#include <cstdio>
#include <cstdlib>

CrownGame::CrownGame(Game& game) : MiniGame(game, GameId::Crown), arena(60, 150, 1160, 540) {
    // 遊戲物件在建構子建立（截圖模式的 --set 會在 onEnter 之後套用，不會被蓋掉）
    GameSession& s = game.session();
    players[0] = std::make_unique<TopDownCharacter>(1, s.p1Char, game.input(), game.resources(), *this);
    players[1] = std::make_unique<TopDownCharacter>(2, s.p2Char, game.input(), game.resources(), *this);
    players[0]->setPosition(Vec2(420, 520));
    players[1]->setPosition(Vec2(860, 520));
}

void CrownGame::onEnter() {
    // M1 還沒有搶蝸牛殼的 BGM，先停掉選單音樂（M6 再接上）
    game.audio().stopBgm();
}

bool CrownGame::isBlocked(const Rect& feet, const TopDownCharacter& /*who*/) const {
    // 腳底框必須完整在場地內
    return feet.x < arena.x || feet.y < arena.y || feet.right() > arena.right() || feet.bottom() > arena.bottom();
}

void CrownGame::applyDebugOption(const std::string& key, const std::string& value) {
    // p1pos=x,y / p2pos=x,y
    if (key == "p1pos" || key == "p2pos") {
        size_t comma = value.find(',');
        if (comma == std::string::npos) return;
        double x = std::atof(value.substr(0, comma).c_str());
        double y = std::atof(value.substr(comma + 1).c_str());
        players[key == "p1pos" ? 0 : 1]->setPosition(Vec2(x, y));
    }
}

void CrownGame::updateGame(double dt) {
    elapsed += dt;
    for (auto& p : players) p->update(dt);

    // 除錯鍵：1 = P1 獲勝、2 = P2 獲勝
    if (game.input().wasKeyPressed(ALLEGRO_KEY_1)) endWithWinner(1);
    if (game.input().wasKeyPressed(ALLEGRO_KEY_2)) endWithWinner(2);
}

void CrownGame::endWithWinner(int player) {
    GameResult r;
    r.game = GameId::Crown;
    r.outcome = (player == 1) ? Outcome::P1Win : Outcome::P2Win;
    r.p1Char = game.session().p1Char;
    r.p2Char = game.session().p2Char;
    r.elapsedSeconds = elapsed;
    r.stats = {{"P1 持有秒數", player == 1 ? "30.0" : "0.0"}, {"P2 持有秒數", player == 2 ? "30.0" : "0.0"}};
    finish(r);
}

void CrownGame::drawGame() {
    // 草地底色 + 場地
    al_clear_to_color(al_map_rgb(60, 110, 60));
    al_draw_filled_rectangle(arena.x, arena.y, arena.right(), arena.bottom(), al_map_rgb(150, 140, 125));
    al_draw_rectangle(arena.x, arena.y, arena.right(), arena.bottom(), al_map_rgb(110, 60, 50), 6);

    // 依腳底 y 排序後畫（y 大的在前面）
    TopDownCharacter* order[2] = {players[0].get(), players[1].get()};
    if (order[0]->sortY() > order[1]->sortY()) std::swap(order[0], order[1]);
    for (TopDownCharacter* p : order) p->draw();

    // 除錯：腳底框與座標
    if (game.isDebugDraw()) {
        ALLEGRO_FONT* small = game.resources().font(AssetPaths::FONT_NUMBER, 16);
        for (auto& p : players) {
            Rect f = p->feetRect();
            al_draw_rectangle(f.x, f.y, f.right(), f.bottom(), al_map_rgb(255, 0, 0), 2);
            char text[48];
            std::snprintf(text, sizeof(text), "(%.0f,%.0f)", p->position().x, p->position().y);
            al_draw_text(small, al_map_rgb(255, 255, 255), p->position().x, p->position().y + 4, ALLEGRO_ALIGN_CENTRE,
                         text);
        }
    }

    // 上方說明
    ResourceManager& res = game.resources();
    ALLEGRO_FONT* font = res.font(AssetPaths::FONT_NUMBER, 28);
    ALLEGRO_FONT* small = res.font(AssetPaths::FONT_CHINESE, 22);
    UiDraw::outlinedText(font, al_map_rgb(255, 236, 190), al_map_rgb(40, 20, 10), Game::SCREEN_W / 2.0f, 30,
                         ALLEGRO_ALIGN_CENTRE, SceneFactory::gameName(gameId()) + " - M1 Test Arena", 3);
    UiDraw::outlinedText(small, al_map_rgb(255, 255, 255), al_map_rgb(20, 20, 20), Game::SCREEN_W / 2.0f, 90,
                         ALLEGRO_ALIGN_CENTRE, "P1：WASD　P2：方向鍵　按 1 / 2 模擬 P1 / P2 獲勝　ESC 暫停", 2);
}
