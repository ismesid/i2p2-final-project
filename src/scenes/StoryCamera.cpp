#include "scenes/StoryCamera.h"

#include "core/Game.h"

#include <allegro5/allegro_primitives.h>

#include <algorithm>
#include <cmath>

namespace {
const float CLOSE_ZOOM = 1.6f;
const float TWO_ZOOM = 1.25f;
const float PAN_ZOOM = 1.15f;
const double MOVE_SECONDS = 0.35;
const double PAN_SECONDS = 2.5;
const double LETTERBOX_SECONDS = 0.3;
const float LETTERBOX_H = 60;
const double FLASH_SECONDS = 0.15;
const double QUAKE_SECONDS = 0.3;
const float QUAKE_PX = 8;
const float W = static_cast<float>(Game::SCREEN_W);
const float H = static_cast<float>(Game::SCREEN_H);

double easeOut(double t) { return 1 - (1 - t) * (1 - t); }
}  // namespace

StoryCamera::StoryCamera()
    : centerX(W / 2), centerY(H / 2), fromX(W / 2), fromY(H / 2), toX(W / 2), toY(H / 2) {}

void StoryCamera::clampCenter(float z, float& x, float& y) const {
    // 放大 z 倍時，畫面只看得到 (W/z)×(H/z) 的範圍；中心點不能太靠邊
    float halfW = W / 2 / z;
    float halfH = H / 2 / z;
    x = std::clamp(x, halfW, W - halfW);
    y = std::clamp(y, halfH, H - halfH);
}

void StoryCamera::setTarget(float z, float x, float y, bool cut) {
    panning = false;
    clampCenter(z, x, y);
    fromZoom = zoom;
    fromX = centerX;
    fromY = centerY;
    toZoom = z;
    toX = x;
    toY = y;
    moveTimer = 0;
    moveTime = cut ? 0 : MOVE_SECONDS;
    if (cut) snap();
}

void StoryCamera::wide(bool cut) { setTarget(1, W / 2, H / 2, cut); }

void StoryCamera::closeOn(float x, float y, bool cut) { setTarget(CLOSE_ZOOM, x, y, cut); }

// 雙人：中心點偏下，兩人的腳才不會被對話框（y 530 以下）擋住
void StoryCamera::two(float x1, float x2, bool cut) { setTarget(TWO_ZOOM, (x1 + x2) / 2, 380, cut); }

void StoryCamera::pan(bool toRight) {
    // 先硬切到起點，再慢慢移到終點
    float halfW = W / 2 / PAN_ZOOM;
    float startX = toRight ? halfW : W - halfW;
    float endX = toRight ? W - halfW : halfW;
    setTarget(PAN_ZOOM, startX, H / 2, true);
    fromX = startX;
    toX = endX;
    fromZoom = toZoom = PAN_ZOOM;
    fromY = toY = centerY;
    moveTimer = 0;
    moveTime = PAN_SECONDS;
    panning = true;
}

void StoryCamera::snap() {
    zoom = toZoom;
    centerX = toX;
    centerY = toY;
    moveTime = 0;
}

void StoryCamera::snapEffects() { letterbox = letterboxOn ? 1 : 0; }

void StoryCamera::setLetterbox(bool on) { letterboxOn = on; }
void StoryCamera::flash() { flashTimer = FLASH_SECONDS; }
void StoryCamera::quake() { quakeTimer = QUAKE_SECONDS; }

void StoryCamera::update(double dt) {
    if (moveTime > 0) {
        moveTimer += dt;
        double t = std::min(1.0, moveTimer / moveTime);
        // 橫移是等速（像攝影機慢慢搖）；其他鏡頭先快後慢
        double k = panning ? t : easeOut(t);
        zoom = static_cast<float>(fromZoom + (toZoom - fromZoom) * k);
        centerX = static_cast<float>(fromX + (toX - fromX) * k);
        centerY = static_cast<float>(fromY + (toY - fromY) * k);
        if (t >= 1) moveTime = 0;
    }

    double step = dt / LETTERBOX_SECONDS;
    letterbox = letterboxOn ? std::min(1.0, letterbox + step) : std::max(0.0, letterbox - step);
    flashTimer = std::max(0.0, flashTimer - dt);
    quakeTimer = std::max(0.0, quakeTimer - dt);
}

void StoryCamera::begin(ALLEGRO_TRANSFORM& saved) const {
    al_copy_transform(&saved, al_get_current_transform());

    float z = zoom;
    float x = centerX;
    float y = centerY;
    if (quakeTimer > 0) {
        // 震動時多放大一點，邊緣才不會露出黑邊
        z *= 1.02f;
        float strength = static_cast<float>(quakeTimer / QUAKE_SECONDS);
        x += QUAKE_PX * strength * static_cast<float>(std::sin(quakeTimer * 90));
        y += QUAKE_PX * strength * static_cast<float>(std::cos(quakeTimer * 70));
    }

    // 舞台座標 → 先把鏡頭中心移到原點、放大、再移到畫面中央
    ALLEGRO_TRANSFORM camera;
    al_identity_transform(&camera);
    al_translate_transform(&camera, -x, -y);
    al_scale_transform(&camera, z, z);
    al_translate_transform(&camera, W / 2, H / 2);
    al_compose_transform(&camera, &saved);   // 疊在原本的 transform 上（全螢幕縮放不受影響）
    al_use_transform(&camera);
}

void StoryCamera::end(const ALLEGRO_TRANSFORM& saved) const { al_use_transform(&saved); }

void StoryCamera::drawLetterbox() const {
    if (letterbox <= 0) return;
    float h = LETTERBOX_H * static_cast<float>(easeOut(letterbox));
    ALLEGRO_COLOR black = al_map_rgb(0, 0, 0);
    al_draw_filled_rectangle(0, 0, W, h, black);
    al_draw_filled_rectangle(0, H - h, W, H, black);
}

void StoryCamera::drawFlash() const {
    if (flashTimer <= 0) return;
    float a = static_cast<float>(flashTimer / FLASH_SECONDS);
    al_draw_filled_rectangle(0, 0, W, H, al_premul_rgba_f(1, 1, 1, a * 0.85f));
}
