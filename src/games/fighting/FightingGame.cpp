#include "games/fighting/FightingGame.h"

#include "core/AssetPaths.h"
#include "core/Game.h"
#include "core/ResourceManager.h"
#include "entities/CharacterInfo.h"
#include "games/fighting/BackstepSkill.h"
#include "games/fighting/BlockBurst.h"
#include "games/fighting/BookThrowSkill.h"
#include "games/fighting/DashStrikeSkill.h"
#include "games/fighting/FlutterSkill.h"
#include "games/fighting/DustPuff.h"
#include "games/fighting/FightingAssets.h"
#include "games/fighting/SwingArc.h"
#include "ui/UiDraw.h"

#include <allegro5/allegro_primitives.h>

#include <algorithm>
#include <cmath>
#include <cstdlib>

using namespace FightingConfig;

int FightingGame::lastMapChoice = FightingGame::MAP_LAKESIDE;

FightingGame::FightingGame(Game& game) : MiniGame(game, GameId::Fighting), map(FightingMap::lakeside()) {
    const GameSession& s = game.session();
    hud.loadArt(game.resources(), s.p1Char, s.p2Char);   // 角色整場不變，HUD 素材進場載入一次
    if (s.mode == GameMode::Story) {
        // 故事模式：固定宿舍頂樓。P1 一律站左、P2 站右（和選角、劇情、HP 條位置一致）
        beginMatch(MAP_ROOFTOP);
    } else {
        // 自由模式：先選地圖，游標停在上次的選擇
        state = RoundState::MapSelect;
        mapCursor = lastMapChoice;
    }
}

void FightingGame::onEnter() {
    // 對打 BGM（選地圖時就開始播）
    game.audio().playBgm(FightingAssets::BGM);   // 暫停時繼續播；結算畫面會自己換音樂
}

// ───────────────────────── 選地圖 ─────────────────────────

void FightingGame::updateMapSelect() {
    InputManager& in = game.input();
    if (in.menuLeft() || in.menuRight()) mapCursor = 1 - mapCursor;   // 只有兩張，左右都是切換
    if (in.menuConfirm()) {
        lastMapChoice = mapCursor;
        beginMatch(mapCursor);
    }
}

void FightingGame::drawMapSelect() {
    // 兩張地圖各縮小 0.4 倍畫在卡片裡（直接呼叫 FightingMap 的繪製，不用另外做預覽圖）
    // 預覽跟遊戲中一樣分兩段畫：背景（螢幕座標）縮 0.4；平台（世界座標）縮 0.4 × WORLD_VIEW_SCALE，剛好塞滿卡片
    static FightingMap previews[2] = {FightingMap::lakeside(), FightingMap::rooftop()};
    static bool previewsLoaded = false;
    ResourceManager& res = game.resources();
    if (!previewsLoaded) {
        for (FightingMap& m : previews) m.loadArt(res);   // 圖片只解析一次
        previewsLoaded = true;
    }
    const float scale = 0.4f;
    const float cardW = Game::SCREEN_W * scale;
    const float cardH = Game::SCREEN_H * scale;
    const float cardY = 190;
    const float gap = 80;
    const float startX = (Game::SCREEN_W - cardW * 2 - gap) / 2;
    const ALLEGRO_COLOR black = al_map_rgb(0, 0, 0);

    al_clear_to_color(al_map_rgb(30, 32, 48));
    UiDraw::outlinedText(res.font(AssetPaths::FONT_CHINESE, 48), al_map_rgb(255, 235, 120), black,
                         Game::SCREEN_W / 2.0f, 70, ALLEGRO_ALIGN_CENTRE, "選擇地圖", 3);

    for (int i = 0; i < 2; ++i) {
        float x = startX + i * (cardW + gap);
        ALLEGRO_TRANSFORM old, t;
        al_copy_transform(&old, al_get_current_transform());
        al_set_clipping_rectangle(static_cast<int>(x), static_cast<int>(cardY), static_cast<int>(cardW),
                                  static_cast<int>(cardH));   // 平台圖畫得比世界底邊多一點，不要超出卡片
        al_identity_transform(&t);
        al_scale_transform(&t, scale, scale);
        al_translate_transform(&t, x, cardY);
        al_compose_transform(&t, &old);
        al_use_transform(&t);
        previews[i].drawBackground(res);
        al_identity_transform(&t);
        al_scale_transform(&t, scale * static_cast<float>(WORLD_VIEW_SCALE), scale * static_cast<float>(WORLD_VIEW_SCALE));
        al_translate_transform(&t, x, cardY);
        al_compose_transform(&t, &old);
        al_use_transform(&t);
        previews[i].drawPlatforms(res);
        al_use_transform(&old);
        al_set_clipping_rectangle(0, 0, Game::SCREEN_W, Game::SCREEN_H);

        bool selected = (i == mapCursor);
        ALLEGRO_COLOR border = selected ? al_map_rgb(255, 215, 70) : al_map_rgb(120, 120, 130);
        al_draw_rectangle(x, cardY, x + cardW, cardY + cardH, border, selected ? 6 : 2);
        UiDraw::outlinedText(res.font(AssetPaths::FONT_CHINESE, 34), selected ? al_map_rgb(255, 235, 120)
                                                                               : al_map_rgb(200, 200, 200),
                             black, x + cardW / 2, cardY + cardH + 18, ALLEGRO_ALIGN_CENTRE, previews[i].name(), 2);
    }

    UiDraw::outlinedText(res.font(AssetPaths::FONT_CHINESE, 26), al_map_rgb(230, 230, 230), black,
                         Game::SCREEN_W / 2.0f, Game::SCREEN_H - 90, ALLEGRO_ALIGN_CENTRE,
                         "A / D 或 ← / → 選擇　　F / , 確認", 2);
}

