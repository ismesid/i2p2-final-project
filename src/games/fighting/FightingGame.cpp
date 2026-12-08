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

    case RoundState::RoundOver:
        for (auto& p : players) p->update(dt);   // 輸的人繼續往下掉、被打飛的繼續飛
        if (stateTimer <= 0) {
            bool someoneWon = wins[0] >= ROUNDS_TO_WIN || wins[1] >= ROUNDS_TO_WIN;
            if (someoneWon || roundNumber >= MAX_ROUNDS) finishMatch();
            else startRound();
        }
        break;
    }

    hud.update(dt, *players[0], *players[1]);
}

void FightingGame::updateFighting(double dt) {
    // 回合計時：命中停頓時照常倒數
    timeLeft -= dt;
    overtimeBannerTimer -= dt;

    // 命中停頓：角色收到 dt = 0 → 只記錄按鍵（輸入緩衝），位置與計時器都不動
    double worldDt = dt;
    if (hitstopTimer > 0) {
        hitstopTimer -= dt;
        worldDt = 0;
    }
    for (auto& p : players) p->update(worldDt);

    if (worldDt > 0) checkHits();
    checkRoundEnd();
    if (state == RoundState::Fighting && timeLeft <= 0) onTimeUp();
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
        defender.receiveHit(attack, attacker.facingSign());
        damageDealt[i] += hpBefore - defender.hp();
        hitstopTimer = std::max(hitstopTimer, attack.hitstop);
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
        p.takeDamage(p.hp() - std::atoi(value.c_str()));
    } else if (key == "p1pos" || key == "p2pos") {
        size_t comma = value.find(',');
        if (comma == std::string::npos) return;
        double x = std::atof(value.substr(0, comma).c_str());
        double y = std::atof(value.substr(comma + 1).c_str());
        players[key == "p1pos" ? 0 : 1]->setPosition(Vec2(x, y));
    } else if (key == "time") {
        timeLeft = std::atof(value.c_str());
    }
}
