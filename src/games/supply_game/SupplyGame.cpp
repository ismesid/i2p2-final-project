#include "games/supply_game/SupplyGame.h"
#include "ui/UiDraw.h"

#include "core/AssetPaths.h"
#include "core/Game.h"
#include "games/supply_game/SupplyGameConfig.h"
#include "scenes/ResultScene.h"

#include <allegro5/allegro.h>
#include <allegro5/allegro_font.h>
#include <allegro5/allegro_primitives.h>

#include <algorithm>
#include <cassert>
#include <cerrno>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <iomanip>
#include <limits>
#include <sstream>
#include <string_view>

#ifndef SUPPLY_BUILD_COMMIT
#define SUPPLY_BUILD_COMMIT "unknown"
#endif
#ifndef SUPPLY_BUILD_DIRTY
#define SUPPLY_BUILD_DIRTY 0
#endif

namespace {
// Allow for accumulated error when adding 60 Hz steps to the elapsed clock.
constexpr double CLOCK_TOLERANCE = 1e-9;
constexpr float HUD_INSET = 16;
constexpr float HUD_HEIGHT = 60;
constexpr double MINIMAP_WIDTH = 168;
constexpr double MINIMAP_PADDING = 8;
ALLEGRO_COLOR minimapTeamColor(int index) {
    return index == 0 ? al_map_rgb(120, 188, 255) : al_map_rgb(255, 146, 146);
}
constexpr float DEBUG_MARGIN = 12;
constexpr float DEBUG_ROW_HEIGHT = 44;
constexpr float DEBUG_SUMMARY_HEIGHT = 60;
constexpr std::size_t DEBUG_MAX_ITEMS = 5;

float debugPanelTop(std::size_t itemCount) {
    return Game::SCREEN_H - DEBUG_MARGIN - DEBUG_SUMMARY_HEIGHT -
           DEBUG_ROW_HEIGHT * static_cast<float>(std::min(itemCount, DEBUG_MAX_ITEMS));
}

double nextBoundary(double elapsed) {
    if (elapsed < SupplyGameConfig::FIRST_REFRESH_TIME) return SupplyGameConfig::FIRST_REFRESH_TIME;
    if (elapsed < SupplyGameConfig::SECOND_REFRESH_TIME) return SupplyGameConfig::SECOND_REFRESH_TIME;
    return SupplyGameConfig::MATCH_END_TIME;
}

int secondsLeft(double end, double elapsed) {
    return static_cast<int>(std::ceil(std::max(0.0, end - elapsed - CLOCK_TOLERANCE)));
}

constexpr const char* COURTYARD_ART = "assets/images/maps/supply_game/courtyard.png";
constexpr const char* SUPPLY_ICONS = "assets/images/objects/supply_game/supplies.png";
constexpr const char* COURTYARD_BGM = "assets/audio/bgm/supply_courtyard.wav";
constexpr const char* DISPATCH_SOUND = "assets/audio/sfx/supply_dispatch.wav";
constexpr const char* RECALL_SOUND = "assets/audio/sfx/supply_recall.wav";
constexpr const char* DELIVERY_SOUND = "assets/audio/sfx/supply_delivery.wav";
constexpr const char* SEED_SOUND = "assets/audio/sfx/supply_seed.wav";
constexpr const char* REFRESH_SOUND = "assets/audio/sfx/supply_refresh.wav";

void drawLabel(ALLEGRO_FONT* font, ALLEGRO_COLOR color, float x, float y, int align, const char* text) {
    al_draw_text(font, al_map_rgb(24, 32, 34), x + 1, y + 2, align, text);
    al_draw_text(font, color, x, y, align, text);
}

void drawSupplyPanel(const Rect& panel, ALLEGRO_COLOR accent) {
    const auto dark = al_premul_rgba(24, 34, 34, 238);
    al_draw_filled_rectangle(panel.x + 3, panel.y + 5, panel.right() + 3, panel.bottom() + 5,
                             al_premul_rgba(12, 18, 21, 140));
    al_draw_filled_rectangle(panel.x, panel.y, panel.right(), panel.bottom(), dark);
    al_draw_rectangle(panel.x, panel.y, panel.right(), panel.bottom(), accent, 2);
    al_draw_filled_rectangle(panel.x, panel.y, panel.x + 7, panel.y + 3, accent);
    al_draw_filled_rectangle(panel.right() - 7, panel.bottom() - 3, panel.right(), panel.bottom(), accent);
}

void drawCrown(const Vec2& pos) {
    const float x = pos.x;
    const float y = pos.y - 68;
    const auto dark = al_map_rgb(77, 50, 37);
    const auto gold = al_map_rgb(255, 211, 73);
    al_draw_filled_rectangle(x - 13, y + 3, x + 13, y + 14, dark);
    al_draw_filled_rectangle(x - 10, y + 7, x + 10, y + 12, gold);
    al_draw_filled_rectangle(x - 10, y + 3, x - 6, y + 8, gold);
    al_draw_filled_rectangle(x - 2, y, x + 2, y + 8, gold);
    al_draw_filled_rectangle(x + 6, y + 3, x + 10, y + 8, gold);
    al_draw_filled_rectangle(x - 2, y + 8, x + 2, y + 11, al_map_rgb(172, 106, 57));
}

void drawSupplyIcon(const SupplyCarryItem& item, ALLEGRO_BITMAP* atlas) {
    using Config = SupplyGameConfig;
    static constexpr std::array<std::string_view, 12> atlasOrder{{
        Config::ERASER.name, Config::KEY.name, Config::HANGER.name, Config::NOODLES.name,
        Config::MUG.name, Config::HAIR_DRYER.name, Config::TEXTBOOK.name, Config::BACKPACK.name,
        Config::MATTRESS.name, Config::SUITCASE.name, Config::SMALL_SEED.name, Config::MEDIUM_SEED.name
    }};
    const auto entry = std::find(atlasOrder.begin(), atlasOrder.end(), item.name());
    if (!atlas || entry == atlasOrder.end()) {
        item.draw();
        return;
    }

    const int index = static_cast<int>(entry - atlasOrder.begin());
    constexpr int cellSize = 24;
    constexpr int columns = 6;
    const float radius = item.workerReward() > 0 && item.requiredWorkers() == Config::SMALL.requiredWorkers
        ? Config::SMALL_SEED_RADIUS : Config::ITEM_HALF_SIZE;
    const auto center = item.position();
    al_draw_filled_ellipse(center.x, center.y + radius * .78, radius * .86, radius * .27,
                          al_premul_rgba(13, 23, 19, 145));
    al_draw_scaled_bitmap(atlas, (index % columns) * cellSize, (index / columns) * cellSize,
                         cellSize, cellSize, center.x - radius, center.y - radius, 2 * radius, 2 * radius, 0);
}

const Vec2 BASE_POSITIONS[] = {
    {SupplyGameConfig::P1_BASE_X, SupplyGameConfig::P1_BASE_Y},
    {SupplyGameConfig::P2_BASE_X, SupplyGameConfig::P2_BASE_Y}
};
}