// ───────────────────────── 回合流程 ─────────────────────────

void FightingGame::beginMatch(int index) {
    mapIndex = index;
    // 先換地圖、再由 startRound 立刻重建角色：舊角色記的「站在哪塊平台」指向舊地圖，之後不會再被用到
    map = (index == MAP_ROOFTOP) ? FightingMap::rooftop() : FightingMap::lakeside();
    map.loadArt(game.resources());   // 平台與裝飾圖（缺檔就退回舊圖塊）
    roundNumber = 0;
    wins[0] = wins[1] = 0;
    damageDealt[0] = damageDealt[1] = 0;
    elapsed = 0;
    startRound();
}

void FightingGame::startRound() {
    ++roundNumber;
    map.reset();            // 吊籃回到起點
    projectiles.clear();    // 上一回合的飛行道具清掉
    effects.clear();
    cutIn.reset();
    pendingUltimate = -1;
    ultimatePierce[0] = ultimatePierce[1] = false;   // 每回合乾淨開始

    // 每回合重新建立角色：HP、能量、技能冷卻自然回到初始值，不用另外寫重置函式
    const GameSession& s = game.session();
    players[0] = std::make_unique<PlatformCharacter>(1, s.p1Char, game.input(), map, *this);
    players[1] = std::make_unique<PlatformCharacter>(2, s.p2Char, game.input(), map, *this);
    for (int i = 0; i < 2; ++i) {
        if (!sprites[i]) sprites[i] = std::make_unique<FighterSprites>(game.resources(), players[i]->characterId());
        players[i]->setSprites(sprites[i].get());
    }
    for (auto& p : players) p->installSkill(createSkill(*p));

    state = RoundState::Intro;
    stateTimer = INTRO_TIME;
    timeLeft = ROUND_TIME;
    overtime = false;
    overtimeBannerTimer = 0;
    hitstopTimer = 0;
    slowmoTimer = 0;
    roundWinner = 0;
    hud.resetRound();
    game.audio().playSfx(FightingAssets::SFX_ROUND);
    setControl(false);
}

std::unique_ptr<Skill> FightingGame::createSkill(PlatformCharacter& p) {
    // 依角色建立不同的 Skill 子類別；之後角色只透過 Skill 介面使用（多型）
    double cd = moveSetFor(p.characterId()).skillCooldown;
    switch (p.characterId()) {
    case CharacterId::Student: return std::make_unique<BookThrowSkill>(p, cd);
    case CharacterId::Roachy: return std::make_unique<FlutterSkill>(p, cd);
    case CharacterId::Bob: return std::make_unique<BackstepSkill>(p, cd);
    case CharacterId::Mystery:
    default: return std::make_unique<DashStrikeSkill>(p, cd);
    }
}

