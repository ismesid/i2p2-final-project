#include "games/crown/CrownGame.h"

#include "core/AssetPaths.h"
#include "core/Game.h"
#include "games/crown/CrownConfig.h"
#include "ui/UiDraw.h"
#include "utils/Random.h"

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
      dogs{Dog(*this, game.resources(), 0), Dog(*this, game.resources(), 1)},
      supervisor(*this, game.resources()),
      cameras{CrownCamera(Rect(0, 0, VIEW_WIDTH, Game::SCREEN_H)),
              CrownCamera(Rect(VIEW_WIDTH, 0, VIEW_WIDTH, Game::SCREEN_H))},
      overviewCamera(Rect(0, 0, Game::SCREEN_W, Game::SCREEN_H)),
      hud(game.resources()),
      zoom(CrownConfig::CAMERA_ZOOM),
      countdownTimer(CrownConfig::COUNTDOWN_SECONDS),
      dogTimer(CrownConfig::DOG_FIRST_DELAY) {
    // 舍監開局站在舊作的 NPC 位置（左上農地，被擋就找最近的空位）
    supervisor.placeAt(findFreeSpot(campusMap.supervisorSpawn(), CrownConfig::SUPERVISOR_FEET_W,
                                    CrownConfig::SUPERVISOR_FEET_H));
}

void CrownGame::onEnter() {
    // 搶蝸牛殼 BGM（重新開始時是同一首，AudioManager 不會重播）
    game.audio().playBgm(CrownConfig::BGM_CROWN);
}

bool CrownGame::isBlocked(const Rect& feet, const TopDownCharacter& who) const {
    // 整個人（再加頭上留的空間）都要在地圖裡，不只腳底：否則走到地圖最上緣時頭會超出地圖、
    // 被畫面上緣切掉（鏡頭不能拍到地圖外面）。舊作也是用全身大小限制玩家位置。
    const double bodyHeight = who.position().y - who.headTopY();
    if (feet.bottom() - bodyHeight - CrownConfig::TOP_HEAD_ROOM < campusMap.worldBounds().y) return true;
    // 「牆」= 地圖牆 + 場上所有木牆（放置者自己也會被擋，同舊作）
    return isAreaBlocked(feet);
}

