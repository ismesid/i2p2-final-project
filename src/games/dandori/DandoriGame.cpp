#include "games/dandori/DandoriGame.h"

#include "core/AssetPaths.h"
#include "core/Game.h"
#include "games/dandori/DandoriConfig.h"

#include <allegro5/allegro.h>
#include <allegro5/allegro_font.h>
#include <allegro5/allegro_primitives.h>

#include <cstdio>
#include <cstdlib>
#include <sstream>

DandoriGame::DandoriGame(Game& game)
    : MiniGame(game, GameId::Dandori),
      world(0, 0, DandoriConfig::WORLD_W, DandoriConfig::WORLD_H),
      captains{DandoriCaptain(1, game.input(),
                              game.resources().font(AssetPaths::FONT_NUMBER, 20),
                              Vec2(DandoriConfig::P1_SPAWN_X, DandoriConfig::P1_SPAWN_Y)),
               DandoriCaptain(2, game.input(),
                              game.resources().font(AssetPaths::FONT_NUMBER, 20),
                              Vec2(DandoriConfig::P2_SPAWN_X, DandoriConfig::P2_SPAWN_Y))},
      cameras{DandoriCamera(Rect(0, 0, Game::SCREEN_W / 2.0, Game::SCREEN_H)),
              DandoriCamera(Rect(Game::SCREEN_W / 2.0, 0, Game::SCREEN_W / 2.0, Game::SCREEN_H))} {}

void DandoriGame::onEnter() {
    game.audio().playBgm(AssetPaths::BGM_LOBBY);
}

static int parseWorkerCount(const std::string& value) {
    char* end = nullptr;
    const long count = std::strtol(value.c_str(), &end, 10);
    if (end == value.c_str() || *end != '\0' || count < 0) return -1;
    return static_cast<int>(count);
}

void DandoriGame::applyDebugOption(const std::string& key, const std::string& value) {
    if (key == "p1workers" || key == "p2workers" || key == "p1stored" || key == "p2stored") {
        const int count = parseWorkerCount(value);
        if (count < 0) return;
        if (key == "p1workers") captains[0].setAvailableWorkers(count);
        if (key == "p2workers") captains[1].setAvailableWorkers(count);
        if (key == "p1stored") captains[0].setStoredWorkers(count);
        if (key == "p2stored") captains[1].setStoredWorkers(count);
        return;
    }

    if (key != "p1pos" && key != "p2pos") return;

    double x = 0;
    double y = 0;
    char comma = 0;
    std::istringstream input(value);
    if (!(input >> x >> comma >> y) || comma != ',' || !input.eof()) return;

    DandoriCaptain& captain = key == "p1pos" ? captains[0] : captains[1];
    x = std::clamp(x, DandoriConfig::CAPTAIN_RADIUS,
                   DandoriConfig::WORLD_W - DandoriConfig::CAPTAIN_RADIUS);
    y = std::clamp(y, DandoriConfig::CAPTAIN_RADIUS,
                   DandoriConfig::WORLD_H - DandoriConfig::CAPTAIN_RADIUS);
    captain.setPosition(Vec2(x, y));
}

int DandoriGame::conservationTotal(int team) const {
    if (team < 1 || team > 2) return 0;
    const DandoriCaptain& captain = captains[team - 1];
    return captain.availableWorkers() + captain.storedWorkers();
}

void DandoriGame::updateGame(double dt) {
    lastUpdateDt = dt;
    for (DandoriCaptain& captain : captains) captain.update(dt);
}

