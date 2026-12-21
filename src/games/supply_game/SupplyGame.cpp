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
#include <utility>

#ifndef SUPPLY_BUILD_COMMIT
#define SUPPLY_BUILD_COMMIT "unknown"
#endif
#ifndef SUPPLY_BUILD_DIRTY
#define SUPPLY_BUILD_DIRTY 0
#endif

namespace {
// Allow for accumulated error when adding 60 Hz steps to the elapsed clock.
constexpr double CLOCK_TOLERANCE = 1e-9;
constexpr int FRAMES_PER_SECOND = static_cast<int>(Game::FPS);
constexpr int COUNTDOWN_FRAMES = 3 * FRAMES_PER_SECOND;
constexpr int OPENING_FRAMES = COUNTDOWN_FRAMES + FRAMES_PER_SECOND / 2;
constexpr float HUD_INSET = 16;
constexpr float HUD_HEIGHT = 82;
constexpr float CLOCK_HEIGHT = 38;
constexpr float FEATURED_TOP = HUD_INSET + CLOCK_HEIGHT + 8;
constexpr float FEATURED_HEIGHT = 48;
constexpr float TEAM_PANEL_WIDTH = 282;
constexpr float FEATURED_PANEL_WIDTH = 126;
constexpr double MINIMAP_SCALE = 0.8;
constexpr double MINIMAP_WIDTH = 168 * MINIMAP_SCALE;
constexpr double MINIMAP_PADDING = 8 * MINIMAP_SCALE;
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

ALLEGRO_COLOR hudTeamColor(int player) {
    return player == 0 ? al_map_rgb(90, 160, 255) : al_map_rgb(255, 95, 95);
}

void drawCrown(float x, float y) {
    const auto gold = al_map_rgb(255, 211, 73);
    al_draw_filled_rounded_rectangle(x - 16, y - 4, x + 16, y + 18, 4, 4,
                                    al_premul_rgba(12, 11, 16, 245));
    al_draw_filled_rectangle(x - 10, y + 7, x + 10, y + 12, gold);
    al_draw_filled_rectangle(x - 10, y + 3, x - 6, y + 8, gold);
    al_draw_filled_rectangle(x - 2, y, x + 2, y + 8, gold);
    al_draw_filled_rectangle(x + 6, y + 3, x + 10, y + 8, gold);
    al_draw_filled_rectangle(x - 2, y + 8, x + 2, y + 11, al_map_rgb(172, 106, 57));
}

// Inclusive alpha bounds in the original 144 × 48 supply atlas.
const std::array<std::pair<std::string_view, Rect>, 12> SUPPLY_ART{{
    {SupplyGameConfig::ERASER.name, {4, 5, 17, 16}},
    {SupplyGameConfig::KEY.name, {27, 3, 19, 19}},
    {SupplyGameConfig::HANGER.name, {50, 3, 20, 17}},
    {SupplyGameConfig::NOODLES.name, {75, 4, 19, 16}},
    {SupplyGameConfig::MUG.name, {100, 5, 20, 15}},
    {SupplyGameConfig::HAIR_DRYER.name, {122, 6, 20, 15}},
    {SupplyGameConfig::TEXTBOOK.name, {3, 27, 18, 19}},
    {SupplyGameConfig::BACKPACK.name, {27, 26, 18, 20}},
    {SupplyGameConfig::MATTRESS.name, {50, 27, 20, 19}},
    {SupplyGameConfig::SUITCASE.name, {75, 28, 18, 18}},
    {SupplyGameConfig::SMALL_SEED.name, {101, 26, 15, 21}},
    {SupplyGameConfig::MEDIUM_SEED.name, {123, 26, 19, 22}}
}};

Rect iconSource(std::string_view name) {
    for (const auto& entry : SUPPLY_ART) {
        if (entry.first == name) return entry.second;
    }
    return {};
}

Rect iconBounds(const Rect& source, const Vec2& center, double diameter) {
    const double scale = diameter / std::max(source.w, source.h);
    const double width = source.w * scale;
    const double height = source.h * scale;
    return {center.x - width / 2, center.y - height / 2, width, height};
}

void drawIcon(ALLEGRO_BITMAP* atlas, const Rect& source, const Rect& bounds) {
    al_draw_scaled_bitmap(atlas, source.x, source.y, source.w, source.h,
                          bounds.x, bounds.y, bounds.w, bounds.h, 0);
}

void drawSupplyRules(ResourceManager& resources, const Rect& area, ALLEGRO_BITMAP* atlas) {
    const char* rules[] = {
        "派遣足夠的精靈，將物品搬回基地。",
        "搬運種子可增加精靈，回到基地即可領取。",
        "派遣更多精靈，可搶走對方正在搬運的物品。",
        "王冠物品可獲得雙倍分數。"
    };
    auto* font = resources.font(AssetPaths::FONT_CHINESE, 18);
    const auto gold = al_map_rgb(230, 190, 120);
    UiDraw::panel(area.x, area.y, area.w, area.h, al_premul_rgba(22, 16, 16, 180), gold);
    for (int i = 0; i < 4; ++i) {
        const float x = area.x + (i % 2) * area.w / 2 + 40;
        const float y = area.y + (i / 2 + 0.5) * area.h / 2;
        if (i < 2 && atlas) {
            const auto& supply = i == 0 ? SupplyGameConfig::BACKPACK : SupplyGameConfig::SMALL_SEED;
            const Rect source = iconSource(supply.name);
            drawIcon(atlas, source, iconBounds(source, {x, y}, 38));
        } else if (i == 2) {
            // 兩隊相向派遣
            for (int team = 0; team < 2; ++team) {
                const float side = team == 0 ? -1 : 1;
                const auto color = hudTeamColor(team);
                al_draw_line(x + side * 23, y, x + side * 12, y, color, 6);
                al_draw_filled_triangle(x + side * 13, y - 10, x + side * 13, y + 10,
                                        x + side * 2, y, color);
            }
        } else if (i == 3) {
            drawCrown(x, y - 7);
        }
        al_draw_text(font, al_map_rgb(255, 245, 225), x + 36, y - al_get_font_line_height(font) / 2.0f,
                     ALLEGRO_ALIGN_LEFT, rules[i]);
    }
}

Rect itemArtBounds(const SupplyCarryItem& item, ALLEGRO_BITMAP* atlas, const Rect& source) {
    const Vec2 position = item.position();
    const double diameter = item.artDiameter();
    return atlas && source.w > 0 ? iconBounds(source, position, diameter)
                                : Rect(position.x - diameter / 2, position.y - diameter / 2, diameter, diameter);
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
                              Vec2(SupplyGameConfig::P1_SPAWN_X, SupplyGameConfig::P1_SPAWN_Y)),
               SupplyCaptain(2, game.input(),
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

ControlsSheet SupplyGame::controlsSheet() const {
    ControlsSheet sheet;
    sheet.title = "Dorm Supply Showdown";
    sheet.goal = "三分鐘內將物資搬回基地，分數較高者獲勝！";
    for (auto& rows : sheet.rows) {
        rows = {
            {ControlRow::Style::Pad, {Action::Up, Action::Left, Action::Down, Action::Right}, "Move", "移動"},
            {ControlRow::Style::Keys, {Action::Action1}, "Dispatch", "派遣一隻精靈搬運物品"},
            {ControlRow::Style::Keys, {Action::Action2}, "Recall", "召回選取物品上的己方精靈"}
        };
    }
    sheet.drawRules = [atlas = supplyIcons](ResourceManager& resources, const Rect& area) {
        drawSupplyRules(resources, area, atlas);
    };
    return sheet;
}

void SupplyGame::applyDebugOption(const std::string& key, const std::string& value) {
    if (isPaused()) return;
    if (game.isScreenshotMode() && key == "guide" && value == "1") {
        forceControlsGuide();
        return;
    }
    if (game.isScreenshotMode() && key == "countdown" && value == "0") {
        openingFrame = OPENING_FRAMES + 1;
        return;
    }
    if (key == "demo") {   // 截圖除錯：--set demo=1 直接開啟 Demo 模式（計畫 014）
        game.session().demoMode = (value == "1");
        return;
    }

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
    // MiniGame 只在準備完成、未暫停時呼叫。GO! 第一幀就開始更新世界。
    if (openingFrame <= OPENING_FRAMES) ++openingFrame;
    if (openingFrame <= COUNTDOWN_FRAMES) return;

    // Demo 模式：按 1 → P1 直接獲勝、按 2 → P2 直接獲勝（快速展示結算；開過 Demo 的場次不寫排行榜）
    if (isDemoMode()) {
        InputManager& in = game.input();
        if (in.wasKeyPressed(ALLEGRO_KEY_1) || in.wasKeyPressed(ALLEGRO_KEY_PAD_1)) demoWinner = 1;
        if (in.wasKeyPressed(ALLEGRO_KEY_2) || in.wasKeyPressed(ALLEGRO_KEY_PAD_2)) demoWinner = 2;
        if (demoWinner != 0) {
            finishMatch();
            return;
        }
    }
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
    if (demoWinner != 0) result.outcome = (demoWinner == 1) ? Outcome::P1Win : Outcome::P2Win;   // Demo 指定勝方
    result.p1Char = game.session().p1Char;
    result.p2Char = game.session().p2Char;
    result.elapsedSeconds = elapsed;
    result.score = std::max(scores[0], scores[1]);
    result.restartSeed = matchSeed;
    result.supply = SupplyResult{scores, deliveredItems, seedWorkersEarned};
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
                 SupplyGameConfig::P1_BASE_Y - 58, ALLEGRO_ALIGN_CENTRE, p1BaseText);
    al_draw_text(font, al_map_rgb(255, 255, 255), SupplyGameConfig::P2_BASE_X,
                 SupplyGameConfig::P2_BASE_Y + 40, ALLEGRO_ALIGN_CENTRE, p2BaseText);

    ALLEGRO_FONT* itemFont = game.resources().font(AssetPaths::FONT_NUMBER, 16);
    const int index = viewer - 1;
    const Rect view = cameras[index].worldView(captains[index].position(), world, SupplyGameConfig::CAMERA_ZOOM);
    const Rect visibleWorld = view.inflated(10);
    for (const SupplyCarryItem& item : items) {
        const Vec2 position = item.position();
        const Rect source = iconSource(item.name());
        const Rect bounds = itemArtBounds(item, supplyIcons, source);
        if (!visibleWorld.overlaps(bounds)) continue;
        const bool hasArt = supplyIcons && source.w > 0;
        if (hasArt) {
            al_draw_filled_ellipse(position.x, bounds.bottom() - 1, bounds.w * .44, std::max(4.0, bounds.h * .06),
                                  al_premul_rgba(13, 23, 19, 145));
            drawIcon(supplyIcons, source, bounds);
        } else {
            item.draw();
        }

        const bool p1Locked = lockedItemIds[1] == item.id();
        const bool p2Locked = lockedItemIds[2] == item.id();
        for (int player = 0; player < 2; ++player) {
            if (!(player == 0 ? p1Locked : p2Locked)) continue;
            const Rect frame = bounds.inflated(player == 1 && p1Locked ? 8 : 4);
            al_draw_rectangle(frame.x, frame.y, frame.right(), frame.bottom(), hudTeamColor(player), 2);
        }
    }

    captains[viewer == 1 ? 0 : 1].draw();
    captains[viewer == 1 ? 1 : 0].draw();

    // 數量與王冠最後畫，隊長經過時仍能看見。預留雙方選取框的空間。
    const auto outline = al_map_rgb(15, 10, 20);
    for (const SupplyCarryItem& item : items) {
        const Vec2 position = item.position();
        const Rect bounds = itemArtBounds(item, supplyIcons, iconSource(item.name()));
        if (!visibleWorld.overlaps(bounds.inflated(40))) continue;
        if (isFeatured(item)) drawCrown(position.x, bounds.y - 31);

        const int p1Assigned = item.assignedWorkers(1);
        const int p2Assigned = item.assignedWorkers(2);
        const bool contested = p1Assigned > 0 && p2Assigned > 0;
        const auto white = al_map_rgb(255, 255, 255);
        const std::string p1 = std::to_string(p1Assigned);
        const std::string p2 = std::to_string(p2Assigned);
        const std::string requirement = " / " + std::to_string(item.requiredWorkers());
        const std::string text = (contested ? p1 + ":" + p2 : std::to_string(p1Assigned + p2Assigned)) + requirement;
        const double workersWidth = al_get_text_width(font, text.c_str());
        const float workersX = position.x - workersWidth / 2;
        const float workersY = bounds.bottom() + 15;
        al_draw_filled_rectangle(workersX - 4, workersY - 3, workersX + workersWidth + 4,
                                 workersY + al_get_font_line_height(font) + 3, al_premul_rgba(19, 26, 32, 210));

        if (contested) {
            float x = workersX;
            UiDraw::outlinedText(font, hudTeamColor(0), outline, x, workersY, 0, p1, 1);
            x += al_get_text_width(font, p1.c_str());
            UiDraw::outlinedText(font, white, outline, x, workersY, 0, ":", 1);
            x += al_get_text_width(font, ":");
            UiDraw::outlinedText(font, hudTeamColor(1), outline, x, workersY, 0, p2, 1);
            x += al_get_text_width(font, p2.c_str());
            UiDraw::outlinedText(font, white, outline, x, workersY, 0, requirement, 1);
        } else {
            const auto color = p1Assigned > 0 ? hudTeamColor(0) : p2Assigned > 0 ? hudTeamColor(1) : white;
            UiDraw::outlinedText(font, color, outline, position.x, workersY, ALLEGRO_ALIGN_CENTRE, text, 1);
        }
    }

    drawAvailableCounts(itemFont, viewer, view);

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

void SupplyGame::drawAvailableCounts(ALLEGRO_FONT* font, int viewer, const Rect& view) const {
    const double height = al_get_font_line_height(font) + 6;
    const int own = viewer - 1;
    for (int i : {1 - own, own}) {
        const SupplyCaptain& captain = captains[i];
        const std::string label = std::to_string(captain.availableWorkers());
        const double width = al_get_text_width(font, label.c_str()) + 8;
        const double center = captain.position().x;
        const double headY = captain.position().y - SupplyGameConfig::CAPTAIN_ART_HEIGHT;
        const Rect badge(center - width / 2, headY - height - 5, width, height);
        if (!view.overlaps(badge)) continue;

        al_draw_filled_rectangle(badge.x, badge.y, badge.right(), badge.bottom(), al_map_rgb(19, 26, 32));
        al_draw_text(font, hudTeamColor(i), center, badge.y + 3, ALLEGRO_ALIGN_CENTRE, label.c_str());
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
    const auto white = al_map_rgb(245, 248, 250);
    const auto gold = al_map_rgb(255, 215, 90);
    const auto goldBorder = al_map_rgb(230, 190, 120);
    const auto outline = al_map_rgb(15, 10, 20);
    const auto background = al_premul_rgba(20, 16, 24, 210);
    auto& resources = game.resources();
    auto* nameFont = resources.font(AssetPaths::FONT_CHINESE, 18);
    auto* scoreFont = resources.font(AssetPaths::FONT_NUMBER, 24);
    auto* detailFont = resources.font(AssetPaths::FONT_NUMBER, 16);
    const CharacterId characters[] = {game.session().p1Char, game.session().p2Char};
    constexpr float portraitSize = 48;

    for (int i = 0; i < 2; ++i) {
        const float x = i == 0 ? HUD_INSET : Game::SCREEN_W - HUD_INSET - TEAM_PANEL_WIDTH;
        const auto color = hudTeamColor(i);
        UiDraw::panel(x, HUD_INSET, TEAM_PANEL_WIDTH, HUD_HEIGHT, background, color);

        if (auto* portrait = captains[i].portraitFrame()) {
            const float w = al_get_bitmap_width(portrait);
            const float h = al_get_bitmap_height(portrait) / 2.0f;
            const float scale = portraitSize / std::max(w, h);
            al_draw_scaled_bitmap(portrait, 0, 0, w, h,
                                  x + 9 + (portraitSize - w * scale) / 2,
                                  HUD_INSET + (HUD_HEIGHT - h * scale) / 2, w * scale, h * scale, 0);
        }

        char name[64], score[32], workers[48];
        const auto& character = CharacterInfo::get(characters[i]);
        std::snprintf(name, sizeof(name), "P%d %s", i + 1, character.displayName().c_str());
        std::snprintf(score, sizeof(score), "Score %d", scores[i]);
        std::snprintf(workers, sizeof(workers), "Ready %d   Base %d",
                      captains[i].availableWorkers(), captains[i].storedWorkers());
        const float textX = x + 66;
        UiDraw::outlinedText(nameFont, color, outline, textX, HUD_INSET + 4, 0, name);
        UiDraw::outlinedText(scoreFont, white, outline, textX, HUD_INSET + 27, 0, score);
        UiDraw::outlinedText(detailFont, white, outline, textX, HUD_INSET + 59, 0, workers);
    }

    constexpr float center = Game::SCREEN_W / 2.0f;
    constexpr float clockWidth = 112;
    const int left = secondsLeft(SupplyGameConfig::MATCH_END_TIME, elapsed);
    char clock[16];
    std::snprintf(clock, sizeof(clock), "%02d:%02d", left / 60, left % 60);
    UiDraw::panel(center - clockWidth / 2, HUD_INSET, clockWidth, CLOCK_HEIGHT,
                  background, goldBorder);
    const auto clockColor = left <= SupplyGameConfig::COUNTDOWN_WARNING_SECONDS ? al_map_rgb(255, 184, 87) : gold;
    UiDraw::outlinedText(scoreFont, clockColor, outline, center, HUD_INSET + 6, ALLEGRO_ALIGN_CENTRE, clock);

    if (!featuredName.empty()) {
        const float middle = FEATURED_TOP + FEATURED_HEIGHT / 2;
        UiDraw::panel(center - FEATURED_PANEL_WIDTH / 2, FEATURED_TOP, FEATURED_PANEL_WIDTH, FEATURED_HEIGHT,
                      background, goldBorder);
        drawCrown(center - 39, middle - 7);
        const Rect source = iconSource(featuredName);
        if (supplyIcons && source.w > 0) {
            drawIcon(supplyIcons, source, iconBounds(source, {center, middle}, 34));
        } else {
            const std::string initial = featuredName.substr(0, 1);
            UiDraw::outlinedText(scoreFont, white, outline, center, middle - 13, ALLEGRO_ALIGN_CENTRE, initial);
        }
        const float multiplierX = center + 33;
        al_draw_line(multiplierX - 5, middle - 5, multiplierX + 5, middle + 5, gold, 2);
        al_draw_line(multiplierX - 5, middle + 5, multiplierX + 5, middle - 5, gold, 2);
        UiDraw::outlinedText(scoreFont, gold, outline, multiplierX + 9, middle - 13, 0, "2");
    }
}

void SupplyGame::drawSelectedItemHint(const SupplyCarryItem& item, int team) const {
    constexpr float width = 216;
    constexpr float height = 56;
    const float center = (team - 0.5f) * Game::SCREEN_W / 2;
    const float top = minimapBounds(team - 1).bottom() - height;
    const auto outline = al_map_rgb(15, 10, 20);
    const int workers = item.workerReward();
    const bool seed = workers > 0;
    const long long points = static_cast<long long>(item.points()) * (isFeatured(item) ? 2 : 1);
    const std::string reward = seed ? "+" + std::to_string(workers) + (workers == 1 ? " Worker" : " Workers")
                                    : "+" + std::to_string(points) + " Points";
    const auto rewardColor = seed ? al_map_rgb(172, 232, 138) : al_map_rgb(255, 215, 90);
    auto& resources = game.resources();
    UiDraw::panel(center - width / 2, top, width, height, al_premul_rgba(20, 16, 24, 195), hudTeamColor(team - 1));
    UiDraw::outlinedText(resources.font(AssetPaths::FONT_NUMBER, 16), al_map_rgb(245, 248, 250), outline,
                         center, top + 5, ALLEGRO_ALIGN_CENTRE, item.name(), 1);
    UiDraw::outlinedText(resources.font(AssetPaths::FONT_NUMBER, 22), rewardColor, outline,
                         center, top + 26, ALLEGRO_ALIGN_CENTRE, reward, 1);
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

    UiDraw::panel(panel.x, panel.y, panel.w, panel.h,
                  al_premul_rgba(20, 16, 24, 210), minimapTeamColor(viewer));
    if (courtyardArt) {
        al_draw_tinted_scaled_bitmap(courtyardArt, al_map_rgb(104, 126, 117),
                                    0, 0, al_get_bitmap_width(courtyardArt), al_get_bitmap_height(courtyardArt),
                                    map.x, map.y, map.w, map.h, 0);
    } else {
        al_draw_filled_rectangle(map.x, map.y, map.right(), map.bottom(), al_map_rgb(43, 65, 53));
    }

    const Rect visible = cameras[viewer].worldView(captains[viewer].position(), world,
                                                  SupplyGameConfig::CAMERA_ZOOM);
    const Vec2 viewStart = project({std::max(world.x, visible.x), std::max(world.y, visible.y)});
    const Vec2 viewEnd = project({std::min(world.right(), visible.right()), std::min(world.bottom(), visible.bottom())});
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
            constexpr double radius = 3 * MINIMAP_SCALE;
            al_draw_filled_triangle(marker.x - radius, marker.y, marker.x, marker.y - radius,
                                   marker.x + radius, marker.y, fill);
            al_draw_filled_triangle(marker.x - radius, marker.y, marker.x + radius, marker.y,
                                   marker.x, marker.y + radius, fill);
        } else {
            al_draw_filled_circle(marker.x, marker.y, (giant ? 3.5 : 2.5) * MINIMAP_SCALE, fill);
        }
        ++markersDrawn;
        if (isFeatured(item)) {
            al_draw_circle(marker.x, marker.y, 4.5 * MINIMAP_SCALE, al_map_rgb(255, 215, 90), 1.5);
        }
    }

    // A larger outline keeps both colors visible when the captains overlap.
    for (int i : {1 - viewer, viewer}) {
        const Vec2 captain = project(captains[i].position());
        const double radius = (i == viewer ? 3.5 : 5) * MINIMAP_SCALE;
        al_draw_filled_circle(captain.x, captain.y, radius, minimapTeamColor(i));
        al_draw_circle(captain.x, captain.y, radius, al_map_rgb(25, 31, 34), 1);
    }

    // Keep the arrows visible even when the dispatching captain is next to the item.
    for (const auto& item : items) {
        const int owner = item.carryingTeam();
        if (owner == 0) continue;

        const Vec2 marker = project(item.position());
        const Vec2 direction = (BASE_POSITIONS[owner - 1] - item.position()).normalized();
        const Vec2 tip = marker + direction * (16 * MINIMAP_SCALE);
        const Vec2 neck = tip - direction * (6 * MINIMAP_SCALE);
        const Vec2 side = Vec2(-direction.y, direction.x) * (3.5 * MINIMAP_SCALE);
        const Vec2 start = marker + direction * (6 * MINIMAP_SCALE);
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

void SupplyGame::drawOpening() const {
    if (openingFrame == 0 || openingFrame > OPENING_FRAMES) return;
    const bool go = openingFrame > COUNTDOWN_FRAMES;
    const std::string text = go ? "GO!" : std::to_string(3 - (openingFrame - 1) / FRAMES_PER_SECOND);
    auto* font = game.resources().font(AssetPaths::FONT_NUMBER, 140);
    const auto color = go ? al_map_rgb(104, 255, 116) : al_map_rgb(255, 221, 80);
    UiDraw::outlinedText(font, color, al_map_rgb(0, 0, 0), Game::SCREEN_W / 2.0f,
                         (Game::SCREEN_H - al_get_font_line_height(font)) / 2.0f,
                         ALLEGRO_ALIGN_CENTRE, text, 5);
}

void SupplyGame::drawGame() {
    al_clear_to_color(al_map_rgb(33, 48, 42));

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
    for (int team = 1; team <= 2; ++team) {
        if (lockedItemIds[team] == 0) continue;
        if (const SupplyCarryItem* item = findItem(lockedItemIds[team])) drawSelectedItemHint(*item, team);
    }

    if (game.isDebugDraw()) {
        drawCarryDebug(game.resources().font(AssetPaths::FONT_NUMBER, 16));
        recordDebugFrame(markers);
    }
    drawOpening();
}
