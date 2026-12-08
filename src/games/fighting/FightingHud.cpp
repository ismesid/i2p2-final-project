#include "games/fighting/FightingHud.h"

#include "core/AssetPaths.h"
#include "core/Game.h"
#include "core/ResourceManager.h"
#include "entities/CharacterInfo.h"
#include "games/fighting/FightingConfig.h"
#include "games/fighting/PlatformCharacter.h"
#include "ui/UiDraw.h"

#include <allegro5/allegro_primitives.h>

#include <algorithm>
#include <cmath>

using namespace FightingConfig;

namespace {
const float BAR_W = 460;
const float BAR_H = 26;
const float BAR_Y = 34;
const float MARGIN = 40;

ALLEGRO_COLOR black(float a = 1) { return al_map_rgba_f(0, 0, 0, a); }
}  // namespace

void FightingHud::resetRound() {
    for (int i = 0; i < 2; ++i) {
        ghostHp[i] = MAX_HP;
        ghostDelay[i] = 0;
        lastHp[i] = MAX_HP;
    }
}

void FightingHud::update(double dt, const PlatformCharacter& p1, const PlatformCharacter& p2) {
    blinkTime += dt;
    const PlatformCharacter* players[2] = {&p1, &p2};
    for (int i = 0; i < 2; ++i) {
        int hp = players[i]->hp();
        if (hp < lastHp[i]) ghostDelay[i] = HP_GHOST_DELAY;   // 剛被打：殘影先停住，讓玩家看清楚扣了多少
        lastHp[i] = hp;

        if (ghostDelay[i] > 0) {
            ghostDelay[i] -= dt;
        } else {
            ghostHp[i] = std::max<double>(hp, ghostHp[i] - HP_GHOST_SPEED * dt);
        }
        if (ghostHp[i] < hp) ghostHp[i] = hp;
    }
}

void FightingHud::draw(ResourceManager& res, const PlatformCharacter& p1, const PlatformCharacter& p2,
                       const int wins[2], double timeLeft, bool overtime) const {
    drawHeadLabel(res, p1);
    drawHeadLabel(res, p2);
    drawOffscreenArrow(p1);
    drawOffscreenArrow(p2);
    drawPlayerPanel(res, p1, wins[0], 0);
    drawPlayerPanel(res, p2, wins[1], 1);

    // 中央計時
    ALLEGRO_FONT* timeFont = res.font(AssetPaths::FONT_NUMBER, 44);
    int seconds = std::max(0, static_cast<int>(std::ceil(timeLeft)));
    ALLEGRO_COLOR timeColor = (seconds <= 10) ? al_map_rgb(255, 110, 90) : al_map_rgb(255, 255, 255);
    UiDraw::outlinedText(timeFont, timeColor, black(), Game::SCREEN_W / 2.0f, 18, ALLEGRO_ALIGN_CENTRE,
                         std::to_string(seconds), 3);
    if (overtime) {
        ALLEGRO_FONT* small = res.font(AssetPaths::FONT_NUMBER, 18);
        UiDraw::outlinedText(small, al_map_rgb(255, 210, 80), black(), Game::SCREEN_W / 2.0f, 70,
                             ALLEGRO_ALIGN_CENTRE, "OVERTIME", 2);
    }
}

