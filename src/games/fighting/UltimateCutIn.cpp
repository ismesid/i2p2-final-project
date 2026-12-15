#include "games/fighting/UltimateCutIn.h"

#include "core/AssetPaths.h"
#include "core/Game.h"
#include "core/ResourceManager.h"
#include "games/fighting/BobCutIn.h"
#include "games/fighting/FightingConfig.h"
#include "games/fighting/MysteryCutIn.h"
#include "games/fighting/RoachyCutIn.h"
#include "games/fighting/StudentCutIn.h"
#include "ui/UiDraw.h"

#include <allegro5/allegro_primitives.h>

#include <algorithm>

UltimateCutIn::UltimateCutIn(ResourceManager& res, const char* artPath, bool flip)
    : res(res), art(res.bitmap(artPath)), flip(flip) {}

std::unique_ptr<UltimateCutIn> UltimateCutIn::create(CharacterId id, ResourceManager& res, bool flip) {
    switch (id) {
    case CharacterId::Student: return std::make_unique<StudentCutIn>(res, flip);
    case CharacterId::Roachy: return std::make_unique<RoachyCutIn>(res, flip);
    case CharacterId::Bob: return std::make_unique<BobCutIn>(res, flip);
    case CharacterId::Mystery:
    default: return std::make_unique<MysteryCutIn>(res, flip);
    }
}

void UltimateCutIn::update(double dt) { timer += dt; }

// 時間軸：起手段（設計時間 × ULT_WINDUP_SLOW）→ 滿版段（設計時間 × ULT_SCENE_SLOW，中間在 holdAt() 定格 ULT_SCENE_HOLD 秒）
double UltimateCutIn::windupDuration() const { return windupTime() * FightingConfig::ULT_WINDUP_SLOW; }

bool UltimateCutIn::isFinished() const {
    return timer >= windupDuration() + sceneTime() * FightingConfig::ULT_SCENE_SLOW + FightingConfig::ULT_SCENE_HOLD;
}

bool UltimateCutIn::inWindup() const { return timer < windupDuration(); }

double UltimateCutIn::windupProgress() const { return std::clamp(timer / windupDuration(), 0.0, 0.999); }

double UltimateCutIn::windupElapsed() const { return std::min(timer, windupDuration()); }

void UltimateCutIn::drawWindupBackdrop() const {
    // 幾乎全黑的遮罩：0.1 秒內加深到 88%（時間停止、只看發動者表演）
    float dim = static_cast<float>(0.88 * progress(timer, 0, 0.10));
    fillScreen(fade(al_map_rgb(12, 6, 22), dim));
    // 第一瞬間白色半透明閃一下
    if (timer < 0.04) fillScreen(fade(al_map_rgb(255, 255, 255), 0.35f));
}

void UltimateCutIn::drawWindupSpotlight(const Vec2& feet) const {
    // 腳下兩層半透明橢圓光圈（舞台聚光燈）
    al_draw_filled_ellipse(feet.x, feet.y, 46, 10, fade(al_map_rgb(255, 230, 160), 0.25f));
    al_draw_filled_ellipse(feet.x, feet.y, 28, 6, fade(al_map_rgb(255, 245, 210), 0.45f));
}

// 子類別看到的是「設計時間」：放慢、定格都在這裡換算，子類別的分鏡不用改
void UltimateCutIn::drawWindupEffects(const Vec2& feet, int facing) {
    drawWindupFx(timer / FightingConfig::ULT_WINDUP_SLOW, feet, facing);
}

void UltimateCutIn::drawFullScreen() {
    // real＝滿版段開始後的真實秒數；t＝子類別分鏡用的設計時間
    const double SLOW = FightingConfig::ULT_SCENE_SLOW;
    const double HOLD = FightingConfig::ULT_SCENE_HOLD;
    double real = timer - windupDuration();
    double holdStart = holdAt() * SLOW;   // 真實時間第幾秒開始定格
    double t;
    if (real < holdStart) t = real / SLOW;                              // 放慢播放
    else if (real < holdStart + HOLD) t = holdAt();                     // 定格中：畫面停在這一刻
    else t = holdAt() + (real - holdStart - HOLD) / SLOW;               // 定格結束，放慢退場
    holdZoom = easeOut(progress(real, holdStart, holdStart + HOLD));
    drawScene(t);
}

// ───────────────────────── 小工具 ─────────────────────────

double UltimateCutIn::progress(double t, double from, double to) { return std::clamp((t - from) / (to - from), 0.0, 1.0); }

double UltimateCutIn::easeOut(double x) { return 1 - (1 - x) * (1 - x) * (1 - x); }

ALLEGRO_COLOR UltimateCutIn::fade(ALLEGRO_COLOR c, float alpha) {
    // Allegro 預設混色是「預乘 alpha」：半透明時 RGB 也要一起乘上 alpha
    return al_map_rgba_f(c.r * alpha, c.g * alpha, c.b * alpha, c.a * alpha);
}