SupplyGame::SupplyGame(Game& game)
    : MiniGame(game, GameId::Dandori),
      world(0, 0, SupplyGameConfig::WORLD_W, SupplyGameConfig::WORLD_H),
      captains{SupplyCaptain(1, game.input(),
                              game.resources().font(AssetPaths::FONT_NUMBER, 20),
                              Vec2(SupplyGameConfig::P1_SPAWN_X, SupplyGameConfig::P1_SPAWN_Y)),
               SupplyCaptain(2, game.input(),
                              game.resources().font(AssetPaths::FONT_NUMBER, 20),
                              Vec2(SupplyGameConfig::P2_SPAWN_X, SupplyGameConfig::P2_SPAWN_Y))},
      cameras{SupplyCamera(Rect(0, 0, Game::SCREEN_W / 2.0, Game::SCREEN_H)),
              SupplyCamera(Rect(Game::SCREEN_W / 2.0, 0, Game::SCREEN_W / 2.0, Game::SCREEN_H))} {
    const Scene* previous = game.scenes().current();
    const GameResult& lastResult = game.session().lastResult;
    if (const auto* match = dynamic_cast<const SupplyGame*>(previous)) {
        matchSeed = match->matchSeed;
    } else if (dynamic_cast<const ResultScene*>(previous) &&
               lastResult.game == GameId::Dandori && lastResult.restartSeed) {
        matchSeed = *lastResult.restartSeed;
    } else {
        matchSeed = game.random().range(0, 0x7fffffff);
    }
    captains[0].loadCharacterArt(game.resources(), game.session().p1Char);
    captains[1].loadCharacterArt(game.resources(), game.session().p2Char);
    if (al_filename_exists(COURTYARD_ART)) courtyardArt = game.resources().bitmap(COURTYARD_ART);
    if (courtyardArt && (al_get_bitmap_width(courtyardArt) != 720 || al_get_bitmap_height(courtyardArt) != 540)) {
        courtyardArt = nullptr;
    }
    if (al_filename_exists(SUPPLY_ICONS)) supplyIcons = game.resources().bitmap(SUPPLY_ICONS);
    if (supplyIcons && (al_get_bitmap_width(supplyIcons) != 144 || al_get_bitmap_height(supplyIcons) != 48)) {
        supplyIcons = nullptr;
    }
    featuredRandom.seed(matchSeed);
    items.reserve(SupplyGameConfig::SPAWN_COUNT);
    spawner.selectLayout(matchSeed, items);
    spawner.replenish(items);
    selectFeatured();
}

void SupplyGame::onEnter() {
    game.audio().playBgm(al_filename_exists(COURTYARD_BGM) ? COURTYARD_BGM : AssetPaths::BGM_LOBBY);
}

void SupplyGame::onExit() {
    game.audio().stopBgm();
}

static int parseWorkerCount(const std::string& value) {
    char* end = nullptr;
    errno = 0;
    const long count = std::strtol(value.c_str(), &end, 10);
    if (end == value.c_str() || *end != '\0' || errno == ERANGE ||
        count < 0 || count > std::numeric_limits<int>::max()) return -1;
    return static_cast<int>(count);
}

void SupplyGame::applyDebugOption(const std::string& key, const std::string& value) {
    if (isPaused()) return;

    if (key == "dandoriseed") {
        const int seed = parseWorkerCount(value);
        if (seed >= 0 && elapsed == 0) {
            matchSeed = static_cast<unsigned>(seed);
            featuredRandom.seed(matchSeed);
            spawner.selectLayout(matchSeed, items);
            featuredHistory.clear();
            selectFeatured();
        }
        return;
    }
    if (key == "dandoritime") {
        double seconds = 0;
        std::istringstream input(value);
        if ((input >> seconds) && input.eof() && std::isfinite(seconds) &&
            seconds > elapsed && seconds <= SupplyGameConfig::MATCH_END_TIME) {
            advanceWorld(seconds - elapsed, false);
        }
        return;
    }
    if (elapsed >= SupplyGameConfig::MATCH_END_TIME) return;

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
        const int team = key[1] == '1' ? 1 : 2;
        SupplyCaptain& captain = captains[team - 1];
        const bool stored = key == "p1stored" || key == "p2stored";
        const int oldCount = stored ? captain.storedWorkers() : captain.availableWorkers();
        if (count > std::numeric_limits<int>::max() - (conservationTotal(team) - oldCount)) return;
        if (stored) captain.setStoredWorkers(count);
        else captain.setAvailableWorkers(count);
        return;
    }

    if (key != "p1pos" && key != "p2pos") return;

    double x = 0;
    double y = 0;
    char comma = 0;
    std::istringstream input(value);
    if (!(input >> x >> comma >> y) || comma != ',' || !input.eof()) return;

    SupplyCaptain& captain = key == "p1pos" ? captains[0] : captains[1];
    x = std::clamp(x, SupplyGameConfig::CAPTAIN_RADIUS,
                   SupplyGameConfig::WORLD_W - SupplyGameConfig::CAPTAIN_RADIUS);
    y = std::clamp(y, SupplyGameConfig::CAPTAIN_RADIUS,
                   SupplyGameConfig::WORLD_H - SupplyGameConfig::CAPTAIN_RADIUS);
    captain.setPosition(Vec2(x, y));
}

int SupplyGame::conservationTotal(int team) const {
    if (team < 1 || team > 2) return 0;

    const SupplyCaptain& captain = captains[team - 1];
    int assignedTotal = 0;
    for (const SupplyCarryItem& item : items) {
        assignedTotal += item.assignedWorkers(team);
    }
    return captain.availableWorkers() + captain.storedWorkers() + assignedTotal;
}

SupplyCarryItem* SupplyGame::findItem(std::uint32_t itemId) {
    for (SupplyCarryItem& item : items) {
        if (item.id() == itemId) return &item;
    }
    return nullptr;
}

SupplyCarryItem* SupplyGame::findNearestItem(int team) {
    SupplyCarryItem* nearest = nullptr;
    double nearestDistance = SupplyGameConfig::ITEM_LOCK_RADIUS;
    const Vec2 position = captains[team - 1].position();

    for (SupplyCarryItem& item : items) {
        const double dx = item.position().x - position.x;
        const double dy = item.position().y - position.y;
        const double distance = std::sqrt(dx * dx + dy * dy);
        if (distance > SupplyGameConfig::ITEM_LOCK_RADIUS) continue;

        if (!nearest || distance < nearestDistance - 0.0001
            || (std::abs(distance - nearestDistance) <= 0.0001 && item.id() < nearest->id())) {
            nearest = &item;
            nearestDistance = distance;
        }
    }
    return nearest;
}

void SupplyGame::updateLocks() {
    for (int team = 1; team <= 2; ++team) {
        SupplyCarryItem* nearest = findNearestItem(team);
        lockedItemIds[team] = nearest ? nearest->id() : 0;
    }
}

void SupplyGame::dispatch(int team) {
    SupplyCarryItem* item = findItem(lockedItemIds[team]);
    if (!item) return;

    SupplyCaptain& captain = captains[team - 1];
    if (captain.availableWorkers() <= 0) return;
    if (!item->canAssign(team)) return;

    const auto before = game.isDebugDraw() ? snapshot() : MatchSnapshot{};
    captain.setAvailableWorkers(captain.availableWorkers() - 1);
    item->assignOne(team);
    game.audio().playSfx(DISPATCH_SOUND, .72);
    if (game.isDebugDraw()) writeDebugEvent("dispatch", elapsed, before, item, item->carryingTeam(), false, false, nullptr, false, team);
}

void SupplyGame::recall(int team) {
    lastRecallTeam = team;
    SupplyCarryItem* item = findItem(lockedItemIds[team]);
    if (!item) return;

    const int recalled = item->assignedWorkers(team);
    if (recalled <= 0) return;

    SupplyCaptain& captain = captains[team - 1];
    const auto before = game.isDebugDraw() ? snapshot() : MatchSnapshot{};
    captain.setAvailableWorkers(captain.availableWorkers() + recalled);
    item->recall(team);
    game.audio().playSfx(RECALL_SOUND, .72);
    if (game.isDebugDraw()) writeDebugEvent("recall", elapsed, before, item, item->carryingTeam(), false, false, nullptr, false, team);
}

