#include "games/fighting/FightingHud.h"

#include "core/AssetPaths.h"
#include "core/Game.h"
#include "core/InputManager.h"
#include "core/ResourceManager.h"
#include "games/fighting/FightingAssets.h"
#include "games/fighting/FightingConfig.h"
#include "games/fighting/PlatformCharacter.h"
#include "ui/UiDraw.h"

#include <allegro5/allegro_primitives.h>

#include <algorithm>
#include <cmath>

using namespace FightingConfig;

namespace {
// 版面（P1 的座標；P2 用 mirrorX() 左右翻過來）
// 像素風素材一律放大 2 倍（原圖 1 像素 = 畫面 2 像素），不用小數倍率，像素才不會大小不一
constexpr float PX = 2;
constexpr float FRAME_X = 16;                 // hp_frame 左上角
constexpr float FRAME_Y = 8;
constexpr float FRAME_W = 242 * PX;           // hp_frame.png 是 242×40
constexpr float FRAME_H = 40 * PX;
// hp_frame 裡長條的內部（原圖 x 41~234、y 13~27），填滿條上下各留一點深色邊
constexpr float BAR_X = FRAME_X + 42 * PX;
constexpr float BAR_Y = FRAME_Y + 15 * PX;
constexpr float BAR_W = 192 * PX;
constexpr float BAR_H = 11 * PX;
// hp_fill／hp_lag.png 是 220×12，四周 1 像素透明，可見部分 218×11
constexpr float FILL_SRC_X = 1;
constexpr float FILL_SRC_Y = 1;
constexpr float FILL_SRC_W = 218;
constexpr float FILL_SRC_H = 11;
// hp_frame 左端圓形頭像框的圓心（原圖約 19, 20）與頭像大小
constexpr float PORTRAIT_CX = FRAME_X + 19 * PX;
constexpr float PORTRAIT_CY = FRAME_Y + 20 * PX;
constexpr float PORTRAIT_SIZE = 46;
// 能量條：血條正下方、頭像右邊；外框用九宮格拉長到 ENERGY_W，高度維持原圖 19 × 2
constexpr float ENERGY_X = FRAME_X + 80;
constexpr float ENERGY_Y = FRAME_Y + 62;
constexpr float ENERGY_W = 300;
constexpr float ENERGY_H = 19 * PX;
constexpr int ENERGY_CORNER = 8;                 // energy_frame.png 角的大小（原圖像素）
constexpr float ENERGY_INNER_X = 7 * PX;         // 外框內部（原圖 x 7~189、y 5~14）
constexpr float ENERGY_INNER_Y = 5 * PX;
constexpr float ENERGY_INNER_H = 10 * PX;
// 技能格：能量條右邊兩格（重攻擊、技能），和搶蝸牛殼同一個 CooldownIcon
constexpr float SLOT_SIZE = 44;
constexpr float SLOT_GAP = 12;
constexpr float SLOT_X = ENERGY_X + ENERGY_W + 14;
constexpr float SLOT_Y = ENERGY_Y + (ENERGY_H - SLOT_SIZE) / 2;
constexpr double SLOT_FLASH_TIME = 0.3;          // 冷卻剛好：閃白＋彈一下的秒數
// 名牌與勝場蝸牛殼：能量條下面一排
constexpr float NAME_X = ENERGY_X;
constexpr float NAME_Y = ENERGY_Y + ENERGY_H + 2;
constexpr float NAME_W = 84;                     // 名牌只寫 P1／P2，所以用九宮格縮短（nameplate.png 是 94×15）
constexpr float NAME_H = 15 * PX;
constexpr int NAME_CORNER = 5;                   // nameplate.png 兩端斜角的大小（原圖像素）
constexpr float WIN_X = NAME_X + NAME_W + 14;    // 第一顆殼的左緣
constexpr float WIN_W = 32;
constexpr float WIN_H = 26;
constexpr float WIN_GAP = 6;
// 中央計時框（timer_frame.png 47×31）
constexpr float TIMER_W = 47 * PX;
constexpr float TIMER_H = 31 * PX;
constexpr float TIMER_Y = 8;
constexpr float TIMER_TEXT_DROP = 6;             // 字型行高下方留白較多，直接置中數字會偏高 → 往下修到框內部（原圖 y 6~24）正中

ALLEGRO_COLOR black(float a = 1) { return al_map_rgba_f(0, 0, 0, a); }

// P1 版面座標 → 這位玩家的座標：P2 以畫面中線左右對稱
float mirrorX(float x, float w, int index) { return index == 0 ? x : Game::SCREEN_W - x - w; }
int flipFlag(int index) { return index == 0 ? 0 : ALLEGRO_FLIP_HORIZONTAL; }

// 依比例畫一段長條圖片：P1 從左邊開始填，P2 鏡像後從右邊開始填（兩邊都是從外側往中間長）
void drawFillImage(ALLEGRO_BITMAP* bmp, ALLEGRO_COLOR tint, float srcX, float srcY, float srcW, float srcH, float x,
                   float y, float w, float h, float ratio, int index) {
    if (ratio <= 0) return;
    const float dw = w * ratio;
    const float left = mirrorX(x, w, index);
    const float dx = (index == 0) ? left : left + w - dw;
    al_draw_tinted_scaled_bitmap(bmp, tint, srcX, srcY, srcW * ratio, srcH, dx, y, dw, h, flipFlag(index));
}

// 程式畫的長條（缺素材時）：一樣從外側往中間長
void drawFillRect(ALLEGRO_COLOR color, float x, float y, float w, float h, float ratio, int index) {
    if (ratio <= 0) return;
    const float dw = w * ratio;
    const float left = mirrorX(x, w, index);
    const float dx = (index == 0) ? left : left + w - dw;
    al_draw_filled_rectangle(dx, y, dx + dw, y + h, color);
}

// 檔案存在才載入（ResourceManager 缺檔會回傳洋紅方塊，不能拿來判斷）
ALLEGRO_BITMAP* loadIfExists(ResourceManager& res, const std::string& path) {
    return al_filename_exists(path.c_str()) ? res.bitmap(path) : nullptr;
}
}  // namespace