bool CrownGame::isAreaBlocked(const Rect& area) const {
    if (campusMap.wallBlocks(area)) return true;
    for (const auto& wall : woodWalls) {
        if (wall->isAlive() && wall->box().overlaps(area)) return true;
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
    game.audio().playSfx(CrownConfig::SFX_HIT);
}

Random& CrownGame::random() { return game.random(); }

Vec2 CrownGame::randomDogSpot() {
    const Rect probe(0, 0, CrownConfig::DOG_FEET_W, CrownConfig::DOG_FEET_H);
    for (int i = 0; i < CrownConfig::EDGE_TRIES; ++i) {
        const Vec2 spot = campusMap.randomEdgePoint(random());
        if (!isAreaBlocked(Rect(spot.x - probe.w / 2, spot.y - probe.h, probe.w, probe.h))) return spot;
    }
    return campusMap.shellSpawnPoint();   // 20 次都被擋（幾乎不會發生）：中央草地一定能站
}

void CrownGame::spawnItemNear(const Vec2& pos) {
    // 狗周圍 100 px 內的隨機一點（角度、距離都隨機）
    const double angle = random().real(0, 2 * ALLEGRO_PI);
    const double radius = random().real(0, CrownConfig::ITEM_SPAWN_RADIUS);
    const Vec2 target = pos + Vec2(std::cos(angle), std::sin(angle)) * radius;
    addItemBox(target, ItemEffect::createRandom(random()));
}

void CrownGame::addItemBox(const Vec2& ground, std::unique_ptr<ItemEffect> effect) {
    if (!effect) return;
    ALLEGRO_BITMAP* image = game.resources().bitmap(CrownConfig::ITEM_BOX_IMAGE);
    const double w = al_get_bitmap_width(image) * CrownConfig::ITEM_BOX_DRAW_SCALE;
    const double h = al_get_bitmap_height(image) * CrownConfig::ITEM_BOX_DRAW_SCALE;
    // 落點被牆擋住（例如掉進湖裡或牆裡）→ 找最近的空位，玩家才撿得到
    itemBoxes.push_back(std::make_unique<ItemBox>(image, findFreeSpot(ground, w, h), std::move(effect)));
}

Vec2 CrownGame::findFreeSpot(const Vec2& ground, double w, double h) const {
    // 和玩家卡牆保險同樣的找法：距離 8、16、… 往外一圈一圈找 8 個方向
    auto areaAt = [w, h](const Vec2& p) { return Rect(p.x - w / 2, p.y - h, w, h); };
    if (!isAreaBlocked(areaAt(ground))) return ground;
    const Vec2 directions[8] = {Vec2(1, 0), Vec2(-1, 0), Vec2(0, -1), Vec2(0, 1),
                                Vec2(1, -1).normalized(), Vec2(-1, -1).normalized(),
                                Vec2(1, 1).normalized(), Vec2(-1, 1).normalized()};
    for (int d = CrownConfig::UNSTUCK_STEP; d <= CrownConfig::UNSTUCK_DISTANCE; d += CrownConfig::UNSTUCK_STEP) {
        for (const Vec2& dir : directions) {
            const Vec2 candidate = ground + dir * d;
            if (!isAreaBlocked(areaAt(candidate))) return candidate;
        }
    }
    return ground;
}

void CrownGame::flashHudIcon(const CrownPlayer& player, const char* iconPath) {
    hud.flashIcon(player.playerIndex(), iconPath);
}

CrownPlayer& CrownGame::player(int index) { return players[index == 1 ? 0 : 1]; }

AudioManager& CrownGame::audio() { return game.audio(); }
ResourceManager& CrownGame::resources() { return game.resources(); }

void CrownGame::addEffectSprite(const Vec2& ground, GlowColor glow, const CrownPlayer* owner) {
    // 瞬移光是青色、Mystery 衝刺光是紫色
    const ALLEGRO_COLOR color = (glow == TELEPORT_GLOW) ? al_map_rgb(90, 230, 255) : al_map_rgb(190, 90, 255);
    // 隱形技能期間（不管這一刻是隱形段還是現形段）造成的光效，整段都不讓對手看到，不然隱形就白費了
    const bool secret = owner && owner->effectRemaining(StatusType::Invisible) > 0;
    effectSprites.push_back(std::make_unique<EffectSprite>(ground, color, owner ? owner->playerIndex() : 0, secret));
}

void CrownGame::addSplash(const Vec2& feet, const CrownPlayer& owner) {
    ALLEGRO_BITMAP* image = game.resources().bitmap(CrownConfig::SPLASH_IMAGE);
    for (int i = 0; i < CrownConfig::SPLASH_COUNT; ++i) {
        // 往上半圈的隨機方向（y 向下為正，所以角度取 π～2π 是往上）、速度與壽命也隨機，看起來比較自然
        const double angle = random().real(ALLEGRO_PI, 2 * ALLEGRO_PI);
        const double speed = CrownConfig::SPLASH_SPEED * random().real(0.6, 1.4);
        const Vec2 velocity(std::cos(angle) * speed, std::sin(angle) * speed);
        const double life = CrownConfig::SPLASH_LIFE * random().real(0.7, 1.3);
        splashes.push_back(std::make_unique<SplashParticle>(image, feet, velocity, life, owner.playerIndex()));
    }
}

// ───────────────────────── 開場按鍵說明（計畫 010）─────────────────────────

namespace {
// 大招效果：只講按下去會發生什麼，不寫冷卻等規則
std::string crownUltText(CharacterId id) {
    switch (id) {
    case CharacterId::Student: return "放出木牆擋路，撞到的人暈眩";
    case CharacterId::Roachy: return "把附近的對手吸過來並暈眩";
    case CharacterId::Bob: return "隱形，期間可瞬移兩次";
    case CharacterId::Mystery: return "往前衝刺，再按一次瞬間回到原位";
    }
    return "";
}

std::vector<ControlRow> crownRows(CharacterId id) {
    using Style = ControlRow::Style;
    return {
        {Style::Pad, {Action::Up, Action::Left, Action::Down, Action::Right}, "Move", "移動"},
        {Style::Keys, {Action::Action1}, "Boost", "短時間跑得更快"},
        {Style::Keys, {Action::Action2}, "Ultimate", crownUltText(id)},
        {Style::Keys, {Action::Action3}, "Taunt", "頭上冒出嘲諷表情"},
    };
}
}  // namespace

ControlsSheet CrownGame::controlsSheet() const {
    ControlsSheet sheet;
    sheet.title = "Snail Scramble";
    sheet.goal = "搶到蝸牛殼，累積持有 " + std::to_string(static_cast<int>(CrownConfig::WIN_HOLD_SECONDS)) +
                 " 秒就贏！";
    sheet.rows[0] = crownRows(game.session().p1Char);
    sheet.rows[1] = crownRows(game.session().p2Char);
    return sheet;
}

void CrownGame::applyDebugOption(const std::string& key, const std::string& value) {
    if (key == "guide") {
        if (value == "1") forceControlsGuide();
        return;
    }
    std::istringstream input(value);
    if (key == "view") {
        showOverview = (value == "map");
    } else if (key == "demo") {
        game.session().demoMode = (value == "1");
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
    } else if (key == "stun") {
        // stun=1|2：該玩家暈眩 3 秒（截圖驗收暈眩動畫用，計畫 013）
        if (value == "1" || value == "2") players[value == "1" ? 0 : 1].stun(3);
    } else if (key == "dogdelay") {
        double seconds;
        if ((input >> seconds) && (input >> std::ws).eof() && std::isfinite(seconds) && seconds >= 0) {
            dogTimer = seconds;
        }
    } else if (key == "dogpos") {
        // dogpos=<0|1>,<x>,<y>：第 i 隻狗立刻出現在指定位置
        int index;
        Vec2 point;
        char comma1, comma2;
        if ((input >> index >> comma1 >> point.x >> comma2 >> point.y) && comma1 == ',' && comma2 == ',' &&
            (input >> std::ws).eof() && (index == 0 || index == 1) && std::isfinite(point.x) &&
            std::isfinite(point.y)) {
            dogs[index].appearAt(point);
        }
    } else if (key == "spawnitem") {
        // spawnitem=<0-5>@<x>,<y>：放一個指定效果的道具箱（可重複）
        int type;
        Vec2 point;
        char at, comma;
        if ((input >> type >> at >> point.x >> comma >> point.y) && at == '@' && comma == ',' &&
            (input >> std::ws).eof() && std::isfinite(point.x) && std::isfinite(point.y)) {
            addItemBox(point, ItemEffect::create(type));
        }
    } else if (key == "p1time" || key == "p2time") {
        double seconds;
        if ((input >> seconds) && (input >> std::ws).eof() && std::isfinite(seconds) && seconds >= 0) {
            players[key == "p1time" ? 0 : 1].setHoldTime(seconds);
        }
    } else if (key == "npcpos") {
        // npcpos=<x>,<y>：舍監移到指定位置（世界座標）
        Vec2 point;
        char comma;
        if ((input >> point.x >> comma >> point.y) && comma == ',' && (input >> std::ws).eof() &&
            std::isfinite(point.x) && std::isfinite(point.y)) {
            supervisor.placeAt(point);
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
    // Demo 模式（計畫 014）：在玩家更新「之後」清冷卻；放在前面的話，剛發動的那一幀圖示會閃一下滿冷卻
    if (isDemoMode()) {
        for (CrownPlayer& player : players) player.clearCooldownsForDemo();
        // Demo 時快速展示結算（組員 A 追加）：按 1 → P1 直接獲勝、按 2 → P2 直接獲勝
        // 開過 Demo 的場次本來就不寫排行榜，所以不會污染紀錄
        InputManager& in = game.input();
        int quickWinner = 0;
        if (in.wasKeyPressed(ALLEGRO_KEY_1) || in.wasKeyPressed(ALLEGRO_KEY_PAD_1)) quickWinner = 1;
        if (in.wasKeyPressed(ALLEGRO_KEY_2) || in.wasKeyPressed(ALLEGRO_KEY_PAD_2)) quickWinner = 2;
        if (quickWinner != 0) {
            startWinBanner(quickWinner);
            return;
        }
    }
    updateDogTimer(dt);
    for (Dog& dog : dogs) dog.update(dt);
    supervisor.update(dt);
    for (auto& box : itemBoxes) box->update(dt);
    for (auto& wall : woodWalls) wall->update(dt);
    for (auto& text : floatingTexts) text->update(dt);
    for (auto& sprite : effectSprites) sprite->update(dt);
    for (auto& splash : splashes) splash->update(dt);
    hud.update(dt);
    handleShell();
    handleWoodWalls();
    handleDogs();
    handleItems();
    handleSupervisor();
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
    game.audio().playSfx(CrownConfig::SFX_HIT);
}

void CrownGame::handleWoodWalls() {
    // 對手的腳底框往外擴 2 px 後碰到木牆、且這面牆還沒暈過他 → 暈眩 1.5 秒
    for (auto& wall : woodWalls) {
        if (!wall->isAlive() || wall->hasStunnedOpponent()) continue;
        CrownPlayer& opponent = opponentOf(wall->owner());
        if (opponent.feetRect().inflated(CrownConfig::WALL_TOUCH_MARGIN).overlaps(wall->box())) {
            opponent.stun(CrownConfig::WALL_STUN_SECONDS);
            wall->markStunnedOpponent();
            game.audio().playSfx(CrownConfig::SFX_HIT);
        }
    }
}

void CrownGame::updateDogTimer(double dt) {
    if (dogsReleased) return;
    dogTimer -= dt;
    if (dogTimer <= 0) releaseDogs();
}

void CrownGame::releaseDogs() {
    dogsReleased = true;
    // Dog1 在地圖邊緣隨機點；Dog2 在 Dog1 對地圖中心的點對稱位置（被擋則另取邊緣點）。
    // 已經用 --set dogpos= 放出來的狗不重放。
    if (!dogs[0].hasAppeared()) dogs[0].appearAt(randomDogSpot());
    if (!dogs[1].hasAppeared()) {
        const Vec2 center = campusMap.worldBounds().center();
        const Vec2 mirror = center * 2 - dogs[0].position();
        const Rect area(mirror.x - CrownConfig::DOG_FEET_W / 2, mirror.y - CrownConfig::DOG_FEET_H,
                        CrownConfig::DOG_FEET_W, CrownConfig::DOG_FEET_H);
        dogs[1].appearAt(isAreaBlocked(area) ? randomDogSpot() : mirror);
    }
}

void CrownGame::handleDogs() {
    // 狗的腳底框碰到任一玩家的腳底框 → 狗掉道具箱並消失（一次只算一個人）
    for (Dog& dog : dogs) {
        if (!dog.isPresent()) continue;
        for (CrownPlayer& player : players) {
            if (dog.feetRect().overlaps(player.feetRect())) {
                dog.onTouchPlayer(player);
                break;
            }
        }
    }
}

void CrownGame::handleItems() {
    for (auto& box : itemBoxes) {
        if (!box->isAlive() || !box->canPickUp()) continue;
        // 腳底距離 < 40 px 就撿起；兩人都在範圍內 → 比較近的人撿到（同蝸牛殼）
        CrownPlayer* picker = nullptr;
        double best = CrownConfig::ITEM_PICKUP_RANGE;
        for (CrownPlayer& player : players) {
            const double d = distance(player.position(), box->position());
            if (d < best) {
                picker = &player;
                best = d;
            }
        }
        if (!picker) continue;

        box->kill();
        std::unique_ptr<ItemEffect> effect = box->takeEffect();
        if (!effect) continue;
        // 多型：不管是哪一種道具，都只呼叫 apply()
        effect->apply(*picker, opponentOf(*picker), *this);
        game.audio().playSfx(CrownConfig::SFX_ITEM);

        // 頭上漂浮效果名稱：好事綠字、壞事紅字（瞬移後 picker 已經在新位置）
        const ALLEGRO_COLOR color = effect->isGood() ? al_map_rgb(120, 255, 140) : al_map_rgb(255, 110, 100);
        const Vec2 start(picker->position().x, picker->headTopY() - CrownConfig::FLOAT_TEXT_LIFT);
        ALLEGRO_FONT* font = game.resources().font(AssetPaths::FONT_CHINESE, 24);
        floatingTexts.push_back(
            std::make_unique<FloatingText>(font, effect->name(), start, color, picker->playerIndex()));
    }
}

void CrownGame::handleSupervisor() {
    // 舍監的腳底框碰到「沒暈眩、舍監現在可以碰」的玩家 → 舍監決定怎麼處理（暈眩 2 秒）
    for (CrownPlayer& player : players) {
        if (player.isStunned() || !supervisor.canTouch(player)) continue;
        if (supervisor.feetRect().overlaps(player.feetRect())) {
            supervisor.onTouchPlayer(player);
            return;   // 舍監碰到一個人後自己進入 3 秒冷卻，同一幀不會再碰第二個
        }
    }
}

void CrownGame::removeDeadObjects() {
    // 被 kill() 的物件（木牆時間到或收回、道具箱被撿、文字淡出）在這一幀最後才移除
    auto dead = [](const auto& object) { return !object->isAlive(); };
    woodWalls.erase(std::remove_if(woodWalls.begin(), woodWalls.end(), dead), woodWalls.end());
    itemBoxes.erase(std::remove_if(itemBoxes.begin(), itemBoxes.end(), dead), itemBoxes.end());
    floatingTexts.erase(std::remove_if(floatingTexts.begin(), floatingTexts.end(), dead), floatingTexts.end());
    effectSprites.erase(std::remove_if(effectSprites.begin(), effectSprites.end(), dead), effectSprites.end());
    splashes.erase(std::remove_if(splashes.begin(), splashes.end(), dead), splashes.end());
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
    game.audio().playSfx(CrownConfig::SFX_LAUGH);   // 勝利笑聲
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
    // {P1}／{P2} 會在結算畫面換成角色英文名（ResultScene::statLabel）
    r.stats = {{"{P1} Hold Time", oneDecimal(std::min(players[0].holdTime(), win))},
               {"{P2} Hold Time", oneDecimal(std::min(players[1].holdTime(), win))}};
    finish(r);
}

// ---------------- 繪製 ----------------

std::vector<GameObject*> CrownGame::buildDrawOrder(int viewer) {
    std::vector<GameObject*> order;
    for (auto& wall : woodWalls) order.push_back(wall.get());
    for (auto& box : itemBoxes) order.push_back(box.get());
    for (Dog& dog : dogs) {
        if (dog.isPresent()) order.push_back(&dog);
    }
    order.push_back(&supervisor);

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

bool CrownGame::isHiddenFrom(int ownerIndex, int viewer) const {
    if (ownerIndex == 0 || viewer == 0 || viewer == ownerIndex) return false;
    return players[ownerIndex - 1].isInHiddenPhase();
}

void CrownGame::drawWorld(int viewer) {
    campusMap.drawGround();
    for (const Dog& dog : dogs) dog.drawFootprints();   // 腳印在地面層：畫在所有角色與地標下面

    // 地標已按接地線排好；物件 sortY 在接地線上方（y 較小）就先畫，讓地標蓋住它
    const std::vector<GameObject*> drawOrder = buildDrawOrder(viewer);
    std::size_t next = 0;
    for (const CrownMap::MapImage& prop : campusMap.props()) {
        while (next < drawOrder.size() && drawOrder[next]->sortY() < prop.groundY) drawOrder[next++]->draw();
        prop.draw();
    }
    while (next < drawOrder.size()) drawOrder[next++]->draw();

    // 技能自己的畫面（Roachy 範圍圈、Mystery 原點標記）畫在所有世界物件之上，
    // 不會被圍欄、樹等地標蓋住（M4 試玩回饋）
    for (CrownPlayer& player : players) {
        for (int slot = 0; slot < Character::SKILL_SLOTS; ++slot) {
            if (Skill* s = player.skill(slot)) s->draw();
        }
    }
    // 水花、光效與漂浮文字：Bob 隱形時，他造成的這些東西也不讓對手看到（不暴露位置）。
    // 水花從腳底往上噴，畫在角色後面會被腿蓋住，所以和舊作一樣畫在角色上面
    for (auto& splash : splashes) {
        if (!isHiddenFrom(splash->ownerIndex(), viewer)) splash->draw();
    }
    for (auto& sprite : effectSprites) {
        const bool secretFromViewer = sprite->isSecret() && viewer != 0 && viewer != sprite->ownerIndex();
        if (!secretFromViewer && !isHiddenFrom(sprite->ownerIndex(), viewer)) sprite->draw();
    }
    for (auto& text : floatingTexts) {
        if (!isHiddenFrom(text->ownerIndex(), viewer)) text->draw();
    }

    if (!game.isDebugDraw()) return;

    campusMap.drawDebug();
    for (const auto& wall : woodWalls) {   // 木牆碰撞框（綠框，和地圖牆同色）
        const Rect& box = wall->box();
        al_draw_rectangle(box.x, box.y, box.right(), box.bottom(), al_map_rgb(60, 255, 120), 3);
    }
    ALLEGRO_FONT* font = game.resources().font(AssetPaths::FONT_NUMBER, 16);
    for (const Dog& dog : dogs) {          // 狗的腳底框（橘框）與座標
        if (!dog.isPresent()) continue;
        const Rect feet = dog.feetRect();
        al_draw_rectangle(feet.x, feet.y, feet.right(), feet.bottom(), al_map_rgb(255, 160, 40), 3);
        char coordinate[48];
        std::snprintf(coordinate, sizeof(coordinate), "dog(%.0f,%.0f)", dog.position().x, dog.position().y);
        UiDraw::outlinedText(font, al_map_rgb(255, 200, 90), al_map_rgb(20, 20, 20), dog.position().x,
                             dog.position().y + 4, ALLEGRO_ALIGN_CENTRE, coordinate, 1);
    }
    {   // 舍監的腳底框（橘框）
        const Rect feet = supervisor.feetRect();
        al_draw_rectangle(feet.x, feet.y, feet.right(), feet.bottom(), al_map_rgb(255, 160, 40), 3);
    }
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

bool CrownGame::isUnderHudPanel(int viewer) const {
    // 角色的世界座標框（頭頂到腳底）→ 用目前鏡頭的 transform 換成螢幕座標，再和面板範圍比較
    const Rect panel = CrownHud::panelArea(viewer);
    const ALLEGRO_TRANSFORM* t = al_get_current_transform();
    for (const CrownPlayer& p : players) {
        if (isHiddenFrom(p.playerIndex(), viewer)) continue;   // 隱形中的 Bob 對手本來就看不到
        float left = static_cast<float>(p.position().x - CrownConfig::HUD_SEE_HALF_WIDTH);
        float top = static_cast<float>(p.headTopY());
        float right = static_cast<float>(p.position().x + CrownConfig::HUD_SEE_HALF_WIDTH);
        float bottom = static_cast<float>(p.position().y);
        al_transform_coordinates(t, &left, &top);
        al_transform_coordinates(t, &right, &bottom);
        if (panel.overlaps(Rect(left, top, right - left, bottom - top))) return true;
    }
    return false;
}

void CrownGame::drawHud() {
    // 中間的分隔線
    al_draw_filled_rectangle(VIEW_WIDTH - 2, 0, VIEW_WIDTH + 2, Game::SCREEN_H, al_map_rgb(30, 23, 28));
    hud.drawPlayerPanels(players, elapsed, hudSeeThrough);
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
            // 視野縮小（Blind）：只把中招那一側的鏡頭放大 2 倍，看得到的範圍變小；HUD 之後另外畫，大小不變
            const double viewZoom = players[i].hasEffect(StatusType::Blind) ? zoom * CrownConfig::BLIND_ZOOM : zoom;
            cameras[i].apply(target, world, viewZoom);
            drawWorld(players[i].playerIndex());
            hudSeeThrough[i] = isUnderHudPanel(players[i].playerIndex());
        }
    }

    al_use_transform(&screenTransform);
    al_set_clipping_rectangle(clipX, clipY, clipW, clipH);
    if (!showOverview) drawHud();
}