bool SupplyGame::fitsSeedReward(int team, int reward, int reserved) const {
    if (reward == 0) return true;
    if (reward < 0) return false;

    const auto needed = static_cast<long long>(reward) + reserved;
    constexpr auto maxCount = std::numeric_limits<int>::max();
    return needed <= maxCount - conservationTotal(team) &&
           needed <= maxCount - seedWorkersEarned[team - 1];
}

const char* SupplyGame::settleDelivery(const SupplyCarryItem& item, int team) {
    if (team < 1 || team > 2 || item.carryingTeam() != team) return "carry_owner_changed";

    const Vec2 offset = item.position() - BASE_POSITIONS[team - 1];
    constexpr double radius = SupplyGameConfig::BASE_SCORE_RADIUS;
    constexpr double rounding = SupplyGameConfig::SCORE_RADIUS_ROUNDING_TOLERANCE;
    if (std::hypot(offset.x, offset.y) > radius + rounding) return "outside_score_radius";

    const int winner = team - 1;
    const int loser = 1 - winner;
    const int winnerAssigned = item.assignedWorkers(team);
    const int loserAssigned = item.assignedWorkers(loser + 1);
    const int reward = item.workerReward();

    // Stage the transfer and reward together. The caller erases this item in the same tick.
    const auto storedAfter = static_cast<long long>(captains[winner].storedWorkers())
        + winnerAssigned + reward;
    const auto availableAfter = static_cast<long long>(captains[loser].availableWorkers()) + loserAssigned;
    const int points = reward == 0 ? item.points() : 0;
    const auto scoreAfter = static_cast<long long>(scores[winner]) +
        static_cast<long long>(points) * (isFeatured(item) ? 2 : 1);
    constexpr auto maxCount = std::numeric_limits<int>::max();
    if (storedAfter > maxCount || availableAfter > maxCount) return "worker_capacity";
    if (scoreAfter > maxCount) return "score_capacity";
    if (!fitsSeedReward(team, reward)) return "seed_reward_capacity";

    if (!spawner.release(item)) return "invalid_spawn_source";
    captains[winner].setStoredWorkers(static_cast<int>(storedAfter));
    captains[loser].setAvailableWorkers(static_cast<int>(availableAfter));
    scores[winner] = static_cast<int>(scoreAfter);
    ++deliveredItems[winner];
    seedWorkersEarned[winner] += reward;
    return nullptr;
}

bool SupplyGame::deliverAndErase(ItemIterator& item, int team, double time) {
    const bool debug = game.isDebugDraw();
    const auto before = debug ? snapshot() : MatchSnapshot{};
    const bool repairedCache = debug && spawner.owns(*item) && !spawner.cacheMatches(*item);
    logDelivery(*item, team, time, "eligible", true, false, nullptr, false, &before);
    if (const char* reason = settleDelivery(*item, team)) {
        logDelivery(*item, team, time, "rejected", true, false, reason, false, &before);
        return false;
    }

    game.audio().playSfx(item->workerReward() > 0 ? SEED_SOUND : DELIVERY_SOUND, .8);
    if (game.isDebugDraw()) {
        const SupplyCarryItem delivered = *item;
        item = items.erase(item);
        logDelivery(delivered, team, time, "completed", true, true, nullptr, repairedCache, &before);
    } else {
        item = items.erase(item);
    }
    return true;
}

SupplyGame::MatchSnapshot SupplyGame::snapshot() const {
    MatchSnapshot state{};
    for (std::size_t i = 0; i < state.size(); ++i) {
        state[i] = {scores[i], captains[i].availableWorkers(), captains[i].storedWorkers(),
                    seedWorkersEarned[i], deliveredItems[i], conservationTotal(static_cast<int>(i) + 1)};
    }
    return state;
}

void SupplyGame::writeDebugEvent(const char* event, double time, const MatchSnapshot& before,
                                 const SupplyCarryItem* item, int team, bool eligible,
                                 bool completed, const char* reason, bool repairedCache, int actingTeam) const {
    std::ostringstream json;
    const char* matchState = isPaused() ? "paused"
        : (time >= SupplyGameConfig::MATCH_END_TIME ? "finished" : "playing");
    json << std::boolalpha << std::setprecision(15) << "{\"event\":" << std::quoted(event)
         << ",\"time\":" << time << ",\"match_state\":" << std::quoted(matchState)
         << ",\"featured\":" << std::quoted(featuredName) << ",\"team\":" << team;
    if (actingTeam != 0) json << ",\"acting_team\":" << actingTeam;
    if (item) {
        json << ",\"item_id\":" << item->id() << ",\"spawn_id\":" << item->spawnId()
             << ",\"item_type\":" << std::quoted(item->name()) << ",\"item_position\":["
             << item->position().x << ',' << item->position().y << "],\"target_base_position\":";
        if (team >= 1 && team <= 2) {
            const Vec2& base = BASE_POSITIONS[team - 1];
            const Vec2 offset = item->position() - base;
            json << '[' << base.x << ',' << base.y << "],\"distance_to_base\":"
                 << std::hypot(offset.x, offset.y);
        } else {
            json << "null,\"distance_to_base\":null";
        }

        json << ",\"required_workers\":" << item->requiredWorkers()
             << ",\"max_workers_per_player\":" << item->maxWorkersPerPlayer()
             << ",\"carry_speed_multiplier\":" << item->carrySpeedMultiplier()
             << ",\"base_points\":" << item->points()
             << ",\"score_radius\":" << SupplyGameConfig::BASE_SCORE_RADIUS
             << ",\"pickup_radius\":" << SupplyGameConfig::BASE_PICKUP_RADIUS
             << ",\"assigned_workers\":[" << item->assignedWorkers(1) << ',' << item->assignedWorkers(2)
             << "],\"carry_owner\":" << item->carryingTeam() << ",\"carry_speed\":" << item->carryingSpeed()
             << ",\"is_moving\":" << item->movedLastUpdate() << ",\"settlement_eligible\":" << eligible
             << ",\"settlement_completed\":" << completed << ",\"item_removed\":" << completed
             << ",\"seed_reward\":" << (completed ? item->workerReward() : 0)
             << ",\"settlement_rejection_reason\":";
        if (reason) json << std::quoted(reason);
        else json << "null";
        json << ",\"spawn_cache_repaired\":" << repairedCache;
    }

    auto writeTeams = [&json](const MatchSnapshot& state) {
        json << '[';
        for (std::size_t i = 0; i < state.size(); ++i) {
            if (i != 0) json << ',';
            const auto& t = state[i];
            json << "{\"score\":" << t.score << ",\"available\":" << t.available
                 << ",\"stored\":" << t.stored << ",\"seed_reward\":" << t.seedReward
                 << ",\"delivered\":" << t.delivered << ",\"total\":" << t.total
                 << ",\"assigned\":" << t.total - t.available - t.stored << '}';
        }
        json << ']';
    };
    json << ",\"teams_before\":";
    writeTeams(before);
    json << ",\"teams\":";
    writeTeams(snapshot());
    json << ",\"live_item_ids\":[";
    for (std::size_t i = 0; i < items.size(); ++i) {
        if (i != 0) json << ',';
        json << items[i].id();
    }
    json << "]}";
    std::fprintf(stderr, "%s\n", json.str().c_str());
}

