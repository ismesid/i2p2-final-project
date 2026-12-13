#include "games/dandori/DandoriGame.h"

#include "core/AssetPaths.h"
#include "core/Game.h"
#include "games/dandori/DandoriConfig.h"

#include <allegro5/allegro.h>
#include <allegro5/allegro_font.h>
#include <allegro5/allegro_primitives.h>

#include <cmath>
#include <cstdlib>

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
              DandoriCamera(Rect(Game::SCREEN_W / 2.0, 0, Game::SCREEN_W / 2.0, Game::SCREEN_H))} {
    rebuildWorkers(DandoriConfig::DEFAULT_WORKERS_PER_TEAM);
}

void DandoriGame::onEnter() {
    game.audio().playBgm(AssetPaths::BGM_LOBBY);
}

void DandoriGame::applyDebugOption(const std::string& key, const std::string& value) {
    if (key != "workers") return;
    char* end = nullptr;
    const long count = std::strtol(value.c_str(), &end, 10);
    if (end == value.c_str() || *end != '\0' || count < 0) return;
    rebuildWorkers(static_cast<int>(count));
}

void DandoriGame::rebuildWorkers(int count) {
    workersPerTeam = count;
    workers.clear();
    workers.reserve(static_cast<std::size_t>(count) * 2);
    nextWorkerId = 1;

    for (int team = 1; team <= 2; ++team) {
        const Vec2 spawn = captains[team - 1].position();
        for (int i = 0; i < count; ++i) {
            workers.emplace_back(nextWorkerId++, team, spawn);
        }
    }
    updateFormation();
}

void DandoriGame::updateFormation() {
    if (workersPerTeam <= 0) return;

    const int columns = static_cast<int>(std::ceil(std::sqrt(workersPerTeam)));
    int teamIndex[3] = {0, 0, 0};
    for (DandoriWorker& worker : workers) {
        int team = worker.ownerIndex();
        if (team < 1 || team > 2) continue;
        const int index = teamIndex[team]++;

        const int row = index / columns;
        const int column = index % columns;
        const double centerOffset = (columns - 1) * DandoriConfig::WORKER_SPACING_X / 2.0;
        Vec2 target = captains[team - 1].position();
        target.x += column * DandoriConfig::WORKER_SPACING_X - centerOffset;
        target.y += (team == 1 ? 70 : -70)
                  + row * DandoriConfig::WORKER_SPACING_Y;
        target.x = std::clamp(target.x, DandoriConfig::WORKER_RADIUS,
                              DandoriConfig::WORLD_W - DandoriConfig::WORKER_RADIUS);
        target.y = std::clamp(target.y, DandoriConfig::WORKER_RADIUS,
                              DandoriConfig::WORLD_H - DandoriConfig::WORKER_RADIUS);
        worker.setFormationTarget(target);
    }
}

void DandoriGame::updateGame(double dt) {
    for (DandoriCaptain& captain : captains) captain.update(dt);
    updateFormation();
    for (DandoriWorker& worker : workers) worker.update(dt);
}

void DandoriGame::drawWorld(int viewer) {
    al_draw_filled_rectangle(world.x, world.y, world.right(), world.bottom(), al_map_rgb(84, 112, 86));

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
        al_draw_filled_circle(static_cast<float>(basePoints[i][0]), static_cast<float>(basePoints[i][1]),
                              basePoints[i][2], fill);
        al_draw_circle(static_cast<float>(basePoints[i][0]), static_cast<float>(basePoints[i][1]),
                       basePoints[i][2], al_map_rgb(255, 255, 255), 3);
    }

    ALLEGRO_FONT* font = game.resources().font(AssetPaths::FONT_NUMBER, 22);
    al_draw_text(font, al_map_rgb(255, 255, 255), DandoriConfig::P1_BASE_X,
                 DandoriConfig::P1_BASE_Y - 12, ALLEGRO_ALIGN_CENTRE, "P1 Base");
    al_draw_text(font, al_map_rgb(255, 255, 255), DandoriConfig::P2_BASE_X,
                 DandoriConfig::P2_BASE_Y - 12, ALLEGRO_ALIGN_CENTRE, "P2 Base");

    captains[viewer == 1 ? 0 : 1].draw();
    captains[viewer == 1 ? 1 : 0].draw();
    for (DandoriWorker& worker : workers) worker.draw();

    if (game.isDebugDraw()) {
        al_draw_rectangle(world.x, world.y, world.right(), world.bottom(), al_map_rgb(255, 240, 120), 3);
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
    al_draw_filled_rectangle(divider - 2, 0, divider + 2, Game::SCREEN_H, al_map_rgb(30, 23, 28));

    ALLEGRO_FONT* title = game.resources().font(AssetPaths::FONT_NUMBER, 24);
    al_draw_text(title, al_map_rgb(255, 255, 255), 20, 20, 0, "P1");
    al_draw_text(title, al_map_rgb(255, 255, 255), Game::SCREEN_W - 20, 20,
                 ALLEGRO_ALIGN_RIGHT, "P2");

    if (game.isDebugDraw()) {
        char countText[64];
        std::snprintf(countText, sizeof(countText), "Team Workers: %d each / %zu total",
                      workersPerTeam, workers.size());
        ALLEGRO_FONT* debugFont = game.resources().font(AssetPaths::FONT_NUMBER, 18);
        al_draw_text(debugFont, al_map_rgb(255, 240, 120), Game::SCREEN_W / 2.0, 20,
                     ALLEGRO_ALIGN_CENTRE, countText);
    }
}
