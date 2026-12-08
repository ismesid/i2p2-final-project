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

double distance(const Vec2& a, const Vec2& b) { return (a - b).length(); }

std::string oneDecimal(double value) {
    char text[32];
    std::snprintf(text, sizeof(text), "%.1f", value);
    return text;
}
}  // namespace

CrownGame::CrownGame(Game& game)
    : MiniGame(game, GameId::Crown),
      campusMap(game.resources()),
      players{CrownPlayer(1, game.session().p1Char, game.input(), game.resources(), *this, campusMap.playerSpawn(1)),
              CrownPlayer(2, game.session().p2Char, game.input(), game.resources(), *this, campusMap.playerSpawn(2))},
      snailShell(game.resources(), campusMap.shellSpawnPoint()),
      cameras{CrownCamera(Rect(0, 0, VIEW_WIDTH, Game::SCREEN_H)),
              CrownCamera(Rect(VIEW_WIDTH, 0, VIEW_WIDTH, Game::SCREEN_H))},
      overviewCamera(Rect(0, 0, Game::SCREEN_W, Game::SCREEN_H)),
      hud(game.resources()),
      zoom(CrownConfig::CAMERA_ZOOM),
      countdownTimer(CrownConfig::COUNTDOWN_SECONDS) {}

void CrownGame::onEnter() {
    // 搶蝸牛殼的 BGM 在 M6 接上。
    game.audio().stopBgm();
}

bool CrownGame::isBlocked(const Rect& feet, const TopDownCharacter& /*who*/) const {
    // 「牆」= 地圖牆 + 場上所有木牆（放置者自己也會被擋，同舊作）
    if (campusMap.wallBlocks(feet)) return true;
    for (const auto& wall : woodWalls) {
        if (wall->isAlive() && wall->box().overlaps(feet)) return true;
    }
    return false;
}

CrownPlayer& CrownGame::opponentOf(const CrownPlayer& player) {
    return (&player == &players[0]) ? players[1] : players[0];
}

SnailShell& CrownGame::shell() { return snailShell; }
const CrownMap& CrownGame::map() const { return campusMap; }

WoodWall& CrownGame::addWoodWall(const Vec2& center, const CrownPlayer& owner) {
    ALLEGRO_BITMAP* image = game.resources().bitmap(CrownConfig::WOOD_WALL_IMAGE);
    woodWalls.push_back(std::make_unique<WoodWall>(image, center, owner));
    return *woodWalls.back();
}

void CrownGame::onWoodWallPlaced(WoodWall& wall) {
    CrownPlayer& opponent = opponentOf(wall.owner());
    if (!opponent.feetRect().overlaps(wall.box())) return;
    // 牆直接放在對手身上：推到最近的空位（含木牆的卡牆保險）並暈眩，這面牆之後不再暈他
    opponent.resolveStuck();
    opponent.stun(CrownConfig::WALL_STUN_SECONDS);
    wall.markStunnedOpponent();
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
    } else if (key == "countdown") {
        // countdown=0：跳過開場倒數，直接開始
        if (value == "0") {
            phase = Phase::Playing;
            countdownTimer = 0;
        }
    } else if (key == "holder") {
        // holder=1|2：開局殼直接給該玩家（同撿起，不啟動搶奪冷卻）
        if (value == "1" || value == "2") snailShell.giveTo(players[value == "1" ? 0 : 1]);
    } else if (key == "p1time" || key == "p2time") {
        double seconds;
        if ((input >> seconds) && (input >> std::ws).eof() && std::isfinite(seconds) && seconds >= 0) {
            players[key == "p1time" ? 0 : 1].setHoldTime(seconds);
        }
    }
}

// ---------------- 更新 ----------------

void CrownGame::updateGame(double dt) {
    switch (phase) {
    case Phase::Countdown:
        // 倒數中只算時間，玩家不能動
        countdownTimer -= dt;
        if (countdownTimer <= 0) {
            phase = Phase::Playing;
            goTextTimer = CrownConfig::GO_TEXT_SECONDS;
        }
        break;
    case Phase::Playing:
        updatePlaying(dt);
        break;
    case Phase::WinBanner:
        // 橫幅期間所有東西停住，時間到才進結算
        bannerTimer -= dt;
        if (bannerTimer <= 0) finishGame();
        break;
    }
}

