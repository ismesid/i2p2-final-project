#include "games/fighting/FightingGame.h"

#include "core/AssetPaths.h"
#include "core/Game.h"
#include "ui/UiDraw.h"

#include <allegro5/allegro_primitives.h>

#include <algorithm>
#include <cstdlib>

using namespace FightingConfig;

FightingGame::FightingGame(Game& game) : MiniGame(game, GameId::Fighting), map(FightingMap::lakeside()) {
    // 在建構子就建好第一回合（截圖模式的 --set 會在之後套用，不會被蓋掉）
    startRound();
}

void FightingGame::onEnter() {
    // 對打 BGM 在 F3 加入，先停掉選單音樂
    game.audio().stopBgm();
}

// ───────────────────────── 回合流程 ─────────────────────────

void FightingGame::startRound() {
    ++roundNumber;
    // 每回合重新建立角色：HP、能量、狀態自然回到初始值，不用另外寫重置函式
    const GameSession& s = game.session();
    players[0] = std::make_unique<PlatformCharacter>(1, s.p1Char, game.input(), map);
    players[1] = std::make_unique<PlatformCharacter>(2, s.p2Char, game.input(), map);

    state = RoundState::Intro;
    stateTimer = INTRO_TIME;
    timeLeft = ROUND_TIME;
    overtime = false;
    overtimeBannerTimer = 0;
    hitstopTimer = 0;
    slowmoTimer = 0;
    roundWinner = 0;
    hud.resetRound();
    setControl(false);
}

void FightingGame::setControl(bool enabled) {
    for (auto& p : players) p->setControlEnabled(enabled);
}

void FightingGame::updateGame(double dt) {
    elapsed += dt;
    stateTimer -= dt;

    switch (state) {
    case RoundState::Intro:
        for (auto& p : players) p->update(dt);   // 不能操作，但物理照常（站好在地上）
        if (stateTimer <= 0) {
            state = RoundState::Fighting;
            setControl(true);
        }
        break;

    case RoundState::Fighting:
        updateFighting(dt);
        break;

    case RoundState::RoundOver: {
        // 輸的人繼續往下掉、被打飛的繼續飛；最後一擊的命中停頓與 KO 慢動作在這裡生效
        double worldDt = computeWorldDt(dt);
        for (auto& p : players) p->update(worldDt);
        separateBodies();
        if (stateTimer <= 0) {
            bool someoneWon = wins[0] >= ROUNDS_TO_WIN || wins[1] >= ROUNDS_TO_WIN;
            if (someoneWon || roundNumber >= MAX_ROUNDS) finishMatch();
            else startRound();
        }
        break;
    }
    }

    // 畫面震動：隨機偏移，越接近結束越小
    if (shakeTimer > 0) {
        shakeTimer -= dt;
        double strength = SHAKE_AMOUNT * std::max(0.0, shakeTimer / SHAKE_TIME);
        shakeOffset = Vec2(game.random().real(-strength, strength), game.random().real(-strength, strength));
    } else {
        shakeOffset = Vec2(0, 0);
    }

    hud.update(dt, *players[0], *players[1]);
}

double FightingGame::computeWorldDt(double dt) {
    if (hitstopTimer > 0) {
        hitstopTimer -= dt;
        return 0;   // 命中停頓：角色收到 0 → 只記錄按鍵，不動
    }
    if (slowmoTimer > 0) {
        slowmoTimer -= dt;
        return dt * KO_SLOWMO_SCALE;
    }
    return dt;
}

void FightingGame::startShake() { shakeTimer = SHAKE_TIME; }

void FightingGame::updateFighting(double dt) {
    // 回合計時：命中停頓時照常倒數
    timeLeft -= dt;
    overtimeBannerTimer -= dt;

    double worldDt = computeWorldDt(dt);
    for (auto& p : players) p->update(worldDt);

    if (worldDt > 0) {
        separateBodies();
        checkHits();
    }
    checkRoundEnd();
    if (state == RoundState::Fighting && timeLeft <= 0) onTimeUp();
}

