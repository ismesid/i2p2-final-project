#include "games/crown/CrownGame.h"

#include "core/AssetPaths.h"
#include "core/Game.h"
#include "games/crown/CrownConfig.h"
#include "ui/UiDraw.h"

#include <allegro5/allegro_primitives.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <sstream>

namespace {
constexpr int VIEW_WIDTH = Game::SCREEN_W / 2;
}

CrownGame::CrownGame(Game& game)
    : MiniGame(game, GameId::Crown),
      map(game.resources()),
      players{CrownPlayer(1, game.session().p1Char, game.input(), game.resources(), *this, map.playerSpawn(1)),
              CrownPlayer(2, game.session().p2Char, game.input(), game.resources(), *this, map.playerSpawn(2))},
      cameras{CrownCamera(Rect(0, 0, VIEW_WIDTH, Game::SCREEN_H)),
              CrownCamera(Rect(VIEW_WIDTH, 0, VIEW_WIDTH, Game::SCREEN_H))},
      overviewCamera(Rect(0, 0, Game::SCREEN_W, Game::SCREEN_H)),
      zoom(CrownConfig::CAMERA_ZOOM),
      shellImage(game.resources().bitmap(CrownConfig::SHELL_IMAGE)) {}

void CrownGame::onEnter() {
    // 搶蝸牛殼的 BGM 在 M6 接上。
    game.audio().stopBgm();
}

bool CrownGame::isBlocked(const Rect& feet, const TopDownCharacter& /*who*/) const {
    return map.wallBlocks(feet);
}

void CrownGame::applyDebugOption(const std::string& key, const std::string& value) {
    std::istringstream input(value);
    if (key == "view") {
        showOverview = (value == "map");
    } else if (key == "zoom") {
        double requestedZoom;
        if ((input >> requestedZoom) && (input >> std::ws).eof() && std::isfinite(requestedZoom)) {
            zoom = std::clamp(requestedZoom, CrownConfig::MIN_DEBUG_ZOOM, CrownConfig::MAX_DEBUG_ZOOM);
        }
    } else if (key == "p1pos" || key == "p2pos") {
        Vec2 point;
        char comma;
        if ((input >> point.x >> comma >> point.y) && comma == ',' && (input >> std::ws).eof() &&
            std::isfinite(point.x) && std::isfinite(point.y)) {
            players[key == "p1pos" ? 0 : 1].setPosition(point);
        }
    }
}

void CrownGame::updateGame(double dt) {
    elapsed += dt;
    for (CrownPlayer& player : players) player.update(dt);
    for (CrownPlayer& player : players) player.resolveStuck();

    // 先保留 M1 的結算測試鍵，正式勝負在 M3 實作。
    if (game.input().wasKeyPressed(ALLEGRO_KEY_1)) endWithWinner(1);
    else if (game.input().wasKeyPressed(ALLEGRO_KEY_2)) endWithWinner(2);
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

void CrownGame::drawWorld(const std::array<CrownPlayer*, 2>& drawOrder) {
    map.drawGround();
    // M2 只畫出生時的靜態蝸牛殼，M3 改由正式的殼物件接手
    const Vec2 shell = map.shellSpawnPoint();
    al_draw_bitmap(shellImage, shell.x - al_get_bitmap_width(shellImage) / 2.0,
                   shell.y - al_get_bitmap_height(shellImage) / 2.0, 0);

    // 地標已按接地線排好；玩家腳底在接地線上方（y 較小）就先畫玩家，讓地標蓋住他
    std::size_t next = 0;
    for (const CrownMap::MapImage& prop : map.props()) {
        while (next < drawOrder.size() && drawOrder[next]->sortY() < prop.groundY) drawOrder[next++]->draw();
        prop.draw();
    }
    while (next < drawOrder.size()) drawOrder[next++]->draw();
    if (!game.isDebugDraw()) return;

    map.drawDebug();
    ALLEGRO_FONT* font = game.resources().font(AssetPaths::FONT_NUMBER, 16);
    for (const CrownPlayer& player : players) {
        Rect feet = player.feetRect();
        al_draw_rectangle(feet.x, feet.y, feet.right(), feet.bottom(), al_map_rgb(255, 75, 75), 3);
        char coordinate[48];
        const Vec2 pos = player.position();
        std::snprintf(coordinate, sizeof(coordinate), "(%.0f,%.0f)", pos.x, pos.y);
        UiDraw::outlinedText(font, al_map_rgb(255, 255, 255), al_map_rgb(20, 20, 20),
                             pos.x, pos.y + 4, ALLEGRO_ALIGN_CENTRE, coordinate, 1);
    }
}

void CrownGame::drawViewLabels() {
    al_draw_filled_rectangle(VIEW_WIDTH - 2, 0, VIEW_WIDTH + 2, Game::SCREEN_H, al_map_rgb(30, 23, 28));
    ALLEGRO_FONT* font = game.resources().font(AssetPaths::FONT_NUMBER, 24);
    ALLEGRO_COLOR outline = al_map_rgb(18, 18, 25);
    UiDraw::outlinedText(font, al_map_rgb(120, 185, 255), outline, 16, 13, 0, "P1", 2);
    UiDraw::outlinedText(font, al_map_rgb(255, 135, 135), outline, VIEW_WIDTH + 16, 13, 0, "P2", 2);
}

void CrownGame::drawGame() {
    al_clear_to_color(al_map_rgb(60, 110, 60));
    const ALLEGRO_TRANSFORM screenTransform = *al_get_current_transform();
    int clipX, clipY, clipW, clipH;
    al_get_clipping_rectangle(&clipX, &clipY, &clipW, &clipH);

    // 按腳底排序一次，兩側繪製相同的世界與動畫影格。
    std::array<CrownPlayer*, 2> drawOrder{&players[0], &players[1]};
    if (drawOrder[0]->sortY() > drawOrder[1]->sortY()) std::swap(drawOrder[0], drawOrder[1]);

    const Rect& world = map.worldBounds();
    if (showOverview) {
        const double fit = std::min(Game::SCREEN_W / world.w, Game::SCREEN_H / world.h);
        overviewCamera.apply(world.center(), world, fit);
        drawWorld(drawOrder);
    } else {
        for (std::size_t i = 0; i < players.size(); ++i) {
            // 鏡頭對準角色圖片中心（腳底往上一點），還原舊版的構圖
            const Vec2 target = players[i].position() - Vec2(0, CrownConfig::CAMERA_TARGET_LIFT);
            cameras[i].apply(target, world, zoom);
            drawWorld(drawOrder);
        }
    }

    al_use_transform(&screenTransform);
    al_set_clipping_rectangle(clipX, clipY, clipW, clipH);
    if (!showOverview) drawViewLabels();
}