FightingHud::FightingHud() : slotIcon(SLOT_SIZE) {}

bool FightingHud::isHeavyReady(const PlatformCharacter& p) {
    return p.heavyCooldownRatio() <= 0 && p.energy() >= HEAVY_COST;
}

void FightingHud::loadArt(ResourceManager& res, CharacterId p1, CharacterId p2) {
    using namespace FightingAssets;
    hpFrame = loadIfExists(res, HUD_HP_FRAME);
    hpFill = loadIfExists(res, HUD_HP_FILL);
    hpLag = loadIfExists(res, HUD_HP_LAG);
    energyFrame = loadIfExists(res, HUD_ENERGY_FRAME);
    energyFill = loadIfExists(res, HUD_ENERGY_FILL);
    energyFull = loadIfExists(res, HUD_ENERGY_FULL);
    timerFrame = loadIfExists(res, HUD_TIMER_FRAME);
    nameplate = loadIfExists(res, HUD_NAMEPLATE);
    roundShell = loadIfExists(res, HUD_ROUND_SHELL);
    // 和抱殼圖同一個原則：缺一張就整組不用，避免一半像素風、一半程式畫
    pixelArt = hpFrame && hpFill && hpLag && energyFrame && energyFill && energyFull && timerFrame && nameplate;

    // 技能格圖示：fight_<角色>_heavy／_skill.png；缺檔時用該角色的重攻擊刀光圖代替（Bob 沒有刀光 → 空白格）
    const CharacterId ids[2] = {p1, p2};
    for (int i = 0; i < 2; ++i) {
        const std::string& key = CharacterInfo::get(ids[i]).key();
        ALLEGRO_BITMAP* fallback = loadIfExists(res, std::string(FX_PREFIX) + key + "_heavy_0.png");
        slotIcons[i][HEAVY_SLOT] = loadIfExists(res, std::string(HUD_ICON_PREFIX) + key + "_heavy.png");
        slotIcons[i][SKILL_SLOT] = loadIfExists(res, std::string(HUD_ICON_PREFIX) + key + "_skill.png");
        for (ALLEGRO_BITMAP*& icon : slotIcons[i]) {
            if (!icon) icon = fallback;
        }
    }
}