void FightingGame::separateBodies() {
    // 推擠框：兩個角色的身體重疊時，各往外推開一半 → 不能互相穿透
    // （走路撞到對手會慢慢推著對手走，兩人互推則停在原地）
    Rect a = players[0]->bodyRect();
    Rect b = players[1]->bodyRect();
    if (!a.overlaps(b)) return;

    double overlap = std::min(a.right(), b.right()) - std::max(a.x, b.x);
    int dir1 = (a.center().x <= b.center().x) ? -1 : 1;   // P1 往哪邊退（P1 在左 → 往左）
    int dir2 = -dir1;

    // 每個人還能往外退多少：站在平台上的人不會被推出平台邊緣（不然走路就能把人推進湖裡）
    double room1 = pushRoom(*players[0], dir1);
    double room2 = pushRoom(*players[1], dir2);

    // 先各退一半；有人退不動，剩下的由另一個人退
    double move1 = std::min(overlap / 2, room1);
    double move2 = std::min(overlap / 2, room2);
    double rest = overlap - move1 - move2;
    double extra1 = std::min(rest, room1 - move1);
    move1 += extra1;
    move2 += std::min(rest - extra1, room2 - move2);

    Vec2 p1 = players[0]->position();
    Vec2 p2 = players[1]->position();
    players[0]->setPosition(Vec2(p1.x + dir1 * move1, p1.y));
    players[1]->setPosition(Vec2(p2.x + dir2 * move2, p2.y));
}

double FightingGame::pushRoom(const PlatformCharacter& p, int dir) {
    const Platform* below = p.platformBelow();
    if (!below) return 1e9;   // 在空中：可以一直被推
    double edge = (dir < 0) ? below->box.x : below->box.right();
    return std::max(0.0, (edge - p.position().x) * dir);   // 腳底中心到平台邊緣的距離
}

void FightingGame::checkHits() {
    // 先找出「這一幀」雙方各自有沒有打中，全部套用完才判斷勝負
    // （如果 P1 打中就馬上結束回合，P2 同一幀的攻擊會被忽略，互相 KO 的平手就不會發生）
    bool hits[2] = {false, false};
    for (int i = 0; i < 2; ++i) {
        PlatformCharacter& attacker = *players[i];
        PlatformCharacter& defender = *players[1 - i];
        hits[i] = attacker.hasActiveHitbox() && attacker.attackHitbox().overlaps(defender.bodyRect());
    }

    for (int i = 0; i < 2; ++i) {
        if (!hits[i]) continue;
        PlatformCharacter& attacker = *players[i];
        PlatformCharacter& defender = *players[1 - i];
        const AttackData& attack = attacker.currentAttack();

        int hpBefore = defender.hp();
        attacker.markAttackConnected();
        bool blocked = defender.receiveHit(attack, attacker.facingSign());
        damageDealt[i] += hpBefore - defender.hp();

        if (blocked) {
            // 被正面格擋：防守方得到一點能量，攻擊方被往後推開（不會被推出平台）
            defender.addEnergy(ENERGY_WHEN_BLOCK);
            int back = -attacker.facingSign();
            double distance = std::min(GUARD_PUSHBACK, pushRoom(attacker, back));
            Vec2 p = attacker.position();
            attacker.setPosition(Vec2(p.x + back * distance, p.y));
            hitstopTimer = std::max(hitstopTimer, GUARD_HITSTOP);
        } else {
            // 打中：攻擊方（輕攻擊）和被打的一方都累積能量 → 被打的人也有機會翻盤
            attacker.addEnergy(attack.energyOnHit);
            defender.addEnergy(ENERGY_WHEN_HIT);
            hitstopTimer = std::max(hitstopTimer, attack.hitstop);
            if (&attack == &HEAVY_ATTACK) startShake();
        }
    }
}

void FightingGame::checkRoundEnd() {
    // 輸掉回合的條件：HP 歸零、或掉出場外
    bool lost[2];
    for (int i = 0; i < 2; ++i) lost[i] = players[i]->isDead() || map.isOutOfBounds(players[i]->position());

    if (lost[0] && lost[1]) endRound(0);   // 同一幀雙方都輸 → 平手
    else if (lost[0]) endRound(2);
    else if (lost[1]) endRound(1);
}

void FightingGame::onTimeUp() {
    int hp1 = players[0]->hp();
    int hp2 = players[1]->hp();
    if (hp1 != hp2) {
        endRound(hp1 > hp2 ? 1 : 2);
    } else if (!overtime) {
        // HP 相同 → 加賽：不重建角色、不重跑倒數，直接再給 30 秒
        overtime = true;
        timeLeft = OVERTIME_TIME;
        overtimeBannerTimer = 1.0;
    } else {
        endRound(0);   // 加賽完還是一樣 → 平手
    }
}