void SupplyGame::logDelivery(const SupplyCarryItem& item, int team, double time, const char* event,
                             bool eligible, bool completed, const char* reason, bool repairedCache,
                             const MatchSnapshot* before) {
    if (!game.isDebugDraw()) return;

    const std::string state = std::string(event) + std::to_string(team) + (reason ? reason : "");
    auto& previous = lastDeliveryEvents[item.id()];
    if ((std::string_view(event) == "eligible" && previous.eligible) || previous.lastEvent == state) return;

    previous = {state, eligible};
    writeDebugEvent(event, time, before ? *before : snapshot(), &item, team,
                    eligible, completed, reason, repairedCache);
    if (completed) lastDeliveryEvents.erase(item.id());
}

void SupplyGame::logApproach(const SupplyCarryItem& item, double time) {
    if (!game.isDebugDraw()) return;

    constexpr double logDistance = SupplyGameConfig::BASE_SCORE_RADIUS + 32;
    const int team = item.carryingTeam();
    if (team != 0) {
        const Vec2 offset = item.position() - BASE_POSITIONS[team - 1];
        if (std::hypot(offset.x, offset.y) <= logDistance) {
            logDelivery(item, team, time, "approaching", false, false);
            return;
        }
    } else if (lastDeliveryEvents.count(item.id()) != 0) {
        logDelivery(item, 0, time, "stopped", false, false,
                    item.assignedWorkers(1) == item.assignedWorkers(2) ? "tied_workers" : "below_required_workers");
        return;
    }
    lastDeliveryEvents.erase(item.id());
}

void SupplyGame::collectStoredWorkers(double time) {
    for (int i = 0; i < 2; ++i) {
        SupplyCaptain& captain = captains[i];
        const int stored = captain.storedWorkers();
        if (stored == 0) continue;

        const Vec2 offset = captain.position() - BASE_POSITIONS[i];
        constexpr double radius = SupplyGameConfig::BASE_PICKUP_RADIUS;
        if (offset.x * offset.x + offset.y * offset.y > radius * radius) continue;

        const auto before = game.isDebugDraw() ? snapshot() : MatchSnapshot{};
        captain.addAvailableWorkers(stored);
        captain.setStoredWorkers(0);
        if (game.isDebugDraw()) writeDebugEvent("pickup", time, before, nullptr, i + 1);
    }
}

bool SupplyGame::isFeatured(const SupplyCarryItem& item) const {
    return item.points() > 0 && item.workerReward() == 0 && item.name() == featuredName;
}

void SupplyGame::selectFeatured(SupplySpawner::Stock stock) {
    auto candidates = spawner.scoringTypes(stock);
    candidates.erase(std::remove_if(candidates.begin(), candidates.end(), [this](const std::string& name) {
        return std::find(featuredHistory.begin(), featuredHistory.end(), name) != featuredHistory.end();
    }), candidates.end());

    featuredName.clear();
    if (candidates.empty()) return;
    featuredName = candidates[featuredRandom.range(0, static_cast<int>(candidates.size()) - 1)];
    featuredHistory.push_back(featuredName);
}

void SupplyGame::advanceItems(double dt, bool atBoundary, bool atDeadline) {
    struct Delivery {
        std::uint32_t id;
        int team;
        Vec2 previousPosition;
        Vec2 contactPosition;
    };
    std::vector<Delivery> boundaryDeliveries;
    const double tolerance = atBoundary ? CLOCK_TOLERANCE : 0;

    for (auto item = items.begin(); item != items.end();) {
        const auto step = item->planCarry(dt, BASE_POSITIONS[0], BASE_POSITIONS[1],
                                         SupplyGameConfig::BASE_SCORE_RADIUS, tolerance);
        if (step.arrivingTeam == 0) {
            item->applyPosition(step.position);
            logApproach(*item, elapsed + dt);
        } else if (atBoundary && step.arrivalTime >= dt - CLOCK_TOLERANCE) {
            if (atDeadline) {
                item->applyPosition(step.position);
                logDelivery(*item, step.arrivingTeam, elapsed + dt,
                            "rejected", false, false, "match_deadline");
            } else {
                boundaryDeliveries.push_back({item->id(), step.arrivingTeam, item->position(), step.position});
                item->applyPosition(item->position());
            }
        } else {
            const Vec2 previousPosition = item->position();
            item->applyPosition(step.position);
            if (deliverAndErase(item, step.arrivingTeam, elapsed + step.arrivalTime)) continue;
            item->applyPosition(previousPosition, false);
        }
        ++item;
    }

    if (!atBoundary || atDeadline) return;
    // Check the whole queue before using contact positions for spawn clearance.
    std::array<int, 2> reservedRewards{};
    std::array<long long, 2> maximumScores{scores[0], scores[1]};
    for (auto delivery = boundaryDeliveries.begin(); delivery != boundaryDeliveries.end();) {
        auto* item = findItem(delivery->id);
        const int team = delivery->team;
        const int index = team - 1;
        const char* reason = nullptr;
        if (!item || !spawner.owns(*item)) reason = "invalid_spawn_source";
        else if (!fitsSeedReward(team, item->workerReward(), reservedRewards[index])) reason = "seed_reward_capacity";
        const long long possiblePoints = item && item->workerReward() == 0 ? 2LL * item->points() : 0;
        if (!reason && maximumScores[index] + possiblePoints > std::numeric_limits<int>::max()) {
            reason = "score_capacity";
        }
        if (reason) {
            if (item && game.isDebugDraw()) {
                SupplyCarryItem atContact = *item;
                atContact.applyPosition(delivery->contactPosition);
                logDelivery(atContact, team, elapsed + dt, "rejected", true, false, reason);
            }
            delivery = boundaryDeliveries.erase(delivery);
            continue;
        }

        reservedRewards[index] += item->workerReward();
        maximumScores[index] += possiblePoints;
        item->applyPosition(delivery->contactPosition);
        ++delivery;
    }
    const double refreshTime = nextBoundary(elapsed);
    const auto stock = refreshTime == SupplyGameConfig::SECOND_REFRESH_TIME
        ? SupplySpawner::Stock::ExcludeSmallScoring : SupplySpawner::Stock::All;
    const auto beforeRefresh = game.isDebugDraw() ? snapshot() : MatchSnapshot{};
    spawner.replenish(items, stock);
    selectFeatured(stock);
    game.audio().playSfx(REFRESH_SOUND, .8);
    if (game.isDebugDraw()) writeDebugEvent("refresh", refreshTime, beforeRefresh);

    // These deliveries still occupy their spawn points during the refresh.
    for (const Delivery& delivery : boundaryDeliveries) {
        auto item = std::find_if(items.begin(), items.end(), [&delivery](const SupplyCarryItem& candidate) {
            return candidate.id() == delivery.id;
        });
        if (item == items.end()) continue;
        if (!deliverAndErase(item, delivery.team, elapsed + dt)) {
            item->applyPosition(delivery.previousPosition, false);
        }
    }
}

void SupplyGame::handleCarryInput() {
    updateLocks();
    if (game.input().wasPressed(1, Action::Action1)) dispatch(1);
    if (game.input().wasPressed(2, Action::Action1)) dispatch(2);
    if (game.input().wasPressed(1, Action::Action2)
        || game.input().wasKeyPressed(ALLEGRO_KEY_G)) recall(1);
    if (game.input().wasPressed(2, Action::Action2)
        || game.input().wasKeyPressed(ALLEGRO_KEY_FULLSTOP)) recall(2);
}