void FightingGame::setControl(bool enabled) {
    for (auto& p : players) p->setControlEnabled(enabled);
}

void FightingGame::updateGame(double dt) {
    if (state == RoundState::MapSelect) {
        updateMapSelect();   // 角色還沒建立，下面都不用跑
        return;
    }
    if (cutIn) {
        updateCutIn(dt);     // 大招演出中：全場凍結（連整場計時、震動、特效、HUD 都停），只跑演出
        return;
    }

    elapsed += dt;
    stateTimer -= dt;

    switch (state) {
    case RoundState::MapSelect:
        break;

    case RoundState::Intro:
        updateWorld(dt);   // 不能操作，但物理照常（站好在地上、吊籃照樣移動）
        if (stateTimer <= 0) {
            state = RoundState::Fighting;
            setControl(true);
            game.audio().playSfx(FightingAssets::SFX_GO);
        }
        break;

    case RoundState::Fighting:
        updateFighting(dt);
        break;

    case RoundState::RoundOver: {
        // 輸的人繼續往下掉、被打飛的繼續飛；最後一擊的命中停頓與 KO 慢動作在這裡生效
        updateWorld(computeWorldDt(dt));
        separateBodies();
        removeDeadProjectiles();   // 飛行道具繼續飛，但不再判定命中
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

    // 特效用真實時間：命中停頓時畫面凍結，火花照樣綻開 → 打擊感更強
    for (auto& e : effects) e->update(dt);
    effects.erase(std::remove_if(effects.begin(), effects.end(),
                                 [](const std::unique_ptr<GameObject>& e) { return !e->isAlive(); }),
                  effects.end());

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

void FightingGame::updateWorld(double worldDt) {
    // 順序很重要：①先移動平台（記下這一幀位移）→ ②角色（站在吊籃上的人加上同樣位移）→ ③飛行道具
    // 命中停頓時 worldDt = 0，平台、角色、飛行道具一起凍結
    map.update(worldDt);
    for (auto& p : players) p->update(worldDt);
    for (auto& proj : projectiles) proj->update(worldDt);
    // 角色這一幀的動作事件 → 播音效（音效集中在這裡播，角色類別不用知道音效）
    for (auto& p : players) {
        if (p->jumpedThisFrame()) game.audio().playSfx(FightingAssets::SFX_JUMP, 0.6);
        // 地面起跳、落地：腳邊左右各一團灰塵（二段跳在空中，不冒灰塵）
        if (p->groundJumpedThisFrame() || p->landedThisFrame()) {
            bool big = p->landedThisFrame();
            effects.push_back(std::make_unique<DustPuff>(p->position(), -1, big));
            effects.push_back(std::make_unique<DustPuff>(p->position(), 1, big));
        }
        if (p->swungThisFrame()) {
            game.audio().playSfx(FightingAssets::SFX_WHOOSH, 0.7);
            // 近戰揮擊範圍特效：月牙大小＝判定框（衝刺有自己的殘影，不畫）
            if (!p->isDashing()) {
                effects.push_back(std::make_unique<SwingArc>(game.resources(), *p, p->isUsingHeavy()));
            }
        }
    }
    // Demo 模式（計畫 014）：角色更新之後補滿能量、清冷卻。Intro、Fighting、RoundOver 都會經過這裡；
    // 大招演出期間不會呼叫 updateWorld()，自然跳過。選地圖時角色還沒建立，所以先檢查
    if (isDemoMode() && players[0] && players[1]) {
        for (auto& p : players) p->refillForDemo();
    }
}

void FightingGame::onDemoModeChanged(bool on) {
    if (on || !players[0] || !players[1]) return;   // 選地圖畫面（還沒有角色）關掉 Demo：什麼都不用做
    for (auto& p : players) p->clearEnergyForDemoEnd();
}

void FightingGame::updateFighting(double dt) {
    // 回合計時：命中停頓時照常倒數
    timeLeft -= dt;
    overtimeBannerTimer -= dt;

    double worldDt = computeWorldDt(dt);
    updateWorld(worldDt);

    if (worldDt > 0) {
        separateBodies();
        checkHits();
        checkProjectileHits();
    }
    removeDeadProjectiles();
    checkRoundEnd();
    if (state == RoundState::Fighting && timeLeft <= 0) onTimeUp();
    checkUltimateEvents();   // 放在最後：這一幀的命中、勝負都算完，才決定要不要播大招
}

// ───────────────────────── 大招演出（計畫 011）─────────────────────────

void FightingGame::checkUltimateEvents() {
    if (state != RoundState::Fighting) return;   // 回合已經結束 → 不播
    for (int i = 0; i < 2; ++i) {
        PlatformCharacter& p = *players[i];
        // 同一幀發動、又被打中（重攻擊被中斷）→ 不播
        if (!p.ultimateStartedThisFrame() || !p.isInHeavyStartup()) continue;
        // 格擋規則：凍結「之前」對手就在格擋才擋得住；凍結後才按 → 這次大招無視格擋
        ultimatePierce[i] = !players[1 - i]->isGuarding();
        if (!cutIn) startCutIn(i);
        else pendingUltimate = i;   // 兩人同一幀發動：另一個人排隊
    }
}

void FightingGame::startCutIn(int i) {
    PlatformCharacter& p = *players[i];
    cutIn = UltimateCutIn::create(p.characterId(), game.resources(), p.facingSign() < 0);
    cutInPlayer = i;
    p.setUltimatePose(0);
    // 震動在凍結時直接結束（不然整個演出期間畫面都歪在同一個位置）
    shakeTimer = 0;
    shakeOffset = Vec2(0, 0);
    // 全場凍結的同時「哦～」（只播這一個，不和重擊聲疊在一起，才聽得清楚）
    game.audio().playSfx(FightingAssets::SFX_ULTIMATE_OH, 1.0);
}

void FightingGame::updateCutIn(double dt) {
    cutIn->update(dt);
    PlatformCharacter& p = *players[cutInPlayer];
    p.setUltimatePose(cutIn->inWindup() ? cutIn->windupProgress() : -1);
    if (!cutIn->isFinished()) return;

    // 演出結束：恢復戰鬥（重攻擊從前搖開始照常進行）；有人排隊就接著播他的
    p.setUltimatePose(-1);
    cutIn.reset();
    game.audio().playSfx(FightingAssets::SFX_WHOOSH, 0.8);
    if (pendingUltimate >= 0) {
        int next = pendingUltimate;
        pendingUltimate = -1;
        startCutIn(next);
    }
}

void FightingGame::drawWindupLayer() {
    PlatformCharacter& a = *players[cutInPlayer];
    PlatformCharacter& d = *players[1 - cutInPlayer];
    cutIn->drawWindupBackdrop();   // 全螢幕幾乎壓黑（連 HUD 一起），其他東西都看不太到

    // 鏡頭拉近：0.15 秒內以發動者身體中心為定點放大 ULT_WINDUP_ZOOM 倍
    // 角色留在原地（不會被拉到畫面中間），只有鏡頭往他身上推近
    // 這一層裡的角色、聚光燈、特效都是世界座標 → 先套世界縮放（世界 → 螢幕），
    // 再以「身體中心在螢幕上的位置」為定點放大：移到原點 → 放大 → 移回原位置，最後接上原本的轉換
    double z = 1 - std::pow(1 - std::min(1.0, cutIn->windupElapsed() / 0.15), 3);   // 先快後慢
    const float viewScale = static_cast<float>(WORLD_VIEW_SCALE);
    Vec2 focus(a.position().x, a.position().y - 60);   // 身體中心（世界座標，腳底往上 60 px）
    const float focusX = static_cast<float>(focus.x) * viewScale;   // 同一點在螢幕上的位置
    const float focusY = static_cast<float>(focus.y) * viewScale;
    double zoom = 1 + (ULT_WINDUP_ZOOM - 1) * z;
    ALLEGRO_TRANSFORM old, cam;
    al_copy_transform(&old, al_get_current_transform());
    al_identity_transform(&cam);
    al_scale_transform(&cam, viewScale, viewScale);
    al_translate_transform(&cam, -focusX, -focusY);
    al_scale_transform(&cam, static_cast<float>(zoom), static_cast<float>(zoom));
    al_translate_transform(&cam, focusX, focusY);
    al_compose_transform(&cam, &old);
    al_use_transform(&cam);

    cutIn->drawWindupSpotlight(a.position());   // 腳下聚光燈
    // 對手凍結前就在格擋、而且面向發動者 → 對手也被照亮、防守部位亮冰藍色，告訴玩家「這招擋得住」
    // （背對時格擋無效，所以不亮）
    int towardAttacker = (a.position().x > d.position().x) ? 1 : -1;
    if (!ultimatePierce[cutInPlayer] && d.facingSign() == towardAttacker) {
        d.draw();
        d.drawGuardGlint(al_map_rgb(150, 220, 255), 4);
    }
    a.draw();   // 發動者畫在遮罩上面，維持原色
    cutIn->drawWindupEffects(a.position(), a.facingSign());

    al_use_transform(&old);
}

void FightingGame::drawHeavyTelegraph(const PlatformCharacter& p) {
    // 每 0.1 秒閃一次（透明度 95% ↔ 55%）
    float a = (static_cast<int>(elapsed / 0.1) % 2 == 0) ? 0.95f : 0.55f;
    ALLEGRO_COLOR tint = al_map_rgba_f(a, a, a, a);
    ResourceManager& res = game.resources();

    if (p.currentKind() == AttackKind::Shoot) {
        // Bob：答案卡瞄準線，從箭射出的位置往前拼到射程盡頭（起點＋中段重複＋筆尖）
        ALLEGRO_BITMAP* parts[3];
        for (int i = 0; i < 3; ++i) parts[i] = res.bitmap(std::string(FightingAssets::FX_BOB_AIM) + std::to_string(i) + ".png");
        if (!parts[0] || !parts[1] || !parts[2]) return;   // 防呆（ResourceManager 缺圖時會給洋紅色替代圖）
        const float TILE_W = 24, TILE_H = 10;   // 原生 12×5，放大 2 倍
        int tiles = static_cast<int>(ARROW_RANGE / TILE_W);
        int dir = p.facingSign();
        float startX = static_cast<float>(p.position().x + dir * BODY_W / 2);
        float y = static_cast<float>(p.position().y - BODY_H * 0.6 - TILE_H / 2);   // 和箭同高（胸口）
        for (int i = 0; i < tiles; ++i) {
            ALLEGRO_BITMAP* bmp = (i == 0) ? parts[0] : (i == tiles - 1 ? parts[2] : parts[1]);
            float x = (dir > 0) ? startX + i * TILE_W : startX - (i + 1) * TILE_W;
            al_draw_tinted_scaled_bitmap(bmp, tint, 0, 0, al_get_bitmap_width(bmp), al_get_bitmap_height(bmp), x, y,
                                         TILE_W, TILE_H,
                                         dir < 0 ? ALLEGRO_FLIP_HORIZONTAL : 0);
        }
        return;
    }

    // 近戰／拉人：角色專屬的預告框，縮放到剛好等於判定框
    ALLEGRO_BITMAP* warn = res.bitmap(std::string(FightingAssets::FX_PREFIX) +
                                      CharacterInfo::get(p.characterId()).key() + "_warn.png");
    if (!warn) return;
    Rect r = p.attackHitbox();
    // Mystery 的框中間有問號，翻轉會變成反向問號 → 不翻（框本身左右對稱）
    bool flip = p.facingSign() < 0 && p.characterId() != CharacterId::Mystery;
    al_draw_tinted_scaled_bitmap(warn, tint, 0, 0, al_get_bitmap_width(warn), al_get_bitmap_height(warn), r.x, r.y,
                                 r.w, r.h, flip ? ALLEGRO_FLIP_HORIZONTAL : 0);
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
    double edge = (dir < 0) ? below->box.x : below->box.right();   // 移動平台用「目前」位置
    return std::max(0.0, (edge - p.position().x) * dir);   // 腳底中心到平台邊緣的距離
}

bool FightingGame::applyHit(int i, const AttackData& attack, int direction, const Vec2& where, bool canBlock) {
    // 近戰與飛行道具共用：扣血、能量、命中停頓、震動、火花、音效
    PlatformCharacter& attacker = *players[i];
    PlatformCharacter& defender = *players[1 - i];

    int hpBefore = defender.hp();
    bool blocked = defender.receiveHit(attack, direction, canBlock);
    damageDealt[i] += hpBefore - defender.hp();

    if (blocked) {
        defender.addEnergy(ENERGY_WHEN_BLOCK);   // 擋下也有一點能量
        hitstopTimer = std::max(hitstopTimer, GUARD_HITSTOP);
        game.audio().playSfx(FightingAssets::SFX_GUARD);
        // 格擋特效：在防守部位依角色爆開（紙片、甲殼碎光、木屑、「!」）
        effects.push_back(std::make_unique<BlockBurst>(defender.characterId(), defender.guardAnchor(),
                                                        defender.facingSign()));
    } else {
        // 打中：攻擊方和被打的一方都累積能量 → 被打的人也有機會翻盤
        attacker.addEnergy(attack.energyOnHit);
        defender.addEnergy(ENERGY_WHEN_HIT);
        hitstopTimer = std::max(hitstopTimer, attack.hitstop);
        if (attack.shakeOnHit) startShake();
        game.audio().playSfx(attack.shakeOnHit ? FightingAssets::SFX_HIT_HEAVY : FightingAssets::SFX_HIT_LIGHT);
        effects.push_back(std::make_unique<HitSpark>(game.resources(), where, attack.shakeOnHit));
    }
    return blocked;
}

void FightingGame::checkHits() {
    // 先找出「這一幀」雙方各自有沒有打中，全部套用完才判斷勝負
    // （如果 P1 打中就馬上結束回合，P2 同一幀的攻擊會被忽略，互相 KO 的平手就不會發生）
    // 第一圈同時「記下雙方用什麼招打中」：第二圈套用 P1 的命中時，P2 被打會中斷自己的招式（例如衝刺），
    // 如果第二圈才去讀 P2 的招式，就會讀到錯的資料
    bool hits[2] = {false, false};
    const AttackData* attacks[2] = {nullptr, nullptr};
    AttackKind kinds[2] = {AttackKind::Melee, AttackKind::Melee};
    bool heavies[2] = {false, false};   // 這次命中是不是重攻擊（＝大招，可能無視格擋）
    Vec2 hitPoints[2];   // 火花畫在「判定框和身體重疊區」的中心
    for (int i = 0; i < 2; ++i) {
        PlatformCharacter& attacker = *players[i];
        PlatformCharacter& defender = *players[1 - i];
        hits[i] = attacker.hasActiveHitbox() && attacker.attackHitbox().overlaps(defender.bodyRect());
        if (hits[i]) {
            attacks[i] = &attacker.currentAttack();
            kinds[i] = attacker.currentKind();
            heavies[i] = attacker.isUsingHeavy();
            Rect a = attacker.attackHitbox();
            Rect b = defender.bodyRect();
            hitPoints[i] = Vec2((std::max(a.x, b.x) + std::min(a.right(), b.right())) / 2,
                                (std::max(a.y, b.y) + std::min(a.bottom(), b.bottom())) / 2);
            attacker.markAttackConnected();
        }
    }

    for (int i = 0; i < 2; ++i) {
        if (!hits[i]) continue;
        PlatformCharacter& attacker = *players[i];
        PlatformCharacter& defender = *players[1 - i];
        AttackKind kind = kinds[i];
        bool canBlock = !(heavies[i] && ultimatePierce[i]);
        bool blocked = applyHit(i, *attacks[i], attacker.facingSign(), hitPoints[i], canBlock);

        if (blocked) {
            // 被正面格擋：攻擊方往後滑開（不會被推出平台）；衝刺立刻停下
            if (attacker.isDashing()) attacker.cancelDash();
            int back = -attacker.facingSign();
            double distance = std::min(GUARD_PUSHBACK, pushRoom(attacker, back));
            attacker.startPushback(distance, back);
        } else if (kind == AttackKind::Pull) {
            // Roachy 拉人：把對手拉到自己身前（y 不變），擊退已經在 receiveHit 套用 → 接著被甩出去
            Vec2 a = attacker.position();
            Vec2 d = defender.position();
            defender.setPosition(Vec2(a.x + attacker.facingSign() * BODY_W, d.y));
        }
    }
}

void FightingGame::checkProjectileHits() {
    for (auto& proj : projectiles) {
        if (!proj->isAlive()) continue;
        int ownerIndex = (&proj->owner() == players[0].get()) ? 0 : 1;
        PlatformCharacter& target = *players[1 - ownerIndex];   // 不會打到發射者；雙方的飛行道具互相穿過
        if (!proj->hitbox().overlaps(target.bodyRect())) continue;
        // 被格擋：照格擋規則減傷，但攻擊方是遠程，不被推開
        applyHit(ownerIndex, proj->attack(), proj->direction(), proj->position(), !proj->piercesGuard());
        proj->kill();   // 命中一次（不論有沒有被擋）就消失
    }
}

void FightingGame::removeDeadProjectiles() {
    projectiles.erase(std::remove_if(projectiles.begin(), projectiles.end(),
                                     [](const std::unique_ptr<Projectile>& p) { return !p->isAlive(); }),
                      projectiles.end());
}

void FightingGame::spawnProjectile(Character& owner, const AttackData& attack, const Vec2& center, int direction,
                                   double speed, ProjectileType type) {
    game.audio().playSfx(FightingAssets::SFX_WHOOSH, 0.7);   // 丟書、射筆
    auto proj = std::make_unique<Projectile>(owner, attack, center, direction, speed, type, map);
    // Bob 大招的重筆箭：把「能不能無視格擋」交給這支箭帶著飛（箭可能在大招動作結束後才命中）
    if (type == ProjectileType::HeavyArrow) {
        int ownerIndex = (&owner == players[0].get()) ? 0 : 1;
        proj->setPierceGuard(ultimatePierce[ownerIndex]);
    }
    projectiles.push_back(std::move(proj));
}

int FightingGame::countOwnedBy(const Character& owner, ProjectileType type) const {
    int n = 0;
    for (const auto& p : projectiles) {
        if (p->isAlive() && &p->owner() == &owner && p->type() == type) ++n;
    }
    return n;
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
    bool ringOut = map.isOutOfBounds(players[0]->position()) || map.isOutOfBounds(players[1]->position());
    if (ko || ringOut) game.audio().playSfx(FightingAssets::SFX_KO);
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
    // {P1}／{P2} 會在結算畫面換成角色英文名（ResultScene::statLabel）
    r.stats = {{"Rounds", std::to_string(wins[0]) + " : " + std::to_string(wins[1])},
               {"{P1} Damage", std::to_string(damageDealt[0])},
               {"{P2} Damage", std::to_string(damageDealt[1])}};
    finish(r);
}

// ───────────────────────── 繪製 ─────────────────────────

void FightingGame::drawGame() {
    if (state == RoundState::MapSelect) {
        drawMapSelect();
        return;
    }

    // 畫面震動：只移動「場景」（地圖、角色、飛行道具），HUD 不動
    // 座標分兩層：背景是螢幕座標（1280×720，只受震動影響）；
    // 平台、角色、飛行道具、特效是世界座標（1506×847），要先縮放 WORLD_VIEW_SCALE 再震動
    ALLEGRO_TRANSFORM oldTransform, shaken, worldView;
    al_copy_transform(&oldTransform, al_get_current_transform());
    al_copy_transform(&shaken, &oldTransform);
    al_translate_transform(&shaken, shakeOffset.x, shakeOffset.y);
    al_use_transform(&shaken);
    map.drawBackground(game.resources());

    al_identity_transform(&worldView);
    al_scale_transform(&worldView, static_cast<float>(WORLD_VIEW_SCALE), static_cast<float>(WORLD_VIEW_SCALE));
    al_compose_transform(&worldView, &shaken);   // 先縮放、再套震動（震動位移是螢幕像素）
    al_use_transform(&worldView);
    map.drawPlatforms(game.resources());
    // 出招中的角色最後畫，拳頭才不會被對手蓋住
    bool p1OnTop = players[0]->isAttacking() && !players[1]->isAttacking();
    if (p1OnTop) {
        players[1]->draw();
        players[0]->draw();
    } else {
        players[0]->draw();
        players[1]->draw();
    }
    for (auto& proj : projectiles) proj->draw();
    for (auto& e : effects) e->draw();
    // 大招前搖：預告攻擊範圍（閃爍的框），讓雙方都知道這招打多遠
    for (auto& p : players) {
        if (p->isInHeavyStartup()) drawHeavyTelegraph(*p);
    }

    // 除錯繪製：平台碰撞框（藍）、受擊框（綠）、判定框（紅）、飛行道具（黃）
    if (game.isDebugDraw()) {
        for (const Platform& p : map.platforms()) {
            al_draw_rectangle(p.box.x, p.box.y, p.box.right(), p.box.bottom(), al_map_rgb(60, 140, 255), 2);
        }
        for (auto& p : players) {
            Rect b = p->bodyRect();
            al_draw_rectangle(b.x, b.y, b.right(), b.bottom(), al_map_rgb(0, 255, 0), 2);
            if (p->hasActiveHitbox()) {
                Rect h = p->attackHitbox();
                al_draw_rectangle(h.x, h.y, h.right(), h.bottom(), al_map_rgb(255, 0, 0), 2);
            }
        }
        for (auto& proj : projectiles) {
            Rect h = proj->hitbox();
            al_draw_rectangle(h.x, h.y, h.right(), h.bottom(), al_map_rgb(255, 255, 0), 2);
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

    // 大招演出：起手段疊在戰場上；滿版段蓋住整個畫面（含 HUD）
    if (cutIn) {
        if (cutIn->inWindup()) drawWindupLayer();
        else cutIn->drawFullScreen();
    }
}

// ───────────────────────── 開場按鍵說明（計畫 010）─────────────────────────

namespace {
// 各角色的三招：只講按下去的效果（docs/design/fighting.md §3），不寫能量、冷卻等規則
struct MoveText {
    const char* light;
    const char* heavy;
    const char* skill;
};

MoveText fightMoveText(CharacterId id) {
    switch (id) {
    case CharacterId::Student: return {"用書角往前短打", "橫揮原文書把對手打飛", "朝前丟出原文書"};
    case CharacterId::Roachy: return {"前腳快速連拍", "把對手拉近再甩出去", "拍翅飛起，可飛回平台"};
    case CharacterId::Bob: return {"朝前射出一支筆", "射出重筆箭，把對手擊退", "往後閃步拉開距離"};
    case CharacterId::Mystery: return {"快速出拳", "蓄力重拳把對手打飛", "高速衝刺攻擊"};
    }
    return {"", "", ""};
}

std::vector<ControlRow> fightRows(CharacterId id) {
    using Style = ControlRow::Style;
    MoveText moves = fightMoveText(id);
    return {
        {Style::Keys, {Action::Left, Action::Right}, "Move", "左右移動"},
        {Style::Keys, {Action::Up}, "Jump", "跳躍，空中再按一次二段跳"},
        {Style::Keys, {Action::Down}, "Guard", "按住：擋下正面攻擊"},
        {Style::Combo, {Action::Down, Action::Up}, "Drop", "從平台往下跳"},
        {Style::Keys, {Action::Action1}, "Light", moves.light},
        {Style::Keys, {Action::Action2}, "Heavy", moves.heavy},
        {Style::Keys, {Action::Action3}, "Skill", moves.skill},
    };
}
}  // namespace

ControlsSheet FightingGame::controlsSheet() const {
    ControlsSheet sheet;
    sheet.title = "Shell Showdown";
    sheet.goal = "三戰兩勝！HP 歸零或掉出場外就輸掉這回合";
    sheet.rows[0] = fightRows(game.session().p1Char);
    sheet.rows[1] = fightRows(game.session().p2Char);
    return sheet;
}

// ───────────────────────── 截圖除錯 ─────────────────────────

void FightingGame::applyDebugOption(const std::string& key, const std::string& value) {
    // guide 一定要放最前面：下面遇到不認得的 key 會直接開打（跳過選地圖），就拍不到「說明 → 選地圖」
    if (key == "guide") {
        if (value == "1") forceControlsGuide();
        return;
    }
    if (key == "demo") {
        game.session().demoMode = (value == "1");
        return;
    }
    if (key == "map") {
        // 跳過選地圖，直接開打
        beginMatch(value == "rooftop" ? MAP_ROOFTOP : MAP_LAKESIDE);
        return;
    }
    // 其他參數都需要角色已經建立：還在選地圖 → 用上次的地圖直接開始
    if (state == RoundState::MapSelect) beginMatch(lastMapChoice);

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
    } else if (key == "p1wins" || key == "p2wins") {
        // 只改 HUD 顯示的勝場（看回合蝸牛殼用，計畫 013 M4）
        wins[key == "p1wins" ? 0 : 1] = std::clamp(std::atoi(value.c_str()), 0, ROUNDS_TO_WIN - 1);
    }
}