void CrownGame::updatePlaying(double dt) {
    elapsed += dt;
    if (goTextTimer > 0) goTextTimer -= dt;

    // 順序見計畫 002 §3.9：玩家 → 物件 → 互動 → 卡牆保險 → 持有秒數與勝負
    for (CrownPlayer& player : players) player.update(dt);   // 含技能（加速、大招）
    for (auto& wall : woodWalls) wall->update(dt);
    handleShell();
    handleWoodWalls();
    for (CrownPlayer& player : players) player.resolveStuck();
    snailShell.update(dt);
    updateHoldTime(dt);
    removeDeadObjects();
}

void CrownGame::handleShell() {
    // 1. 殼在地上：走到 60 px 內的人撿起（不啟動搶奪冷卻）。
    //    兩人同一幀都在範圍內 → 距離比較近的人撿到（不是固定 P1 優先）
    if (snailShell.isOnGround()) {
        CrownPlayer* picker = nullptr;
        double best = CrownConfig::PICKUP_RANGE;
        for (CrownPlayer& player : players) {
            const double d = distance(player.position(), snailShell.position());
            if (player.canTouchShell() && d < best) {
                picker = &player;
                best = d;
            }
        }
        if (picker) snailShell.giveTo(*picker);
        return;
    }

    // 2. 殼在某人身上：另一人碰到（腳底距離 80 px 內）且冷卻結束 → 搶走
    CrownPlayer& holder = *snailShell.holder();
    CrownPlayer& other = (&holder == &players[0]) ? players[1] : players[0];
    if (!snailShell.canBeStolen() || !other.canTouchShell()) return;
    if (distance(holder.position(), other.position()) >= CrownConfig::STEAL_RANGE) return;

    holder.stun(CrownConfig::STEAL_STUN_SECONDS);
    snailShell.giveTo(other);
    snailShell.startStealCooldown();
}

void CrownGame::handleWoodWalls() {
    // 對手的腳底框往外擴 2 px 後碰到木牆、且這面牆還沒暈過他 → 暈眩 1.5 秒
    for (auto& wall : woodWalls) {
        if (!wall->isAlive() || wall->hasStunnedOpponent()) continue;
        CrownPlayer& opponent = opponentOf(wall->owner());
        if (opponent.feetRect().inflated(CrownConfig::WALL_TOUCH_MARGIN).overlaps(wall->box())) {
            opponent.stun(CrownConfig::WALL_STUN_SECONDS);
            wall->markStunnedOpponent();
        }
    }
}

void CrownGame::removeDeadObjects() {
    // 被 kill() 的木牆（時間到或提早收回）在這一幀最後才移除
    woodWalls.erase(std::remove_if(woodWalls.begin(), woodWalls.end(),
                                   [](const std::unique_ptr<WoodWall>& wall) { return !wall->isAlive(); }),
                    woodWalls.end());
}

void CrownGame::updateHoldTime(double dt) {
    // 持有者每幀累加（暈眩中也算，同舊作）
    if (CrownPlayer* holder = snailShell.holder()) holder->addHoldTime(dt);

    // 兩人都檢查：之後 +5 秒道具可能讓沒持殼的人直接達標
    for (const CrownPlayer& player : players) {
        if (player.holdTime() >= CrownConfig::WIN_HOLD_SECONDS) {
            startWinBanner(player.playerIndex());
            return;
        }
    }
}

void CrownGame::startWinBanner(int player) {
    phase = Phase::WinBanner;
    winner = player;
    bannerTimer = CrownConfig::WIN_BANNER_SECONDS;
}

void CrownGame::finishGame() {
    GameResult r;
    r.game = GameId::Crown;
    r.outcome = (winner == 1) ? Outcome::P1Win : Outcome::P2Win;
    r.p1Char = game.session().p1Char;
    r.p2Char = game.session().p2Char;
    r.elapsedSeconds = elapsed;   // 排行榜「最快獲勝時間」；結算畫面會自己顯示「用時」
    const double win = CrownConfig::WIN_HOLD_SECONDS;
    r.stats = {{"P1 持有秒數", oneDecimal(std::min(players[0].holdTime(), win))},
               {"P2 持有秒數", oneDecimal(std::min(players[1].holdTime(), win))}};
    finish(r);
}