void SupplyGame::updateGame(double dt) {
    const int before = secondsLeft(SupplyGameConfig::MATCH_END_TIME, elapsed);
    advanceWorld(dt, true);
    if (elapsed >= SupplyGameConfig::MATCH_END_TIME) return;

    const int left = secondsLeft(SupplyGameConfig::MATCH_END_TIME, elapsed);
    if (left > 0 && left < before && left <= SupplyGameConfig::COUNTDOWN_WARNING_SECONDS) {
        game.audio().playSfx(AssetPaths::SFX_SELECT);
    }
}

void SupplyGame::finishMatch() {
    GameResult result;
    result.game = gameId();
    if (scores[0] > scores[1]) result.outcome = Outcome::P1Win;
    else if (scores[1] > scores[0]) result.outcome = Outcome::P2Win;
    result.p1Char = game.session().p1Char;
    result.p2Char = game.session().p2Char;
    result.elapsedSeconds = elapsed;
    result.score = std::max(scores[0], scores[1]);
    result.restartSeed = matchSeed;
    auto pairText = [](const std::array<int, 2>& values) {
        return std::to_string(values[0]) + " : " + std::to_string(values[1]);
    };
    result.stats = {{"Score", pairText(scores)},
                    {"Delivered", pairText(deliveredItems)},
                    {"New workers", pairText(seedWorkersEarned)}};
    if (game.isDebugDraw()) writeDebugEvent("match_finished", elapsed, snapshot());
    finish(result);
}

void SupplyGame::advanceWorld(double dt, bool readCarryInput) {
    if (dt <= 0 || elapsed >= SupplyGameConfig::MATCH_END_TIME) return;

    const double end = std::min(elapsed + dt, SupplyGameConfig::MATCH_END_TIME);
#ifndef NDEBUG
    const std::array<int, 2> totalsBefore{conservationTotal(1), conservationTotal(2)};
    const auto rewardsBefore = seedWorkersEarned;
#endif
    lastUpdateDt = end - elapsed;
    while (elapsed < end) {
        const double boundary = nextBoundary(elapsed);
        const bool atBoundary = end + CLOCK_TOLERANCE >= boundary;
        const double segmentEnd = atBoundary ? boundary : end;
        const double step = segmentEnd - elapsed;
        for (SupplyCaptain& captain : captains) captain.update(step);

        if (readCarryInput && !atBoundary) handleCarryInput();
        const bool atDeadline = segmentEnd == SupplyGameConfig::MATCH_END_TIME;
        advanceItems(step, atBoundary, atDeadline);
        collectStoredWorkers(segmentEnd);

        // Boundary input belongs to the new round. There is no new round at the deadline.
        elapsed = segmentEnd;
        if (readCarryInput && atBoundary && !atDeadline) handleCarryInput();
        readCarryInput = false;
    }
    updateLocks();

#ifndef NDEBUG
    for (int i = 0; i < 2; ++i) {
        assert(conservationTotal(i + 1) - totalsBefore[i] == seedWorkersEarned[i] - rewardsBefore[i]);
    }
#endif

    if (elapsed >= SupplyGameConfig::MATCH_END_TIME) finishMatch();
}