void FightingHud::resetRound() {
    for (int i = 0; i < 2; ++i) {
        ghostHp[i] = MAX_HP;
        ghostDelay[i] = 0;
        lastHp[i] = MAX_HP;
        for (int s = 0; s < 2; ++s) {
            lastReady[i][s] = true;   // 開場兩格本來就是可用的，不要一開局就閃
            flashTimer[i][s] = 0;
        }
    }
}

void FightingHud::update(double dt, const PlatformCharacter& p1, const PlatformCharacter& p2) {
    blinkTime += dt;
    const PlatformCharacter* players[2] = {&p1, &p2};
    for (int i = 0; i < 2; ++i) {
        const PlatformCharacter& p = *players[i];
        int hp = p.hp();
        if (hp < lastHp[i]) ghostDelay[i] = HP_GHOST_DELAY;   // 剛被打：紅條先停住，讓玩家看清楚扣了多少
        lastHp[i] = hp;

        if (ghostDelay[i] > 0) {
            ghostDelay[i] -= dt;
        } else {
            ghostHp[i] = std::max<double>(hp, ghostHp[i] - HP_GHOST_SPEED * dt);
        }
        if (ghostHp[i] < hp) ghostHp[i] = hp;

        // 技能格「剛好可以用」：上一幀不能用、這一幀可以用 → 閃白並彈一下
        // 重攻擊要「冷卻好了」和「能量集滿」都成立，哪一個比較晚到，就在那一刻閃（M4 程式審查 🟡1）
        // CooldownIcon::draw() 是 const、沒有記憶，所以「那一刻」由這裡判斷，再把閃光進度傳給它
        const bool ready[2] = {isHeavyReady(p), p.skillCooldownRatio() <= 0};
        for (int s = 0; s < 2; ++s) {
            flashTimer[i][s] = std::max(0.0, flashTimer[i][s] - dt);
            if (!lastReady[i][s] && ready[s]) flashTimer[i][s] = SLOT_FLASH_TIME;
            lastReady[i][s] = ready[s];
        }
    }
}

void FightingHud::draw(ResourceManager& res, const PlatformCharacter& p1, const PlatformCharacter& p2,
                       const int wins[2], double timeLeft, bool overtime) const {
    drawOffscreenArrow(p1);
    drawOffscreenArrow(p2);
    drawPlayerPanel(res, p1, wins[0], 0);
    drawPlayerPanel(res, p2, wins[1], 1);
    drawTimer(res, timeLeft, overtime);
}

void FightingHud::drawPlayerPanel(ResourceManager& res, const PlatformCharacter& p, int wins, int index) const {
    drawHpBar(p, index);
    drawPortrait(res, p, index);
    drawEnergyBar(p, index);
    drawSkillSlots(res, p, index);
    drawNameAndWins(res, wins, index);
}

