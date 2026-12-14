#include "games/dandori/DandoriGame.h"

#include "core/AssetPaths.h"
#include "core/Game.h"
#include "games/dandori/DandoriConfig.h"

#include <allegro5/allegro.h>
#include <allegro5/allegro_font.h>
#include <allegro5/allegro_primitives.h>

#include <algorithm>
#include <cmath>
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
              DandoriCamera(Rect(Game::SCREEN_W / 2.0, 0, Game::SCREEN_W / 2.0, Game::SCREEN_H))} {
    items.emplace_back(nextItemId++, "Eraser", 1,
                       Vec2(DandoriConfig::TEMP_ERASER_X, DandoriConfig::TEMP_ERASER_Y));
    items.emplace_back(nextItemId++, "Noodles", 5,
                       Vec2(DandoriConfig::TEMP_NOODLES_X, DandoriConfig::TEMP_NOODLES_Y));
    items.emplace_back(nextItemId++, "Textbook", 10,
                       Vec2(DandoriConfig::TEMP_TEXTBOOK_X, DandoriConfig::TEMP_TEXTBOOK_Y));
    rebuildWorkers(DandoriConfig::DEFAULT_WORKERS_PER_TEAM);
}

void DandoriGame::onEnter() {
    game.audio().playBgm(AssetPaths::BGM_LOBBY);
}