void UltimateCutIn::fillScreen(ALLEGRO_COLOR c) {
    // 畫大一點：起手段在鏡頭放大的轉換裡也能蓋滿整個畫面
    al_draw_filled_rectangle(-Game::SCREEN_W, -Game::SCREEN_H, 2 * Game::SCREEN_W, 2 * Game::SCREEN_H, c);
}

void UltimateCutIn::drawPixelShape(const char* const rows[7], float x, float y, float cell, ALLEGRO_COLOR fill,
                                   ALLEGRO_COLOR outline) {
    // 先畫一圈外框（每格往外 4 px），再畫本體 → 像素字在任何背景上都清楚
    for (int pass = 0; pass < 2; ++pass) {
        float grow = (pass == 0) ? 4.0f : 0.0f;
        ALLEGRO_COLOR c = (pass == 0) ? outline : fill;
        for (int r = 0; r < 7; ++r) {
            for (int col = 0; col < 5; ++col) {
                if (rows[r][col] != '#') continue;
                float cx = x + col * cell;
                float cy = y + r * cell;
                al_draw_filled_rectangle(cx - grow, cy - grow, cx + cell + grow, cy + cell + grow, c);
            }
        }
    }
}

void UltimateCutIn::drawBubble(float cx, float cy, float w, float h) {
    al_draw_filled_rounded_rectangle(cx - w / 2, cy - h / 2, cx + w / 2, cy + h / 2, 5, 5, al_map_rgb(255, 255, 255));
    al_draw_rounded_rectangle(cx - w / 2, cy - h / 2, cx + w / 2, cy + h / 2, 5, 5, al_map_rgb(40, 30, 50), 2);
    // 泡泡下方的小尖角（指向頭）
    al_draw_filled_triangle(cx - 5, cy + h / 2 - 1, cx + 5, cy + h / 2 - 1, cx, cy + h / 2 + 7, al_map_rgb(255, 255, 255));
}

void UltimateCutIn::drawSmallText(const std::string& text, float x, float y, int size, ALLEGRO_COLOR fill) const {
    UiDraw::outlinedText(res.font(AssetPaths::FONT_CHINESE, size), fill, al_map_rgb(30, 20, 40), x, y,
                         ALLEGRO_ALIGN_CENTRE, text, 1);
}

float UltimateCutIn::sx(float x) const { return flip ? Game::SCREEN_W - x : x; }

void UltimateCutIn::drawArt(double scale, double dx, double dy, float alpha) const {
    if (!art || alpha <= 0) return;
    const float w = al_get_bitmap_width(art);
    const float h = al_get_bitmap_height(art);
    scale *= 1 + 0.05 * holdZoom;   // 定格時插畫慢慢推近，畫面不會完全死掉
    const float dw = static_cast<float>(w * scale);
    const float dh = static_cast<float>(h * scale);
    const float cx = sx(static_cast<float>(Game::SCREEN_W / 2.0 + dx));
    const float cy = static_cast<float>(Game::SCREEN_H / 2.0 + dy);
    al_draw_tinted_scaled_bitmap(art, al_map_rgba_f(alpha, alpha, alpha, alpha), 0, 0, w, h, cx - dw / 2,
                                 cy - dh / 2, dw, dh, flip ? ALLEGRO_FLIP_HORIZONTAL : 0);
}

void UltimateCutIn::drawTitle(const std::string& text, float x, float y, int size, ALLEGRO_COLOR fill,
                              ALLEGRO_COLOR outline, float alpha, int align, float scale, float angleDeg) const {
    if (alpha <= 0 || scale <= 0) return;
    if (flip && align == ALLEGRO_ALIGN_LEFT) align = ALLEGRO_ALIGN_RIGHT;
    else if (flip && align == ALLEGRO_ALIGN_RIGHT) align = ALLEGRO_ALIGN_LEFT;
    const float px = sx(x);

    // 以 (px, y) 為中心縮放、旋轉：移到原點 → 縮放 → 旋轉 → 移回去，再接上原本的轉換
    ALLEGRO_TRANSFORM old, t;
    al_copy_transform(&old, al_get_current_transform());
    al_identity_transform(&t);
    al_translate_transform(&t, -px, -y);
    al_scale_transform(&t, scale, scale);
    al_rotate_transform(&t, (flip ? -angleDeg : angleDeg) * ALLEGRO_PI / 180.0f);
    al_translate_transform(&t, px, y);
    al_compose_transform(&t, &old);
    al_use_transform(&t);
    UiDraw::outlinedText(res.font(AssetPaths::FONT_CHINESE, size), fade(fill, alpha), fade(outline, alpha), px, y,
                         align, text, std::max(2, size / 16));
    al_use_transform(&old);
}

void UltimateCutIn::fillRect(float x1, float y1, float x2, float y2, ALLEGRO_COLOR c) const {
    float a = sx(x1);
    float b = sx(x2);
    al_draw_filled_rectangle(std::min(a, b), y1, std::max(a, b), y2, c);
}