// ---------------- 繪製 ----------------

std::vector<GameObject*> CrownGame::buildDrawOrder(int viewer) {
    std::vector<GameObject*> order;
    for (auto& wall : woodWalls) order.push_back(wall.get());

    // Bob 隱形（004 §3.3）：隱形那半秒，自己這側畫成半透明、對手那側整組不畫
    // （角色、P 標記、暈眩星星、頭上的殼都跟著角色一起處理）。全圖除錯（viewer 0）兩人都畫。
    for (CrownPlayer& player : players) {
        const bool hidden = player.isInHiddenPhase();
        const bool isOwnView = (viewer == 0 || viewer == player.playerIndex());
        if (hidden && !isOwnView) continue;
        player.setAlpha(hidden ? CrownConfig::BOB_SELF_ALPHA : 1.0);
        order.push_back(&player);
        if (snailShell.holder() == &player) order.push_back(&snailShell);
    }
    if (snailShell.isOnGround()) order.push_back(&snailShell);

    std::stable_sort(order.begin(), order.end(),
                     [](const GameObject* a, const GameObject* b) { return a->sortY() < b->sortY(); });
    return order;
}

void CrownGame::drawWorld(int viewer) {
    campusMap.drawGround();

    // 技能自己的畫面（Roachy 範圍圈、Mystery 原點標記）是畫在地上的，所以在地標與角色之前畫
    for (CrownPlayer& player : players) {
        for (int slot = 0; slot < Character::SKILL_SLOTS; ++slot) {
            if (Skill* s = player.skill(slot)) s->draw();
        }
    }

    // 地標已按接地線排好；物件 sortY 在接地線上方（y 較小）就先畫，讓地標蓋住它
    const std::vector<GameObject*> drawOrder = buildDrawOrder(viewer);
    std::size_t next = 0;
    for (const CrownMap::MapImage& prop : campusMap.props()) {
        while (next < drawOrder.size() && drawOrder[next]->sortY() < prop.groundY) drawOrder[next++]->draw();
        prop.draw();
    }
    while (next < drawOrder.size()) drawOrder[next++]->draw();

    if (!game.isDebugDraw()) return;

    campusMap.drawDebug();
    for (const auto& wall : woodWalls) {   // 木牆碰撞框（綠框，和地圖牆同色）
        const Rect& box = wall->box();
        al_draw_rectangle(box.x, box.y, box.right(), box.bottom(), al_map_rgb(60, 255, 120), 3);
    }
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

void CrownGame::drawHud() {
    // 中間的分隔線
    al_draw_filled_rectangle(VIEW_WIDTH - 2, 0, VIEW_WIDTH + 2, Game::SCREEN_H, al_map_rgb(30, 23, 28));
    hud.drawPlayerPanels(players, elapsed);
    hud.drawClock(elapsed);

    if (phase == Phase::Countdown) hud.drawCountdown(countdownTimer);
    else if (phase == Phase::WinBanner) hud.drawWinBanner(winner);
    else if (goTextTimer > 0) hud.drawGoText();
}

void CrownGame::drawGame() {
    al_clear_to_color(al_map_rgb(60, 110, 60));   // 底圖缺檔時就是這片純色草地
    const ALLEGRO_TRANSFORM screenTransform = *al_get_current_transform();
    int clipX, clipY, clipW, clipH;
    al_get_clipping_rectangle(&clipX, &clipY, &clipW, &clipH);

    const Rect& world = campusMap.worldBounds();
    if (showOverview) {
        const double fit = std::min(Game::SCREEN_W / world.w, Game::SCREEN_H / world.h);
        overviewCamera.apply(world.center(), world, fit);
        drawWorld(0);
    } else {
        for (std::size_t i = 0; i < players.size(); ++i) {
            // 鏡頭對準角色圖片中心（腳底往上一點），還原舊版的構圖
            const Vec2 target = players[i].position() - Vec2(0, CrownConfig::CAMERA_TARGET_LIFT);
            cameras[i].apply(target, world, zoom);
            drawWorld(players[i].playerIndex());
        }
    }

    al_use_transform(&screenTransform);
    al_set_clipping_rectangle(clipX, clipY, clipW, clipH);
    if (!showOverview) drawHud();
}