// 血條：外框（含頭像圓框）→ 延遲紅條 → 本體條。本體條依血量裁切寬度，血越少顏色越紅
void FightingHud::drawHpBar(const PlatformCharacter& p, int index) const {
    const float ratio = std::clamp(static_cast<float>(p.hp()) / MAX_HP, 0.0f, 1.0f);
    const float lagRatio = std::clamp(static_cast<float>(ghostHp[index]) / MAX_HP, 0.0f, 1.0f);

    // 血量 > 50% 原色；50% → 25% 漸漸變紅；≤ 25% 全紅（tint 是乘法，黃色乘上紅色會變成紅橘色）
    const float t = std::clamp((0.5f - ratio) / 0.25f, 0.0f, 1.0f);
    const ALLEGRO_COLOR tint = al_map_rgb_f(1, 1 - 0.7f * t, 1 - 0.7f * t);

    if (pixelArt) {
        al_draw_scaled_bitmap(hpFrame, 0, 0, al_get_bitmap_width(hpFrame), al_get_bitmap_height(hpFrame),
                              mirrorX(FRAME_X, FRAME_W, index), FRAME_Y, FRAME_W, FRAME_H, flipFlag(index));
        drawFillImage(hpLag, al_map_rgb(255, 255, 255), FILL_SRC_X, FILL_SRC_Y, FILL_SRC_W, FILL_SRC_H, BAR_X, BAR_Y,
                      BAR_W, BAR_H, lagRatio, index);
        drawFillImage(hpFill, tint, FILL_SRC_X, FILL_SRC_Y, FILL_SRC_W, FILL_SRC_H, BAR_X, BAR_Y, BAR_W, BAR_H,
                      ratio, index);
        return;
    }
    // 退回程式畫法：同樣的位置，黑底＋紅色殘影＋黃條；頭像位置畫深色圓
    const float barX = mirrorX(BAR_X, BAR_W, index);
    al_draw_filled_rectangle(barX - 4, BAR_Y - 4, barX + BAR_W + 4, BAR_Y + BAR_H + 4, black(0.75f));
    al_draw_filled_rectangle(barX, BAR_Y, barX + BAR_W, BAR_Y + BAR_H, al_map_rgb(70, 30, 30));
    drawFillRect(al_map_rgb(230, 60, 50), BAR_X, BAR_Y, BAR_W, BAR_H, lagRatio, index);
    const ALLEGRO_COLOR base = al_map_rgb(250, 200, 60);
    drawFillRect(al_map_rgb_f(base.r * tint.r, base.g * tint.g, base.b * tint.b), BAR_X, BAR_Y, BAR_W, BAR_H, ratio,
                 index);
    const float cx = mirrorX(PORTRAIT_CX, 0, index);
    al_draw_filled_circle(cx, PORTRAIT_CY, PORTRAIT_SIZE / 2 + 4, al_map_rgb(35, 22, 24));
    al_draw_circle(cx, PORTRAIT_CY, PORTRAIT_SIZE / 2 + 4, al_map_rgb(230, 180, 80), 3);
}

// 頭像：角色走路朝下第 0 格的上半部（只取頭和肩膀），和搶蝸牛殼 HUD 同一個做法
// 角色圖背景是透明的，所以直接畫在圓框的深色底上就好，不用另外挖圓形
void FightingHud::drawPortrait(ResourceManager& res, const PlatformCharacter& p, int index) const {
    const CharacterInfo& info = CharacterInfo::get(p.characterId());
    ALLEGRO_BITMAP* frame = res.bitmap(info.framePath("walk", "down", 0));
    const float w = static_cast<float>(al_get_bitmap_width(frame));
    const float h = static_cast<float>(al_get_bitmap_height(frame)) * 0.5f;
    const float scale = std::min(PORTRAIT_SIZE / w, PORTRAIT_SIZE / h);
    const float cx = mirrorX(PORTRAIT_CX, 0, index);
    al_draw_scaled_bitmap(frame, 0, 0, w, h, cx - w * scale / 2, PORTRAIT_CY - h * scale / 2, w * scale, h * scale,
                          flipFlag(index));
}