void FightingHud::drawPlayerPanel(ResourceManager& res, const PlatformCharacter& p, int wins, int index) const {
    // P1 在左、P2 在右；HP 從「靠中間那一側」開始減少
    const bool left = (index == 0);
    const float x = left ? MARGIN : Game::SCREEN_W - MARGIN - BAR_W;
    const float ratio = static_cast<float>(p.hp()) / MAX_HP;
    const float ghostRatio = static_cast<float>(ghostHp[index]) / MAX_HP;

    al_draw_filled_rectangle(x - 3, BAR_Y - 3, x + BAR_W + 3, BAR_Y + BAR_H + 3, black(0.75f));
    al_draw_filled_rectangle(x, BAR_Y, x + BAR_W, BAR_Y + BAR_H, al_map_rgb(70, 30, 30));

    auto fill = [&](float r, ALLEGRO_COLOR c) {
        float w = BAR_W * r;
        if (left) al_draw_filled_rectangle(x, BAR_Y, x + w, BAR_Y + BAR_H, c);
        else al_draw_filled_rectangle(x + BAR_W - w, BAR_Y, x + BAR_W, BAR_Y + BAR_H, c);
    };
    fill(ghostRatio, al_map_rgb(255, 255, 255));   // 白色殘影
    ALLEGRO_COLOR hpColor = (ratio > 0.3f) ? al_map_rgb(250, 200, 60) : al_map_rgb(240, 80, 60);
    fill(ratio, hpColor);

    // 重攻擊能量條：在 HP 條下方，靠外側；集滿且冷卻好了 → 閃爍（可以按 G）
    const float energyW = 300;
    const float energyY = BAR_Y + BAR_H + 6;
    const float ex = left ? x : x + BAR_W - energyW;
    const float energyRatio = static_cast<float>(p.energy()) / Character::MAX_ENERGY;
    bool ready = p.energy() >= HEAVY_COST && p.heavyCooldownRatio() <= 0;
    bool blinkOn = static_cast<int>(blinkTime * 6) % 2 == 0;
    ALLEGRO_COLOR energyColor = (ready && blinkOn) ? al_map_rgb(255, 255, 255) : al_map_rgb(80, 200, 255);
    al_draw_filled_rectangle(ex - 2, energyY - 2, ex + energyW + 2, energyY + 10, black(0.75f));
    float ew = energyW * energyRatio;
    if (left) al_draw_filled_rectangle(ex, energyY, ex + ew, energyY + 8, energyColor);
    else al_draw_filled_rectangle(ex + energyW - ew, energyY, ex + energyW, energyY + 8, energyColor);
    // 重攻擊冷卻中：能量條上蓋一條灰色，隨冷卻縮短
    float cw = energyW * static_cast<float>(p.heavyCooldownRatio());
    if (cw > 0) {
        if (left) al_draw_filled_rectangle(ex, energyY + 5, ex + cw, energyY + 8, al_map_rgb(150, 150, 150));
        else al_draw_filled_rectangle(ex + energyW - cw, energyY + 5, ex + energyW, energyY + 8, al_map_rgb(150, 150, 150));
    }

    // 技能（H）冷卻：能量條內側的小圓，冷卻中畫灰色扇形（剩下越多扇形越大）
    const float skillR = 13;
    const float scx = left ? ex + energyW + 22 : ex - 22;
    const float scy = energyY + 14;
    const double skillRatio = p.skillCooldownRatio();
    al_draw_filled_circle(scx, scy, skillR, skillRatio <= 0 ? al_map_rgb(80, 200, 255) : al_map_rgb(40, 60, 80));
    if (skillRatio > 0) {
        al_draw_filled_pieslice(scx, scy, skillR, -ALLEGRO_PI / 2, static_cast<float>(2 * ALLEGRO_PI * skillRatio),
                                al_map_rgb(120, 120, 130));
    }
    al_draw_circle(scx, scy, skillR, black(), 2);
    UiDraw::outlinedText(res.font(AssetPaths::FONT_NUMBER, 14), al_map_rgb(255, 255, 255), black(), scx, scy - 8,
                         ALLEGRO_ALIGN_CENTRE, "H", 1);

    // 名字：玩家色 + 角色名
    ALLEGRO_FONT* nameFont = res.font(AssetPaths::FONT_CHINESE, 22);
    std::string label = std::string(left ? "P1 " : "P2 ") + CharacterInfo::get(p.characterId()).displayName();
    UiDraw::outlinedText(nameFont, PlatformCharacter::playerColor(p.playerIndex()), black(), left ? x : x + BAR_W,
                         BAR_Y + BAR_H + 18, left ? ALLEGRO_ALIGN_LEFT : ALLEGRO_ALIGN_RIGHT, label, 2);

    // 勝場圓點（兩顆）：放在 HP 條靠中間那一側的下方
    for (int i = 0; i < ROUNDS_TO_WIN; ++i) {
        float cx = left ? x + BAR_W - 12 - i * 28 : x + 12 + i * 28;
        float cy = BAR_Y + BAR_H + 32;
        al_draw_filled_circle(cx, cy, 10, black(0.6f));
        if (i < wins) al_draw_filled_circle(cx, cy, 8, al_map_rgb(255, 215, 70));
        al_draw_circle(cx, cy, 10, al_map_rgb(255, 255, 255), 2);
    }
}