void DandoriGame::applyDebugOption(const std::string& key, const std::string& value) {
    if (key == "workers") {
        char* end = nullptr;
        const long count = std::strtol(value.c_str(), &end, 10);
        if (end == value.c_str() || *end != '\0' || count < 0) return;
        rebuildWorkers(static_cast<int>(count));
        return;
    }

    if (key == "p1pos" || key == "p2pos") {
        double x = 0;
        double y = 0;
        char comma = 0;
        std::istringstream input(value);
        if (!(input >> x >> comma >> y) || comma != ',' || !input.eof()) return;
        DandoriCaptain& captain = (key == "p1pos") ? captains[0] : captains[1];
        x = std::clamp(x, DandoriConfig::CAPTAIN_RADIUS,
                       DandoriConfig::WORLD_W - DandoriConfig::CAPTAIN_RADIUS);
        y = std::clamp(y, DandoriConfig::CAPTAIN_RADIUS,
                       DandoriConfig::WORLD_H - DandoriConfig::CAPTAIN_RADIUS);
        captain.setPosition(Vec2(x, y));
        updateFormation();
    }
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
    const int followingCount[3] = {
        0,
        static_cast<int>(std::count_if(workers.begin(), workers.end(), [](const DandoriWorker& worker) {
            return worker.ownerIndex() == 1 && worker.state() == DandoriWorkerState::Following;
        })),
        static_cast<int>(std::count_if(workers.begin(), workers.end(), [](const DandoriWorker& worker) {
            return worker.ownerIndex() == 2 && worker.state() == DandoriWorkerState::Following;
        }))
    };

    if (workersPerTeam <= 0) return;

    for (int team = 1; team <= 2; ++team) {
        const int following = followingCount[team];
        if (following <= 0) continue;

        const int columns = std::max(DandoriConfig::WORKER_MIN_COLUMNS,
                                     static_cast<int>(std::ceil(std::sqrt(following))));

        const DandoriCaptain& captain = captains[team - 1];
        const Vec2 forward = captain.facingDirection();
        const Vec2 right(-forward.y, forward.x);

        double minX = DandoriConfig::WORLD_W;
        double maxX = 0;
        double minY = DandoriConfig::WORLD_H;
        double maxY = 0;
        for (int index = 0; index < following; ++index) {
            const int row = index / columns;
            const int column = index % columns;
            const int rowStart = row * columns;
            const int countInRow = std::min(columns, following - rowStart);
            const double lateral = (column - (countInRow - 1) * 0.5)
                                 * DandoriConfig::WORKER_SPACING_X;
            const double backward = DandoriConfig::WORKER_BACK_DISTANCE
                                  + row * DandoriConfig::WORKER_SPACING_Y;

            Vec2 target = captain.position();
            target.x -= forward.x * backward;
            target.y -= forward.y * backward;
            target.x += right.x * lateral;
            target.y += right.y * lateral;
            minX = std::min(minX, target.x);
            maxX = std::max(maxX, target.x);
            minY = std::min(minY, target.y);
            maxY = std::max(maxY, target.y);
        }

        double shiftX = 0;
        double shiftY = 0;
        if (minX < DandoriConfig::WORKER_RADIUS) shiftX = DandoriConfig::WORKER_RADIUS - minX;
        if (maxX > DandoriConfig::WORLD_W - DandoriConfig::WORKER_RADIUS)
            shiftX = DandoriConfig::WORLD_W - DandoriConfig::WORKER_RADIUS - maxX;
        if (minY < DandoriConfig::WORKER_RADIUS) shiftY = DandoriConfig::WORKER_RADIUS - minY;
        if (maxY > DandoriConfig::WORLD_H - DandoriConfig::WORKER_RADIUS)
            shiftY = DandoriConfig::WORLD_H - DandoriConfig::WORKER_RADIUS - maxY;

        const double safeCaptainDistance = DandoriConfig::CAPTAIN_RADIUS
                                         + DandoriConfig::WORKER_RADIUS + 8;

        Vec2 extraShift(shiftX, shiftY);
        bool foundSafeShift = false;
        Vec2 directions[4] = {Vec2(right.x, right.y),
                              Vec2(-right.x, -right.y),
                              Vec2(forward.x, forward.y),
                              Vec2(-forward.x, -forward.y)};

        for (int step = 0; step <= 40 && !foundSafeShift; ++step) {
            for (int direction = 0; direction < 4 && !foundSafeShift; ++direction) {
                Vec2 candidateShift(extraShift.x + directions[direction].x * 28 * step,
                                    extraShift.y + directions[direction].y * 28 * step);
                if (step == 0) candidateShift = extraShift;

                bool overlapsCaptain = false;
                bool outsideWorld = false;
                for (int index = 0; index < following; ++index) {
                const int row = index / columns;
                const int column = index % columns;
                const int rowStart = row * columns;
                const int countInRow = std::min(columns, following - rowStart);
                const double lateral = (column - (countInRow - 1) * 0.5)
                                     * DandoriConfig::WORKER_SPACING_X;
                const double backward = DandoriConfig::WORKER_BACK_DISTANCE
                                      + row * DandoriConfig::WORKER_SPACING_Y;

                Vec2 target = captain.position();
                target.x -= forward.x * backward;
                target.y -= forward.y * backward;
                target.x += right.x * lateral;
                target.y += right.y * lateral;
                target.x += candidateShift.x;
                target.y += candidateShift.y;

                if (target.x < DandoriConfig::WORKER_RADIUS
                    || target.x > DandoriConfig::WORLD_W - DandoriConfig::WORKER_RADIUS
                    || target.y < DandoriConfig::WORKER_RADIUS
                    || target.y > DandoriConfig::WORLD_H - DandoriConfig::WORKER_RADIUS)
                    outsideWorld = true;

                const double dx = target.x - captain.position().x;
                const double dy = target.y - captain.position().y;
                if (dx * dx + dy * dy < safeCaptainDistance * safeCaptainDistance)
                    overlapsCaptain = true;
            }

                if (!outsideWorld && !overlapsCaptain) {
                    extraShift = candidateShift;
                    foundSafeShift = true;
                }
            }
        }

        int localIndex = 0;
        for (DandoriWorker& worker : workers) {
            if (worker.ownerIndex() != team || worker.state() != DandoriWorkerState::Following)
                continue;

            const int row = localIndex / columns;
            const int column = localIndex % columns;
            const int rowStart = row * columns;
            const int countInRow = std::min(columns, following - rowStart);
            const double lateral = (column - (countInRow - 1) * 0.5)
                                 * DandoriConfig::WORKER_SPACING_X;
            const double backward = DandoriConfig::WORKER_BACK_DISTANCE
                                  + row * DandoriConfig::WORKER_SPACING_Y;

            Vec2 target = captain.position();
            target.x -= forward.x * backward;
            target.y -= forward.y * backward;
            target.x += right.x * lateral;
            target.y += right.y * lateral;
            target.x += extraShift.x;
            target.y += extraShift.y;
            worker.setFormationTarget(target);
            ++localIndex;
        }
    }
}