// 能量條：集滿（可以放大招）時換成閃光版，並一亮一暗地閃
void FightingHud::drawEnergyBar(const PlatformCharacter& p, int index) const {
    const float ratio = std::clamp(static_cast<float>(p.energy()) / Character::MAX_ENERGY, 0.0f, 1.0f);
    const bool full = isHeavyReady(p);   // 集滿而且冷卻好了才閃（集滿但還在冷卻時按了也沒用）
    const float pulse = 0.5f + 0.5f * static_cast<float>(std::sin(blinkTime * 8));   // 0~1
    const float innerX = ENERGY_X + ENERGY_INNER_X;
    const float innerY = ENERGY_Y + ENERGY_INNER_Y;
    const float innerW = ENERGY_W - ENERGY_INNER_X * 2;

    if (pixelArt) {
        UiDraw::nineSlice(energyFrame, mirrorX(ENERGY_X, ENERGY_W, index), ENERGY_Y, ENERGY_W, ENERGY_H,
                          ENERGY_CORNER, PX, al_map_rgb(255, 255, 255));
        ALLEGRO_BITMAP* fill = full ? energyFull : energyFill;
        const float glow = full ? 0.8f + 0.2f * pulse : 1.0f;   // 集滿時亮度在 80%~100% 之間呼吸
        drawFillImage(fill, al_map_rgb_f(glow, glow, glow), 1, 1, al_get_bitmap_width(fill) - 2.0f,
                      al_get_bitmap_height(fill) - 2.0f, innerX, innerY, innerW, ENERGY_INNER_H, ratio, index);
    } else {
        const float x = mirrorX(innerX, innerW, index);
        al_draw_filled_rectangle(x - 3, innerY - 3, x + innerW + 3, innerY + ENERGY_INNER_H + 3, black(0.75f));
        const ALLEGRO_COLOR color = (full && pulse > 0.5f) ? al_map_rgb(255, 255, 255) : al_map_rgb(80, 200, 255);
        drawFillRect(color, innerX, innerY, innerW, ENERGY_INNER_H, ratio, index);
    }
}

// 技能格：重攻擊、技能各一格（P1 由左到右、P2 鏡像）。按鍵字母跟著設定走，不寫死
void FightingHud::drawSkillSlots(ResourceManager& res, const PlatformCharacter& p, int index) const {
    ALLEGRO_FONT* font = res.font(AssetPaths::FONT_NUMBER, 16);
    const int player = p.playerIndex();
    const Action actions[2] = {Action::Action2, Action::Action3};
    const double ratios[2] = {p.heavyCooldownRatio(), p.skillCooldownRatio()};
    const double remaining[2] = {p.heavyCooldownRemaining(), p.skillCooldownRemaining()};
    for (int s = 0; s < 2; ++s) {
        // 畫面上由左到右的順序和鍵盤一致：P1「G H」、P2「. /」，所以 P2 鏡像前先把順序對調
        const int column = (index == 0) ? s : 1 - s;
        const float x = mirrorX(SLOT_X + column * (SLOT_SIZE + SLOT_GAP), SLOT_SIZE, index);
        const bool dimmed = (s == HEAVY_SLOT) && p.energy() < HEAVY_COST;   // 能量不足：重攻擊格變暗
        const double flash = flashTimer[index][s] > 0 ? 1 - flashTimer[index][s] / SLOT_FLASH_TIME : 0;
        slotIcon.draw(slotIcons[index][s], x, SLOT_Y, ratios[s], remaining[s], false,
                      InputManager::keyLabel(player, actions[s]), font, dimmed, flash);
    }
}