void SupplyGame::drawWorld(int viewer) {
    if (courtyardArt) {
        al_draw_scaled_bitmap(courtyardArt, 0, 0, al_get_bitmap_width(courtyardArt),
                             al_get_bitmap_height(courtyardArt), world.x, world.y, world.w, world.h, 0);
    } else {
        al_draw_filled_rectangle(world.x, world.y, world.right(), world.bottom(), al_map_rgb(69, 107, 78));
    }

    for (int i = 0; i < 2; ++i) {
        const auto accent = minimapTeamColor(i);
        const auto fill = i == 0 ? al_premul_rgba(39, 78, 110, 214) : al_premul_rgba(104, 54, 54, 214);
        const auto& center = BASE_POSITIONS[i];
        constexpr double scoring = SupplyGameConfig::BASE_SCORE_RADIUS;
        constexpr double pickup = SupplyGameConfig::BASE_PICKUP_RADIUS;
        al_draw_filled_circle(center.x, center.y, scoring, fill);
        al_draw_circle(center.x, center.y, scoring, accent, 3);
        al_draw_circle(center.x, center.y, pickup, accent, 1.5);
        for (int j = -2; j <= 2; ++j) {
            al_draw_filled_rectangle(center.x + j * 10 - 2, center.y + 31,
                                     center.x + j * 10 + 2, center.y + 35, accent);
        }
    }

    ALLEGRO_FONT* font = game.resources().font(AssetPaths::FONT_NUMBER, 22);
    char p1BaseText[32];
    char p2BaseText[32];
    std::snprintf(p1BaseText, sizeof(p1BaseText), "P1 Base  %d", captains[0].storedWorkers());
    std::snprintf(p2BaseText, sizeof(p2BaseText), "P2 Base  %d", captains[1].storedWorkers());
    al_draw_text(font, al_map_rgb(255, 255, 255), SupplyGameConfig::P1_BASE_X,
                 SupplyGameConfig::P1_BASE_Y - 12, ALLEGRO_ALIGN_CENTRE, p1BaseText);
    al_draw_text(font, al_map_rgb(255, 255, 255), SupplyGameConfig::P2_BASE_X,
                 SupplyGameConfig::P2_BASE_Y - 12, ALLEGRO_ALIGN_CENTRE, p2BaseText);

    ALLEGRO_FONT* itemFont = game.resources().font(AssetPaths::FONT_NUMBER, 16);
    for (const SupplyCarryItem& item : items) {
        drawSupplyIcon(item, supplyIcons);
        if (isFeatured(item)) drawCrown(item.position());
        const Vec2 position = item.position();
        char itemName[64];
        if (item.workerReward() > 0) {
            std::snprintf(itemName, sizeof(itemName), "%s +%d", item.name().c_str(), item.workerReward());
        } else {
            std::snprintf(itemName, sizeof(itemName), "%s", item.name().c_str());
        }
        const auto nameColor = item.workerReward() > 0 ? al_map_rgb(224, 249, 186) : al_map_rgb(255, 247, 221);
        UiDraw::outlinedText(itemFont, nameColor, al_map_rgb(24, 32, 34), position.x, position.y - 42,
                             ALLEGRO_ALIGN_CENTRE, itemName, 1);

        const int p1Assigned = item.assignedWorkers(1);
        const int p2Assigned = item.assignedWorkers(2);
        char itemText[64];
        if (p1Assigned > 0 && p2Assigned > 0) {
            std::snprintf(itemText, sizeof(itemText), "%d", p1Assigned);
            drawLabel(font, al_map_rgb(100, 170, 255), item.position().x - 30,
                         item.position().y + 24, ALLEGRO_ALIGN_RIGHT, itemText);
            std::snprintf(itemText, sizeof(itemText), ":%d / %d",
                          p2Assigned, item.requiredWorkers());
            drawLabel(font, al_map_rgb(255, 100, 100), item.position().x - 22,
                         item.position().y + 24, 0, itemText);
        } else if (p1Assigned > 0) {
            std::snprintf(itemText, sizeof(itemText), "%d / %d",
                          p1Assigned, item.requiredWorkers());
            drawLabel(font, al_map_rgb(100, 170, 255), item.position().x,
                         item.position().y + 24, ALLEGRO_ALIGN_CENTRE, itemText);
        } else if (p2Assigned > 0) {
            std::snprintf(itemText, sizeof(itemText), "%d / %d",
                          p2Assigned, item.requiredWorkers());
            drawLabel(font, al_map_rgb(255, 100, 100), item.position().x,
                         item.position().y + 24, ALLEGRO_ALIGN_CENTRE, itemText);
        } else {
            std::snprintf(itemText, sizeof(itemText), "0 / %d", item.requiredWorkers());
            drawLabel(font, al_map_rgb(255, 255, 255), item.position().x,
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
    drawAvailableCounts(game.resources().font(AssetPaths::FONT_NUMBER, 16), viewer);

    if (game.isDebugDraw()) {
        al_draw_rectangle(world.x, world.y, world.right(), world.bottom(),
                          al_map_rgb(255, 240, 120), 3);
        for (const SupplyCaptain& captain : captains) {
            const Vec2 pos = captain.position();
            al_draw_rectangle(pos.x - SupplyGameConfig::CAPTAIN_RADIUS,
                              pos.y - SupplyGameConfig::CAPTAIN_RADIUS,
                              pos.x + SupplyGameConfig::CAPTAIN_RADIUS,
                              pos.y + SupplyGameConfig::CAPTAIN_RADIUS,
                              al_map_rgb(255, 255, 255), 2);
        }
    }
}

void SupplyGame::drawAvailableCounts(ALLEGRO_FONT* font, int viewer) const {
    int clipX, clipY, clipW, clipH;
    al_get_clipping_rectangle(&clipX, &clipY, &clipW, &clipH);
    ALLEGRO_TRANSFORM inverse = *al_get_current_transform();
    al_invert_transform(&inverse);
    float left = clipX + 4;
    float top = clipY;
    float safeX = left;
    float safeTop = clipY + HUD_INSET + HUD_HEIGHT + 4;
    float right = clipX + clipW - 4;
    float bottom = clipY + clipH - 4;
    if (game.isDebugDraw()) bottom = std::min(bottom, debugPanelTop(items.size()) - 8);
    al_transform_coordinates(&inverse, &left, &top);
    al_transform_coordinates(&inverse, &safeX, &safeTop);
    al_transform_coordinates(&inverse, &right, &bottom);

    const Rect minimap = minimapBounds(viewer - 1).inflated(4);
    float mapLeft = minimap.x;
    float mapTop = minimap.y;
    float mapRight = minimap.right();
    float mapBottom = minimap.bottom();
    al_transform_coordinates(&inverse, &mapLeft, &mapTop);
    al_transform_coordinates(&inverse, &mapRight, &mapBottom);
    const Rect mapInWorld(mapLeft, mapTop, mapRight - mapLeft, mapBottom - mapTop);
    auto avoidMinimap = [&](Rect& badge) {
        if (badge.overlaps(mapInWorld)) {
            badge.x = viewer == 1 ? mapInWorld.right() : mapInWorld.x - badge.w;
        }
    };

    std::array<std::string, 2> labels;
    std::array<Rect, 2> badges;
    std::array<bool, 2> visible{};
    const double height = al_get_font_line_height(font) + 6;
    if (bottom - height < safeTop) return;
    const Rect view(left, top, right - left, bottom - top);
    constexpr double captainRadius = SupplyGameConfig::CAPTAIN_RADIUS;
    for (std::size_t i = 0; i < captains.size(); ++i) {
        const Vec2 pos = captains[i].position();
        if (!view.inflated(captainRadius).contains(pos.x, pos.y)) continue;

        visible[i] = true;
        labels[i] = std::to_string(captains[i].availableWorkers());
        const double width = al_get_text_width(font, labels[i].c_str()) + 8;
        const double above = pos.y - captainRadius - height - 4;
        const double labelY = above >= safeTop ? above : pos.y + captainRadius + 4;
        badges[i] = Rect(std::clamp(pos.x - width / 2, static_cast<double>(left), right - width),
                         std::clamp(labelY, static_cast<double>(safeTop), bottom - height), width, height);
        avoidMinimap(badges[i]);
    }

    const int own = viewer - 1;
    const int other = 1 - own;
    if (visible[own] && visible[other] && badges[other].overlaps(badges[own])) {
        const double above = badges[own].y - height - 4;
        badges[other].y = above >= safeTop ? above : badges[own].bottom() + 4;
        avoidMinimap(badges[other]);
    }

    const ALLEGRO_COLOR teamColors[] = {al_map_rgb(120, 188, 255), al_map_rgb(255, 146, 146)};
    for (int i : {other, own}) {
        if (!visible[i]) continue;
        const Rect& badge = badges[i];
        al_draw_filled_rectangle(badge.x, badge.y, badge.right(), badge.bottom(), al_map_rgb(19, 26, 32));
        al_draw_text(font, teamColors[i], badge.center().x, badge.y + 3,
                     ALLEGRO_ALIGN_CENTRE, labels[i].c_str());
    }
}

void SupplyGame::drawCarryDebug(ALLEGRO_FONT* font) const {
    constexpr float margin = DEBUG_MARGIN;
    float y = debugPanelTop(items.size());
    const ALLEGRO_COLOR color = al_map_rgb(255, 255, 255);
    al_draw_filled_rectangle(margin, y - 4, Game::SCREEN_W - margin,
                             Game::SCREEN_H - margin, al_map_rgba(10, 14, 18, 225));

    al_draw_textf(font, color, margin + 8, y, 0,
                  "SUPPLY GAME | D9-R2   Build: %s%s   Spawn slots: %d   Active items: %d   Clearance: %.0f",
                  SUPPLY_BUILD_COMMIT, SUPPLY_BUILD_DIRTY ? "+dirty" : "",
                  static_cast<int>(spawner.spawnPointCount()), static_cast<int>(items.size()),
                  SupplyGameConfig::SPAWN_BASE_CLEARANCE);
    al_draw_textf(font, color, margin + 8, y + 20, 0,
                  "%sTime %.2f Seed %u | P1 %.0f,%.0f Lock %u | P2 %.0f,%.0f Lock %u",
                  isPaused() ? "Paused | " : "", elapsed, matchSeed,
                  captains[0].position().x, captains[0].position().y, lockedItemIds[1],
                  captains[1].position().x, captains[1].position().y, lockedItemIds[2]);
    al_draw_textf(font, color, margin + 8, y + 40, 0,
                  "P1 Total %d (+%d Seed)  P2 Total %d (+%d Seed) | Last Recall P%d",
                  conservationTotal(1), seedWorkersEarned[0], conservationTotal(2),
                  seedWorkersEarned[1], lastRecallTeam);
    y += DEBUG_SUMMARY_HEIGHT;
    std::array<const SupplyCarryItem*, DEBUG_MAX_ITEMS> shown{};
    std::size_t count = 0;
    auto include = [&](const SupplyCarryItem& item) {
        if (count < shown.size() && std::find(shown.begin(), shown.end(), &item) == shown.end()) {
            shown[count++] = &item;
        }
    };
    for (const auto& item : items) {
        if (item.id() == lockedItemIds[1] || item.id() == lockedItemIds[2]) include(item);
    }
    for (const auto& item : items) {
        if (item.assignedWorkers(1) != 0 || item.assignedWorkers(2) != 0) include(item);
    }
    for (const auto& item : items) include(item);

    for (std::size_t i = 0; i < count; ++i) {
        const SupplyCarryItem& item = *shown[i];
        const int team = item.carryingTeam();
        const char* owner = team == 0 ? "-" : (team == 1 ? "P1" : "P2");
        const Vec2 pos = item.position();
        char target[48] = "-";
        if (team != 0) {
            const Vec2& base = BASE_POSITIONS[team - 1];
            std::snprintf(target, sizeof(target), "(%.0f, %.0f)", base.x, base.y);
        }

        char line[160];
        std::snprintf(line, sizeof(line),
                      "Item ID %u  %s  W %d  Cap/team %d  Speed x%.2f  Assigned P1/P2 %d/%d",
                      item.id(), item.name().c_str(), item.requiredWorkers(), item.maxWorkersPerPlayer(),
                      item.carrySpeedMultiplier(), item.assignedWorkers(1), item.assignedWorkers(2));
        al_draw_text(font, color, margin + 8, y, 0, line);
        std::snprintf(line, sizeof(line),
                      "Carry Owner %s  Carry Speed %.1f/s  Item Position (%.1f, %.1f)"
                      "  Target Base %s  Is Moving %s",
                      owner, item.carryingSpeed(), pos.x, pos.y, target,
                      elapsed < SupplyGameConfig::MATCH_END_TIME && !isPaused() &&
                          item.movedLastUpdate() ? "Yes" : "No");
        al_draw_text(font, color, margin + 8, y + 20, 0, line);
        y += DEBUG_ROW_HEIGHT;
    }
}

void SupplyGame::drawHud() const {
    const ALLEGRO_COLOR white = al_map_rgb(245, 248, 250);
    const ALLEGRO_COLOR gold = al_map_rgb(255, 215, 90);
    const ALLEGRO_COLOR teamColors[] = {al_map_rgb(120, 188, 255), al_map_rgb(255, 146, 146)};
    ALLEGRO_FONT* scoreFont = game.resources().font(AssetPaths::FONT_NUMBER, 24);
    ALLEGRO_FONT* detailFont = game.resources().font(AssetPaths::FONT_NUMBER, 16);
    constexpr float teamWidth = 220;

    for (int i = 0; i < 2; ++i) {
        const float x = i == 0 ? HUD_INSET : Game::SCREEN_W - HUD_INSET - teamWidth;
        const float center = x + teamWidth / 2;
        drawSupplyPanel(Rect(x, HUD_INSET, teamWidth, HUD_HEIGHT), teamColors[i]);
        al_draw_textf(scoreFont, teamColors[i], center, 22, ALLEGRO_ALIGN_CENTRE,
                      "P%d Score %d", i + 1, scores[i]);
        al_draw_textf(detailFont, white, center, 50, ALLEGRO_ALIGN_CENTRE,
                      "Ready %d   Base %d", captains[i].availableWorkers(), captains[i].storedWorkers());
    }

    const float center = Game::SCREEN_W / 2.0f;
    const int left = secondsLeft(SupplyGameConfig::MATCH_END_TIME, elapsed);
    const bool finalSeconds = left <= SupplyGameConfig::COUNTDOWN_WARNING_SECONDS;
    const ALLEGRO_COLOR clockColor = finalSeconds ? al_map_rgb(255, 154, 99) : white;
    constexpr float clockWidth = 350;
    drawSupplyPanel(Rect(center - clockWidth / 2, HUD_INSET, clockWidth, HUD_HEIGHT), clockColor);
    al_draw_textf(scoreFont, clockColor, center, 21, ALLEGRO_ALIGN_CENTRE,
                  "%02d:%02d", left / 60, left % 60);

    if (elapsed < SupplyGameConfig::SECOND_REFRESH_TIME) {
        const int next = secondsLeft(nextBoundary(elapsed), elapsed);
        if (featuredName.empty()) {
            al_draw_textf(detailFont, gold, center, 50, ALLEGRO_ALIGN_CENTRE,
                          "Refresh %d:%02d", next / 60, next % 60);
        } else {
            al_draw_textf(detailFont, gold, center, 50, ALLEGRO_ALIGN_CENTRE,
                          "%s x2 | Refresh %d:%02d", featuredName.c_str(), next / 60, next % 60);
        }
    } else if (!featuredName.empty()) {
        al_draw_textf(detailFont, gold, center, 50, ALLEGRO_ALIGN_CENTRE,
                      "%s x2", featuredName.c_str());
    }
}

Rect SupplyGame::minimapBounds(int viewer) const {
    const double width = MINIMAP_WIDTH + 2 * MINIMAP_PADDING;
    const double height = MINIMAP_WIDTH * world.h / world.w + 2 * MINIMAP_PADDING;
    const double bottom = game.isDebugDraw() ? debugPanelTop(DEBUG_MAX_ITEMS) : Game::SCREEN_H;
    const double x = viewer == 0 ? HUD_INSET : Game::SCREEN_W - HUD_INSET - width;
    return {x, bottom - HUD_INSET - height, width, height};
}

int SupplyGame::drawMinimap(int viewer) const {
    const Rect panel = minimapBounds(viewer);
    const double scale = MINIMAP_WIDTH / world.w;
    const Rect map(panel.x + MINIMAP_PADDING, panel.y + MINIMAP_PADDING,
                   MINIMAP_WIDTH, world.h * scale);
    const auto project = [&](const Vec2& position) {
        return Vec2(map.x + (position.x - world.x) * scale,
                    map.y + (position.y - world.y) * scale);
    };

    drawSupplyPanel(panel, minimapTeamColor(viewer));
    if (courtyardArt) {
        al_draw_tinted_scaled_bitmap(courtyardArt, al_map_rgb(104, 126, 117),
                                    0, 0, al_get_bitmap_width(courtyardArt), al_get_bitmap_height(courtyardArt),
                                    map.x, map.y, map.w, map.h, 0);
    } else {
        al_draw_filled_rectangle(map.x, map.y, map.right(), map.bottom(), al_map_rgb(43, 65, 53));
    }

    const Rect visible = cameras[viewer].worldView(captains[viewer].position(), world,
                                                  SupplyGameConfig::CAMERA_ZOOM);
    const Vec2 viewStart = project({visible.x, visible.y});
    const Vec2 viewEnd = project({visible.right(), visible.bottom()});
    al_draw_rectangle(viewStart.x, viewStart.y, viewEnd.x, viewEnd.y,
                      al_map_rgb(167, 190, 170), 1);

    for (int i = 0; i < 2; ++i) {
        const Vec2 base = project(BASE_POSITIONS[i]);
        const double radius = SupplyGameConfig::BASE_SCORE_RADIUS * scale;
        al_draw_rectangle(base.x - radius, base.y - radius, base.x + radius, base.y + radius,
                          minimapTeamColor(i), 1.5);
    }

    int markersDrawn = 0;
    for (const auto& item : items) {
        const Vec2 marker = project(item.position());
        const bool giant = item.requiredWorkers() == SupplyGameConfig::GIANT.requiredWorkers;
        const ALLEGRO_COLOR fill = item.workerReward() > 0 ? al_map_rgb(172, 232, 138) :
                                   giant ? al_map_rgb(224, 187, 247) : al_map_rgb(240, 232, 200);
        if (item.workerReward() > 0) {
            al_draw_filled_triangle(marker.x - 3, marker.y, marker.x, marker.y - 3,
                                   marker.x + 3, marker.y, fill);
            al_draw_filled_triangle(marker.x - 3, marker.y, marker.x + 3, marker.y,
                                   marker.x, marker.y + 3, fill);
        } else {
            al_draw_filled_circle(marker.x, marker.y, giant ? 3.5 : 2.5, fill);
        }
        ++markersDrawn;
        if (isFeatured(item)) {
            al_draw_circle(marker.x, marker.y, 4.5, al_map_rgb(255, 215, 90), 1.5);
        }
    }

    // A larger outline keeps both colors visible when the captains overlap.
    for (int i : {1 - viewer, viewer}) {
        const Vec2 captain = project(captains[i].position());
        const double radius = i == viewer ? 3.5 : 5;
        al_draw_filled_circle(captain.x, captain.y, radius, minimapTeamColor(i));
        al_draw_circle(captain.x, captain.y, radius, al_map_rgb(25, 31, 34), 1);
    }

    // Keep the arrows visible even when the dispatching captain is next to the item.
    for (const auto& item : items) {
        const int owner = item.carryingTeam();
        if (owner == 0) continue;

        const Vec2 marker = project(item.position());
        const Vec2 direction = (BASE_POSITIONS[owner - 1] - item.position()).normalized();
        const Vec2 tip = marker + direction * 16;
        const Vec2 neck = tip - direction * 6;
        const Vec2 side(-direction.y * 3.5, direction.x * 3.5);
        const Vec2 start = marker + direction * 6;
        const ALLEGRO_COLOR arrow = minimapTeamColor(owner - 1);
        al_draw_line(start.x, start.y, neck.x, neck.y, arrow, 2);
        al_draw_filled_triangle(tip.x, tip.y, neck.x + side.x, neck.y + side.y,
                                neck.x - side.x, neck.y - side.y, arrow);
    }
    return markersDrawn;
}

void SupplyGame::recordDebugFrame(const std::array<int, 2>& markers) {
    using Config = SupplyGameConfig;
    constexpr double early = .5;
    constexpr double late = 1;
    struct Checkpoint { const char* name; double from; double until; };
    const std::array<Checkpoint, 5> checkpoints{{
        {"initial", 0, 1},
        {"before_60", Config::FIRST_REFRESH_TIME - early, Config::FIRST_REFRESH_TIME},
        {"after_60", Config::FIRST_REFRESH_TIME, Config::FIRST_REFRESH_TIME + late},
        {"before_120", Config::SECOND_REFRESH_TIME - early, Config::SECOND_REFRESH_TIME},
        {"after_120", Config::SECOND_REFRESH_TIME, Config::SECOND_REFRESH_TIME + late}
    }};
    for (std::size_t i = 0; i < checkpoints.size(); ++i) {
        const auto& checkpoint = checkpoints[i];
        if (loggedDebugFrames[i] || elapsed < checkpoint.from || elapsed >= checkpoint.until) continue;
        loggedDebugFrames[i] = true;

        std::string screenshotPath;
        if (const char* dir = std::getenv("SUPPLY_DIAGNOSTICS_DIR"); dir && *dir) {
            if (debugFramePrefix.empty()) {
                const std::string folder = std::string(dir) + '/';
                debugFramePrefix = folder;
                for (unsigned run = 2; al_filename_exists((debugFramePrefix + "initial.png").c_str()); ++run) {
                    debugFramePrefix = folder + "match-" + std::to_string(run) + '-';
                }
            }
            screenshotPath = debugFramePrefix + checkpoint.name + ".png";
        }

        std::ostringstream json;
        json << std::boolalpha << std::setprecision(15)
             << "{\"event\":\"supply_frame\",\"checkpoint\":" << std::quoted(checkpoint.name)
             << ",\"screenshot\":" << std::quoted(screenshotPath)
             << ",\"build_commit\":" << std::quoted(SUPPLY_BUILD_COMMIT)
             << ",\"build_dirty\":" << (SUPPLY_BUILD_DIRTY != 0)
             << ",\"time\":" << elapsed << ",\"match_seed\":" << matchSeed
             << ",\"game_entry_mode\":"
             << std::quoted(game.session().mode == GameMode::Story ? "story" : "free")
             << ",\"launch_mode\":" << std::quoted(game.isScreenshotMode() ? "screenshot" : "normal")
             << ",\"world_dimensions\":[" << world.w << ',' << world.h << ']'
             << ",\"base_positions\":[[" << BASE_POSITIONS[0].x << ',' << BASE_POSITIONS[0].y
             << "],[" << BASE_POSITIONS[1].x << ',' << BASE_POSITIONS[1].y << "]]"
             << ",\"captain_positions\":[[" << captains[0].position().x << ',' << captains[0].position().y
             << "],[" << captains[1].position().x << ',' << captains[1].position().y << "]]"
             << ",\"spawn_clearance\":" << Config::SPAWN_BASE_CLEARANCE
             << ",\"spawn_point_count\":" << spawner.spawnPointCount()
             << ",\"active_item_count\":" << items.size()
             << ",\"minimap_item_marker_count\":[" << markers[0] << ',' << markers[1] << ']'
             << ",\"featured\":" << std::quoted(featuredName) << ",\"items\":[";
        bool first = true;
        for (const auto& item : items) {
            const auto pos = item.position();
            const bool round = item.workerReward() > 0;
            const double body = round && item.requiredWorkers() == Config::SMALL.requiredWorkers
                ? Config::SMALL_SEED_RADIUS : Config::ITEM_HALF_SIZE;
            const double extent = body + Config::ITEM_OUTLINE_WIDTH / 2;
            if (!first) json << ',';
            first = false;

            json << "{\"item_id\":" << item.id() << ",\"spawn_id\":" << item.spawnId()
                 << ",\"item_type\":" << std::quoted(item.name())
                 << ",\"world_position\":[" << pos.x << ',' << pos.y << ']'
                 << ",\"distance_to_p1_base\":" << (pos - BASE_POSITIONS[0]).length()
                 << ",\"distance_to_p2_base\":" << (pos - BASE_POSITIONS[1]).length()
                 << ",\"required_workers\":" << item.requiredWorkers()
                 << ",\"assigned_workers\":[" << item.assignedWorkers(1) << ',' << item.assignedWorkers(2) << ']'
                 << ",\"base_points\":" << item.points() << ",\"worker_reward\":" << item.workerReward()
                 << ",\"footprint\":{\"shape\":" << std::quoted(round ? "circle" : "square")
                 << ",\"half_extent\":" << extent << "}}";
        }
        json << "]}";
        std::fprintf(stderr, "%s\n", json.str().c_str());

        if (!screenshotPath.empty() && !al_save_bitmap(screenshotPath.c_str(), al_get_target_bitmap())) {
            std::fprintf(stderr, "[SupplyGame] Could not save debug frame: %s\n", screenshotPath.c_str());
        }
    }
}

void SupplyGame::drawGame() {
    al_clear_to_color(al_map_rgb(20, 24, 28));

    const ALLEGRO_TRANSFORM screenTransform = *al_get_current_transform();
    int clipX, clipY, clipW, clipH;
    al_get_clipping_rectangle(&clipX, &clipY, &clipW, &clipH);

    for (int i = 0; i < 2; ++i) {
        cameras[i].apply(captains[i].position(), world, SupplyGameConfig::CAMERA_ZOOM);
        drawWorld(i + 1);
    }

    al_use_transform(&screenTransform);
    al_set_clipping_rectangle(clipX, clipY, clipW, clipH);

    const double divider = Game::SCREEN_W / 2.0;
    al_draw_filled_rectangle(divider - 2, 0, divider + 2, Game::SCREEN_H,
                             al_map_rgb(30, 23, 28));

    drawHud();
    const std::array<int, 2> markers{drawMinimap(0), drawMinimap(1)};

    if (game.isDebugDraw()) {
        drawCarryDebug(game.resources().font(AssetPaths::FONT_NUMBER, 16));
        recordDebugFrame(markers);
    }
}