DandoriCarryItem* DandoriGame::findItem(std::uint32_t itemId) {
    for (DandoriCarryItem& item : items) {
        if (item.id() == itemId) return &item;
    }
    return nullptr;
}

DandoriCarryItem* DandoriGame::findNearestItem(int team) {
    DandoriCarryItem* nearest = nullptr;
    double nearestDistance = DandoriConfig::ITEM_LOCK_RADIUS;
    const Vec2 captainPosition = captains[team - 1].position();

    for (DandoriCarryItem& item : items) {
        const double dx = item.position().x - captainPosition.x;
        const double dy = item.position().y - captainPosition.y;
        const double distance = std::sqrt(dx * dx + dy * dy);
        if (distance <= nearestDistance) {
            if (!nearest || distance < nearestDistance - 0.0001
                || (distance <= nearestDistance + 0.0001 && item.id() < nearest->id())) {
                nearest = &item;
                nearestDistance = distance;
            }
        }
    }
    return nearest;
}

void DandoriGame::updateLocks() {
    for (int team = 1; team <= 2; ++team) {
        DandoriCarryItem* locked = findItem(lockedItemIds[team]);
        if (locked && !locked->canReserve(team)) continue;

        DandoriCarryItem* nearest = findNearestItem(team);
        if (nearest) lockedItemIds[team] = nearest->id();
        else lockedItemIds[team] = 0;
    }
}

void DandoriGame::dispatch(int team) {
    DandoriCarryItem* item = findItem(lockedItemIds[team]);
    if (!item || !item->canReserve(team)) return;

    DandoriWorker* worker = nullptr;
    for (DandoriWorker& candidate : workers) {
        if (candidate.ownerIndex() == team
            && candidate.state() == DandoriWorkerState::Following) {
            worker = &candidate;
            break;
        }
    }
    if (!worker) return;

    int stationIndex = -1;
    if (!item->reserve(team, stationIndex)) return;
    worker->setApproaching(item->id(), stationIndex,
                           item->stationPosition(team, stationIndex));
}

void DandoriGame::recall(int team) {
    DandoriCarryItem* item = findItem(lockedItemIds[team]);
    if (!item) return;

    const Vec2 captainPosition = captains[team - 1].position();
    for (DandoriWorker& worker : workers) {
        if (worker.ownerIndex() != team) continue;
        if (worker.targetItemId() != item->id()) continue;
        if (worker.state() != DandoriWorkerState::Approaching
            && worker.state() != DandoriWorkerState::Attached) continue;

        const int stationIndex = worker.stationIndex();
        item->release(team, stationIndex);
        worker.setReturning(captainPosition);
    }
}

void DandoriGame::syncAttachedWorkers() {
    for (DandoriWorker& worker : workers) {
        if (worker.state() != DandoriWorkerState::Attached) continue;
        DandoriCarryItem* item = findItem(worker.targetItemId());
        if (!item) continue;
        item->markAttached(worker.ownerIndex(), worker.stationIndex());
    }
}