void FightingHud::drawHeadLabel(ResourceManager& res, const PlatformCharacter& p) const {
    ALLEGRO_FONT* font = res.font(AssetPaths::FONT_NUMBER, 18);
    Rect b = p.bodyRect();
    std::string text = (p.playerIndex() == 1) ? "P1" : "P2";
    UiDraw::outlinedText(font, PlatformCharacter::playerColor(p.playerIndex()), black(), b.center().x, b.y - 26,
                         ALLEGRO_ALIGN_CENTRE, text, 2);
}

void FightingHud::drawOffscreenArrow(const PlatformCharacter& p) const {
    Rect b = p.bodyRect();
    const float W = Game::SCREEN_W;
    const float H = Game::SCREEN_H;
    bool outside = b.right() < 0 || b.x > W || b.bottom() < 0 || b.y > H;
    if (!outside) return;

    // 箭頭放在畫面邊緣、最靠近角色的位置，尖端指向角色
    float cx = std::clamp(static_cast<float>(b.center().x), 40.0f, W - 40);
    float cy = std::clamp(static_cast<float>(b.center().y), 130.0f, H - 40);
    float dx = static_cast<float>(b.center().x) - cx;
    float dy = static_cast<float>(b.center().y) - cy;
    float len = std::sqrt(dx * dx + dy * dy);
    if (len < 1) return;
    dx /= len;
    dy /= len;
    const float size = 22;
    float tipX = cx + dx * size, tipY = cy + dy * size;
    float baseX = cx - dx * size * 0.4f, baseY = cy - dy * size * 0.4f;
    float px = -dy * size * 0.8f, py = dx * size * 0.8f;   // 垂直方向（箭頭寬度）
    ALLEGRO_COLOR color = PlatformCharacter::playerColor(p.playerIndex());
    al_draw_filled_triangle(tipX, tipY, baseX + px, baseY + py, baseX - px, baseY - py, color);
    al_draw_triangle(tipX, tipY, baseX + px, baseY + py, baseX - px, baseY - py, black(), 2);
}

void FightingHud::drawBanner(ResourceManager& res, const std::string& text, const std::string& subText) const {
    if (text.empty()) return;
    ALLEGRO_FONT* big = res.font(AssetPaths::FONT_NUMBER, 72);
    float cy = Game::SCREEN_H / 2.0f - 90;
    al_draw_filled_rectangle(0, cy - 20, Game::SCREEN_W, cy + 100 + (subText.empty() ? 0 : 36), black(0.45f));
    UiDraw::outlinedText(big, al_map_rgb(255, 235, 120), black(), Game::SCREEN_W / 2.0f, cy, ALLEGRO_ALIGN_CENTRE,
                         text, 4);
    if (!subText.empty()) {
        ALLEGRO_FONT* small = res.font(AssetPaths::FONT_CHINESE, 28);
        UiDraw::outlinedText(small, al_map_rgb(255, 255, 255), black(), Game::SCREEN_W / 2.0f, cy + 92,
                             ALLEGRO_ALIGN_CENTRE, subText, 2);
    }
}