void DandoriGame::drawWorld(int viewer) {
    al_draw_filled_rectangle(world.x, world.y, world.right(), world.bottom(),
                             al_map_rgb(84, 112, 86));

    for (double x = 0; x <= world.w; x += 200) {
        al_draw_line(static_cast<float>(x), 0, static_cast<float>(x), world.h,
                     al_map_rgba(180, 200, 180, 70), 1);
    }
    for (double y = 0; y <= world.h; y += 200) {
        al_draw_line(0, static_cast<float>(y), world.w, static_cast<float>(y),
                     al_map_rgba(180, 200, 180, 70), 1);
    }

    const double basePoints[2][3] = {
        {DandoriConfig::P1_BASE_X, DandoriConfig::P1_BASE_Y, DandoriConfig::BASE_RADIUS},
        {DandoriConfig::P2_BASE_X, DandoriConfig::P2_BASE_Y, DandoriConfig::BASE_RADIUS}
    };
    for (int i = 0; i < 2; ++i) {
        ALLEGRO_COLOR fill = i == 0 ? al_map_rgba(70, 150, 255, 100)
                                    : al_map_rgba(255, 100, 100, 100);
        al_draw_filled_circle(static_cast<float>(basePoints[i][0]),
                              static_cast<float>(basePoints[i][1]),
                              basePoints[i][2], fill);
        al_draw_circle(static_cast<float>(basePoints[i][0]),
                       static_cast<float>(basePoints[i][1]),
                       basePoints[i][2], al_map_rgb(255, 255, 255), 3);
    }

    ALLEGRO_FONT* font = game.resources().font(AssetPaths::FONT_NUMBER, 22);
    char p1BaseText[32];
    char p2BaseText[32];
    std::snprintf(p1BaseText, sizeof(p1BaseText), "P1 Base  %d", captains[0].storedWorkers());
    std::snprintf(p2BaseText, sizeof(p2BaseText), "P2 Base  %d", captains[1].storedWorkers());
    al_draw_text(font, al_map_rgb(255, 255, 255), DandoriConfig::P1_BASE_X,
                 DandoriConfig::P1_BASE_Y - 12, ALLEGRO_ALIGN_CENTRE, p1BaseText);
    al_draw_text(font, al_map_rgb(255, 255, 255), DandoriConfig::P2_BASE_X,
                 DandoriConfig::P2_BASE_Y - 12, ALLEGRO_ALIGN_CENTRE, p2BaseText);

    captains[viewer == 1 ? 0 : 1].draw();
    captains[viewer == 1 ? 1 : 0].draw();

    if (game.isDebugDraw()) {
        al_draw_rectangle(world.x, world.y, world.right(), world.bottom(),
                          al_map_rgb(255, 240, 120), 3);
        for (const DandoriCaptain& captain : captains) {
            const Vec2 pos = captain.position();
            al_draw_rectangle(pos.x - DandoriConfig::CAPTAIN_RADIUS,
                              pos.y - DandoriConfig::CAPTAIN_RADIUS,
                              pos.x + DandoriConfig::CAPTAIN_RADIUS,
                              pos.y + DandoriConfig::CAPTAIN_RADIUS,
                              al_map_rgb(255, 255, 255), 2);
        }
    }
}

void DandoriGame::drawGame() {
    al_clear_to_color(al_map_rgb(20, 24, 28));

    const ALLEGRO_TRANSFORM screenTransform = *al_get_current_transform();
    int clipX, clipY, clipW, clipH;
    al_get_clipping_rectangle(&clipX, &clipY, &clipW, &clipH);

    for (int i = 0; i < 2; ++i) {
        cameras[i].apply(captains[i].position(), world, DandoriConfig::CAMERA_ZOOM);
        drawWorld(i + 1);
    }

    al_use_transform(&screenTransform);
    al_set_clipping_rectangle(clipX, clipY, clipW, clipH);

    const double divider = Game::SCREEN_W / 2.0;
    al_draw_filled_rectangle(divider - 2, 0, divider + 2, Game::SCREEN_H,
                             al_map_rgb(30, 23, 28));

    ALLEGRO_FONT* title = game.resources().font(AssetPaths::FONT_NUMBER, 24);
    al_draw_text(title, al_map_rgb(255, 255, 255), 20, 20, 0, "P1");
    al_draw_text(title, al_map_rgb(255, 255, 255), Game::SCREEN_W - 20, 20,
                 ALLEGRO_ALIGN_RIGHT, "P2");

    if (game.isDebugDraw()) {
        char countText[128];
        std::snprintf(countText, sizeof(countText),
                      "P1 Available %d Stored %d  P2 Available %d Stored %d",
                      captains[0].availableWorkers(), captains[0].storedWorkers(),
                      captains[1].availableWorkers(), captains[1].storedWorkers());
        ALLEGRO_FONT* debugFont = game.resources().font(AssetPaths::FONT_NUMBER, 18);
        al_draw_text(debugFont, al_map_rgb(255, 240, 120), Game::SCREEN_W / 2.0, 20,
                     ALLEGRO_ALIGN_CENTRE, countText);

        char timingText[128];
        std::snprintf(timingText, sizeof(timingText), "FPS %.0f  dt %.4f",
                      Game::FPS, lastUpdateDt);
        al_draw_text(debugFont, al_map_rgb(255, 255, 255), 20, 48, 0, timingText);

        char captainText[160];
        std::snprintf(captainText, sizeof(captainText), "P1 C %.0f %.0f  P2 C %.0f %.0f",
                      captains[0].position().x, captains[0].position().y,
                      captains[1].position().x, captains[1].position().y);
        al_draw_text(debugFont, al_map_rgb(255, 255, 255), 20, 68, 0, captainText);

        char totalText[128];
        std::snprintf(totalText, sizeof(totalText), "P1 Conservation %d  P2 Conservation %d",
                      conservationTotal(1), conservationTotal(2));
        al_draw_text(debugFont, al_map_rgb(255, 255, 255), 20, 88, 0, totalText);
    }
}