void FightingGame::endRound(int winner) {
    // KO（HP 歸零）：慢動作＋震動（設計 §9：震動只給重攻擊命中與 KO）
    bool ko = players[0]->isDead() || players[1]->isDead();
    if (ko) {
        slowmoTimer = KO_SLOWMO_TIME;
        startShake();
    }

    state = RoundState::RoundOver;
    stateTimer = ROUND_OVER_TIME;
    roundWinner = winner;
    if (winner != 0) ++wins[winner - 1];
    setControl(false);   // 勝負已定：之後的按鍵無效、也不再判定命中
}

void FightingGame::finishMatch() {
    GameResult r;
    r.game = GameId::Fighting;
    if (wins[0] > wins[1]) r.outcome = Outcome::P1Win;
    else if (wins[1] > wins[0]) r.outcome = Outcome::P2Win;
    else r.outcome = Outcome::Draw;
    r.p1Char = game.session().p1Char;
    r.p2Char = game.session().p2Char;
    r.elapsedSeconds = elapsed;
    r.stats = {{"回合比分", std::to_string(wins[0]) + " : " + std::to_string(wins[1])},
               {"P1 造成傷害", std::to_string(damageDealt[0])},
               {"P2 造成傷害", std::to_string(damageDealt[1])}};
    finish(r);
}

// ───────────────────────── 繪製 ─────────────────────────

void FightingGame::drawGame() {
    // 畫面震動：只移動「場景」（地圖與角色），HUD 不動
    ALLEGRO_TRANSFORM oldTransform, shaken;
    al_copy_transform(&oldTransform, al_get_current_transform());
    al_copy_transform(&shaken, &oldTransform);
    al_translate_transform(&shaken, shakeOffset.x, shakeOffset.y);
    al_use_transform(&shaken);

    map.draw();
    // 出招中的角色最後畫，拳頭才不會被對手蓋住
    bool p1OnTop = players[0]->isAttacking() && !players[1]->isAttacking();
    if (p1OnTop) {
        players[1]->draw();
        players[0]->draw();
    } else {
        players[0]->draw();
        players[1]->draw();
    }

    // 除錯繪製：受擊框（綠）與判定框（紅）
    if (game.isDebugDraw()) {
        for (auto& p : players) {
            Rect b = p->bodyRect();
            al_draw_rectangle(b.x, b.y, b.right(), b.bottom(), al_map_rgb(0, 255, 0), 2);
            if (p->hasActiveHitbox()) {
                Rect h = p->attackHitbox();
                al_draw_rectangle(h.x, h.y, h.right(), h.bottom(), al_map_rgb(255, 0, 0), 2);
            }
        }
    }

    al_use_transform(&oldTransform);

    hud.draw(game.resources(), *players[0], *players[1], wins, timeLeft, overtime);

    // 中央字幕
    if (state == RoundState::Intro) {
        bool showFight = stateTimer < INTRO_TIME / 2;
        std::string sub = (roundNumber == 1) ? map.name() : "";
        hud.drawBanner(game.resources(), showFight ? "FIGHT!" : "ROUND " + std::to_string(roundNumber), sub);
    } else if (state == RoundState::RoundOver) {
        std::string text = (roundWinner == 0) ? "DRAW" : "P" + std::to_string(roundWinner) + " WINS";
        hud.drawBanner(game.resources(), text, "");
    } else if (overtimeBannerTimer > 0) {
        hud.drawBanner(game.resources(), "OVERTIME", "HP 相同，加賽 30 秒");
    }
}

// ───────────────────────── 截圖除錯 ─────────────────────────

void FightingGame::applyDebugOption(const std::string& key, const std::string& value) {
    if (key == "p1hp" || key == "p2hp") {
        PlatformCharacter& p = *players[key == "p1hp" ? 0 : 1];
        int target = std::clamp(std::atoi(value.c_str()), 0, MAX_HP);
        p.takeDamage(p.hp() - target);   // 目標比現在高時 takeDamage 收到負數 → 等於補血
    } else if (key == "p1pos" || key == "p2pos") {
        size_t comma = value.find(',');
        if (comma == std::string::npos) return;
        double x = std::atof(value.substr(0, comma).c_str());
        double y = std::atof(value.substr(comma + 1).c_str());
        players[key == "p1pos" ? 0 : 1]->setPosition(Vec2(x, y));
    } else if (key == "p1energy" || key == "p2energy") {
        // 設成指定值（和 hp 一樣）：算出差值再加
        PlatformCharacter& p = *players[key == "p1energy" ? 0 : 1];
        p.addEnergy(std::atoi(value.c_str()) - p.energy());
    } else if (key == "time") {
        timeLeft = std::atof(value.c_str());
    }
}
