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
              DandoriCamera(Rect(Game::SCREEN_W / 2.0, 0, Game::SCREEN_W / 2.0, Game::SCREEN_H))} {
    items.emplace_back(nextItemId++, "Eraser", 1,
                       Vec2(DandoriConfig::TEMP_ERASER_X, DandoriConfig::TEMP_ERASER_Y));
    items.emplace_back(nextItemId++, "Noodles", 5,
                       Vec2(DandoriConfig::TEMP_NOODLES_X, DandoriConfig::TEMP_NOODLES_Y));
    items.emplace_back(nextItemId++, "Textbook", 10,
                       Vec2(DandoriConfig::TEMP_TEXTBOOK_X, DandoriConfig::TEMP_TEXTBOOK_Y));
}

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
    if (key == "p1dispatch" || key == "p2dispatch" || key == "p1recall" || key == "p2recall") {
        updateLocks();
        if (key == "p1dispatch") dispatch(1);
        if (key == "p2dispatch") dispatch(2);
        if (key == "p1recall") recall(1);
        if (key == "p2recall") recall(2);
        return;
    }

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
    int assignedTotal = 0;
    for (const DandoriCarryItem& item : items) {
        assignedTotal += item.assignedWorkers(team);
    }
    return captain.availableWorkers() + captain.storedWorkers() + assignedTotal;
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
    const Vec2 position = captains[team - 1].position();

    for (DandoriCarryItem& item : items) {
        const double dx = item.position().x - position.x;
        const double dy = item.position().y - position.y;
        const double distance = std::sqrt(dx * dx + dy * dy);
        if (distance <= nearestDistance
            && (!nearest || distance < nearestDistance - 0.0001
                || (std::abs(distance - nearestDistance) <= 0.0001 && item.id() < nearest->id()))) {
            nearest = &item;
            nearestDistance = distance;
        }
    }
    return nearest;
}

void DandoriGame::updateLocks() {
    for (int team = 1; team <= 2; ++team) {
        DandoriCarryItem* locked = findItem(lockedItemIds[team]);
        if (locked && locked->assignedWorkers(team) >= 2 * locked->requiredWorkers()) continue;

        DandoriCarryItem* nearest = findNearestItem(team);
        lockedItemIds[team] = nearest ? nearest->id() : 0;
    }
}

void DandoriGame::dispatch(int team) {
    DandoriCarryItem* item = findItem(lockedItemIds[team]);
    if (!item) return;

    DandoriCaptain& captain = captains[team - 1];
    if (captain.availableWorkers() <= 0) return;
    if (!item->canAssign(team)) return;

    captain.setAvailableWorkers(captain.availableWorkers() - 1);
    item->assignOne(team);
}

void DandoriGame::recall(int team) {
    lastRecallTeam = team;
    DandoriCarryItem* item = findItem(lockedItemIds[team]);
    if (!item) return;

    const int recalled = item->assignedWorkers(team);
    if (recalled <= 0) return;

    DandoriCaptain& captain = captains[team - 1];
    captain.setAvailableWorkers(captain.availableWorkers() + recalled);
    item->recall(team);
}

void DandoriGame::updateGame(double dt) {
    lastUpdateDt = dt;
    for (DandoriCaptain& captain : captains) captain.update(dt);

    updateLocks();
    if (game.input().wasPressed(1, Action::Action1)) dispatch(1);
    if (game.input().wasPressed(2, Action::Action1)) dispatch(2);
    if (game.input().wasPressed(1, Action::Action2)
        || game.input().wasKeyPressed(ALLEGRO_KEY_G)) recall(1);
    if (game.input().wasPressed(2, Action::Action2)
        || game.input().wasKeyPressed(ALLEGRO_KEY_FULLSTOP)) recall(2);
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

    for (DandoriCarryItem& item : items) {
        item.draw();

        const int p1Assigned = item.assignedWorkers(1);
        const int p2Assigned = item.assignedWorkers(2);
        char itemText[64];
        if (p1Assigned > 0 && p2Assigned > 0) {
            std::snprintf(itemText, sizeof(itemText), "%d", p1Assigned);
            al_draw_text(font, al_map_rgb(100, 170, 255), item.position().x - 30,
                         item.position().y + 24, ALLEGRO_ALIGN_RIGHT, itemText);
            std::snprintf(itemText, sizeof(itemText), ":%d / %d",
                          p2Assigned, item.requiredWorkers());
            al_draw_text(font, al_map_rgb(255, 100, 100), item.position().x - 22,
                         item.position().y + 24, 0, itemText);
        } else if (p1Assigned > 0) {
            std::snprintf(itemText, sizeof(itemText), "%d / %d",
                          p1Assigned, item.requiredWorkers());
            al_draw_text(font, al_map_rgb(100, 170, 255), item.position().x,
                         item.position().y + 24, ALLEGRO_ALIGN_CENTRE, itemText);
        } else if (p2Assigned > 0) {
            std::snprintf(itemText, sizeof(itemText), "%d / %d",
                          p2Assigned, item.requiredWorkers());
            al_draw_text(font, al_map_rgb(255, 100, 100), item.position().x,
                         item.position().y + 24, ALLEGRO_ALIGN_CENTRE, itemText);
        } else {
            std::snprintf(itemText, sizeof(itemText), "0 / %d", item.requiredWorkers());
            al_draw_text(font, al_map_rgb(255, 255, 255), item.position().x,
                         item.position().y + 24, ALLEGRO_ALIGN_CENTRE, itemText);
        }

        if (lockedItemIds[1] == item.id()) {
            al_draw_rectangle(static_cast<float>(item.position().x - 23),
                              static_cast<float>(item.position().y - 23),
                              static_cast<float>(item.position().x + 23),
                              static_cast<float>(item.position().y + 23),
                              al_map_rgb(70, 150, 255), 3);
        }
        if (lockedItemIds[2] == item.id()) {
            al_draw_rectangle(static_cast<float>(item.position().x - 28),
                              static_cast<float>(item.position().y - 28),
                              static_cast<float>(item.position().x + 28),
                              static_cast<float>(item.position().y + 28),
                              al_map_rgb(255, 100, 100), 3);
        }
    }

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

        char assignedText[192] = {0};
        for (DandoriCarryItem& item : items) {
            if (item.assignedWorkers(1) == 0 && item.assignedWorkers(2) == 0) continue;
            std::snprintf(assignedText, sizeof(assignedText),
                          "Lock P1 %u A%d  P2 %u A%d",
                          lockedItemIds[1], item.assignedWorkers(1),
                          lockedItemIds[2], item.assignedWorkers(2));
            break;
        }
        if (assignedText[0] != '\0') {
            al_draw_text(debugFont, al_map_rgb(255, 255, 255), 20, 108, 0, assignedText);

        char recallText[32];
        std::snprintf(recallText, sizeof(recallText), "Last Recall P%d", lastRecallTeam);
        if (lastRecallTeam != 0) {
            al_draw_text(debugFont, al_map_rgb(255, 220, 120), 20, 128, 0, recallText);
        }
        }
    }
}