void DandoriGame::updateGame(double dt) {
    lastUpdateDt = dt;
    for (DandoriCaptain& captain : captains) captain.update(dt);

    updateLocks();
    if (game.input().wasPressed(1, Action::Action1)) dispatch(1);
    if (game.input().wasPressed(2, Action::Action1)) dispatch(2);
    if (game.input().wasPressed(1, Action::Action2)) recall(1);
    if (game.input().wasPressed(2, Action::Action2)) recall(2);

    updateFormation();
    for (DandoriWorker& worker : workers) {
        if (worker.state() == DandoriWorkerState::Returning) {
            worker.setReturningTarget(captains[worker.ownerIndex() - 1].position());
        }
    }
    for (DandoriWorker& worker : workers) worker.update(dt);
    syncAttachedWorkers();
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

    for (DandoriCarryItem& item : items) {
        item.draw();
        bool p1Locked = lockedItemIds[1] == item.id();
        bool p2Locked = lockedItemIds[2] == item.id();
        if (p1Locked) {
            al_draw_rectangle(static_cast<float>(item.position().x - 23),
                              static_cast<float>(item.position().y - 23),
                              static_cast<float>(item.position().x + 23),
                              static_cast<float>(item.position().y + 23),
                              al_map_rgb(70, 180, 255), 4);
        }
        if (p2Locked) {
            al_draw_rectangle(static_cast<float>(item.position().x - 28),
                              static_cast<float>(item.position().y - 28),
                              static_cast<float>(item.position().x + 28),
                              static_cast<float>(item.position().y + 28),
                              al_map_rgb(255, 140, 140), 4);
        }
        al_draw_text(font, al_map_rgb(255, 255, 255), item.position().x,
                     item.position().y + 24, ALLEGRO_ALIGN_CENTRE,
                     (item.name() + " W" + std::to_string(item.requiredWorkers())).c_str());
    }

    for (DandoriWorker& worker : workers) worker.draw();
    captains[viewer == 1 ? 0 : 1].draw();
    captains[viewer == 1 ? 1 : 0].draw();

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
        char countText[128];
        const int p1Following = static_cast<int>(std::count_if(workers.begin(), workers.end(),
            [](const DandoriWorker& worker) {
                return worker.ownerIndex() == 1 && worker.state() == DandoriWorkerState::Following;
            }));
        const int p2Following = static_cast<int>(std::count_if(workers.begin(), workers.end(),
            [](const DandoriWorker& worker) {
                return worker.ownerIndex() == 2 && worker.state() == DandoriWorkerState::Following;
            }));
        const int p1Columns = std::max(DandoriConfig::WORKER_MIN_COLUMNS,
                                       static_cast<int>(std::ceil(std::sqrt(p1Following))));
        const int p2Columns = std::max(DandoriConfig::WORKER_MIN_COLUMNS,
                                       static_cast<int>(std::ceil(std::sqrt(p2Following))));
        const int p1Rows = p1Following > 0 ? (p1Following + p1Columns - 1) / p1Columns : 0;
        const int p2Rows = p2Following > 0 ? (p2Following + p2Columns - 1) / p2Columns : 0;
        std::snprintf(countText, sizeof(countText),
                      "P1 %d F | %dx%d  P2 %d F | %dx%d",
                      p1Following, p1Columns, p1Rows,
                      p2Following, p2Columns, p2Rows);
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

        char offsetText[160] = {0};
        DandoriWorker* firstByTeam[3] = {nullptr, nullptr, nullptr};
        for (DandoriWorker& worker : workers) {
            int team = worker.ownerIndex();
            if (team >= 1 && team <= 2 && !firstByTeam[team]) firstByTeam[team] = &worker;
        }
        if (firstByTeam[1] && firstByTeam[2]) {
            const Vec2 p1Offset = firstByTeam[1]->position() - captains[0].position();
            const Vec2 p2Offset = firstByTeam[2]->position() - captains[1].position();
            std::snprintf(offsetText, sizeof(offsetText),
                          "W1 Off %.1f %.1f  W2 Off %.1f %.1f",
                          p1Offset.x, p1Offset.y, p2Offset.x, p2Offset.y);
            al_draw_text(debugFont, al_map_rgb(255, 255, 255), 20, 88, 0, offsetText);

        char itemText[192];
        DandoriCarryItem* p1Item = findItem(lockedItemIds[1]);
        DandoriCarryItem* p2Item = findItem(lockedItemIds[2]);
        const int p1Reserved = p1Item ? p1Item->reservedCount(1) : 0;
        const int p1Attached = p1Item ? p1Item->attachedCount(1) : 0;
        const int p2Reserved = p2Item ? p2Item->reservedCount(2) : 0;
        const int p2Attached = p2Item ? p2Item->attachedCount(2) : 0;
        std::snprintf(itemText, sizeof(itemText),
                      "P1 Lock %u R%d A%d  P2 Lock %u R%d A%d",
                      lockedItemIds[1], p1Reserved, p1Attached,
                      lockedItemIds[2], p2Reserved, p2Attached);
        al_draw_text(debugFont, al_map_rgb(255, 255, 255), 20, 108, 0, itemText);
        }
    }
}