// 名牌（P1／P2）與勝場：拿到 1 勝就點亮一顆蝸牛殼，沒拿到是灰暗半透明
void FightingHud::drawNameAndWins(ResourceManager& res, int wins, int index) const {
    const float x = mirrorX(NAME_X, NAME_W, index);
    if (pixelArt) {
        UiDraw::nineSlice(nameplate, x, NAME_Y, NAME_W, NAME_H, NAME_CORNER, PX, al_map_rgb(255, 255, 255));
    } else {
        al_draw_filled_rounded_rectangle(x, NAME_Y, x + NAME_W, NAME_Y + NAME_H, 4, 4, black(0.6f));
    }
    // 只寫 P1／P2（角色是誰看頭像就知道）。底板是紅色，所以不用玩家色（P1 紅會糊掉），
    // 改成在紅底上都很醒目的亮色：P1 金黃、P2 水藍，加黑描邊
    ALLEGRO_FONT* nameFont = res.font(AssetPaths::FONT_NUMBER, 22);
    const ALLEGRO_COLOR color = (index == 0) ? al_map_rgb(255, 214, 72) : al_map_rgb(110, 225, 255);
    UiDraw::outlinedText(nameFont, color, black(), x + NAME_W / 2,
                         NAME_Y + (NAME_H - al_get_font_line_height(nameFont)) / 2, ALLEGRO_ALIGN_CENTRE,
                         index == 0 ? "P1" : "P2", 2);

    for (int i = 0; i < ROUNDS_TO_WIN; ++i) {
        const float wx = mirrorX(WIN_X + i * (WIN_W + WIN_GAP), WIN_W, index);
        const float cx = wx + WIN_W / 2;
        const float cy = NAME_Y + NAME_H / 2;
        const bool lit = i < wins;
        if (roundShell) {
            const ALLEGRO_COLOR tint = lit ? al_map_rgb(255, 255, 255) : al_premul_rgba(70, 70, 80, 140);
            UiDraw::fitImage(roundShell, cx, cy, WIN_W, WIN_H, tint);
        } else {
            al_draw_filled_circle(cx, cy, 10, black(0.6f));
            if (lit) al_draw_filled_circle(cx, cy, 8, al_map_rgb(255, 215, 70));
            al_draw_circle(cx, cy, 10, al_map_rgb(255, 255, 255), 2);
        }
    }
}

void FightingHud::drawTimer(ResourceManager& res, double timeLeft, bool overtime) const {
    const float x = (Game::SCREEN_W - TIMER_W) / 2;
    if (pixelArt) {
        al_draw_scaled_bitmap(timerFrame, 0, 0, al_get_bitmap_width(timerFrame), al_get_bitmap_height(timerFrame), x,
                              TIMER_Y, TIMER_W, TIMER_H, 0);
    }
    ALLEGRO_FONT* timeFont = res.font(AssetPaths::FONT_NUMBER, 36);
    int seconds = std::max(0, static_cast<int>(std::ceil(timeLeft)));
    ALLEGRO_COLOR timeColor = (seconds <= 10) ? al_map_rgb(255, 110, 90) : al_map_rgb(255, 255, 255);
    UiDraw::outlinedText(timeFont, timeColor, black(), Game::SCREEN_W / 2.0f,
                         TIMER_Y + (TIMER_H - al_get_font_line_height(timeFont)) / 2 + TIMER_TEXT_DROP, ALLEGRO_ALIGN_CENTRE,
                         std::to_string(seconds), 3);
    if (overtime) {
        ALLEGRO_FONT* small = res.font(AssetPaths::FONT_NUMBER, 18);
        UiDraw::outlinedText(small, al_map_rgb(255, 210, 80), black(), Game::SCREEN_W / 2.0f, TIMER_Y + TIMER_H + 4,
                             ALLEGRO_ALIGN_CENTRE, "OVERTIME", 2);
    }
}

void FightingHud::drawOffscreenArrow(const PlatformCharacter& p) const {
    // bodyRect 是世界座標，HUD 卻是用螢幕座標畫（不跟著世界縮放，箭頭才不會變小）：
    // 「出畫面」用世界大小判斷（世界剛好塞滿螢幕），畫之前再把角色位置乘上 WORLD_VIEW_SCALE 換成螢幕座標
    Rect b = p.bodyRect();
    bool outside = b.right() < 0 || b.x > WORLD_W || b.bottom() < 0 || b.y > WORLD_H;
    if (!outside) return;

    const float W = Game::SCREEN_W;
    const float H = Game::SCREEN_H;
    const float targetX = static_cast<float>(b.center().x * WORLD_VIEW_SCALE);   // 角色在螢幕座標的位置（可能在畫面外）
    const float targetY = static_cast<float>(b.center().y * WORLD_VIEW_SCALE);

    // 箭頭放在畫面邊緣、最靠近角色的位置，尖端指向角色（上緣避開 HUD）
    float cx = std::clamp(targetX, 40.0f, W - 40);
    float cy = std::clamp(targetY, 160.0f, H - 40);
    float dx = targetX - cx;
    float dy = targetY - cy;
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
