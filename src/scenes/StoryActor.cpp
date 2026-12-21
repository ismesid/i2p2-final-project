#include "scenes/StoryActor.h"

#include "core/AssetPaths.h"
#include "core/Game.h"
#include "core/ResourceManager.h"

#include <allegro5/allegro_primitives.h>

#include <algorithm>
#include <cmath>
#include <utility>

namespace {
const double PI = 3.14159265358979;

// 動畫秒數與幅度（集中在這裡方便調整）
const double WALK_SECONDS = 0.8;
const double WALK_FAST_SECONDS = 0.4;
const double MOVE_SECONDS = 0.5;
const double WALK_FPS = 8;
const double IDLE_TALK_FPS = 4;        // 說話時待機兩格輪播
const double BOUNCE_SECONDS = 0.12;    // 每個字彈一下
const float BOUNCE_PX = 3;
const double HOP_SECONDS = 0.25;
const float HOP_PX = 14;
const double SHAKE_SECONDS = 0.4;
const float SHAKE_PX = 4;
const double EMOTE_SECONDS = 1.0;
const double POP_SECONDS = 0.15;
const double BREATH_PERIOD = 2.4;
const double BLINK_SECONDS = 0.12;
const float DIM_SHRINK = 0.95f;
const float OFFSCREEN_MARGIN = 160;    // 走出畫面多遠才算消失

// M2 新立繪：3×3 格，列＝表情、欄＝閉嘴／張嘴／閉眼
std::string portraitSheetPath(const std::string& key) { return "assets/images/story/portrait_" + key + ".png"; }

// 0→1 的緩動（先快後慢）
double easeOut(double t) { return 1 - (1 - t) * (1 - t); }
}  // namespace

// ═════════════════════════ StoryActor ═════════════════════════

StoryActor::StoryActor(std::string characterKey, std::string displayName, float homeX)
    : characterKey(std::move(characterKey)), displayName(std::move(displayName)), homeX(homeX), posX(homeX) {
    // 每個角色用不同的亂數種子，眨眼才不會同步
    randomState = 12345;
    for (char c : this->characterKey) randomState = randomState * 31 + static_cast<unsigned char>(c);
    blinkTimer = 1.5 + (randomState % 100) / 100.0;
    hasPortraitSheet = al_filename_exists(portraitSheetPath(this->characterKey).c_str());
}

void StoryActor::enter(int fromSide, bool edge, bool instant) {
    visible = true;
    hideWhenArrived = false;
    // edge：只走到畫面右緣，露出一半（偷看）
    float destination = edge ? Game::SCREEN_W - 25.0f : homeX;
    if (instant) {
        posX = destination;
        walkTime = 0;
        return;
    }
    startX = (fromSide < 0) ? -OFFSCREEN_MARGIN : Game::SCREEN_W + OFFSCREEN_MARGIN;
    posX = startX;
    targetX = destination;
    walkTime = WALK_SECONDS;
    walkTimer = 0;
}

void StoryActor::exitTo(int side, bool fast) {
    if (!visible) return;
    startX = posX;
    targetX = (side < 0) ? -OFFSCREEN_MARGIN : Game::SCREEN_W + OFFSCREEN_MARGIN;
    walkTime = fast ? WALK_FAST_SECONDS : WALK_SECONDS;
    walkTimer = 0;
    hideWhenArrived = true;
}

void StoryActor::moveTo(float newX) {
    if (!visible) return;
    startX = posX;
    targetX = newX;
    walkTime = MOVE_SECONDS;
    walkTimer = 0;
    hideWhenArrived = false;
}

void StoryActor::hide() {
    visible = false;
    walkTime = 0;
    emote = Emote::None;
}

void StoryActor::setPose(ActorPose newPose) {
    pose = newPose;
    if (newPose == ActorPose::Win) hopsLeft = 2;   // 勝利姿勢：連跳兩下
}

void StoryActor::setSilhouette(bool on) { silhouette = on; }
void StoryActor::shake() { shakeTimer = SHAKE_SECONDS; }

void StoryActor::hop() {
    if (hopTimer <= 0) hopTimer = HOP_SECONDS;
}

void StoryActor::showEmote(Emote kind) {
    emote = kind;
    emoteTimer = EMOTE_SECONDS;
}

void StoryActor::finishMovement() {
    if (walkTime <= 0) return;
    posX = targetX;
    walkTime = 0;
    if (hideWhenArrived) visible = false;
}

void StoryActor::setSpeaking(bool isSpeaking) {
    speaking = isSpeaking;
    if (!speaking) {
        mouthMoving = false;
        mouthOpen = false;
    }
}

void StoryActor::setExpression(Expression expr) {
    if (expr != expression) popTimer = POP_SECONDS;
    expression = expr;
}

void StoryActor::onCharsTyped(int count) {
    if (count > 0) bounceTimer = BOUNCE_SECONDS;
}

void StoryActor::setMouthMoving(bool moving) {
    if (!moving) mouthOpen = false;
    if (moving && !mouthMoving) {
        mouthOpen = true;          // 一開口就張嘴
        mouthTimer = mouthInterval();
    }
    mouthMoving = moving;
}

void StoryActor::update(double dt) {
    clock += dt;

    // 走路：線性移動（走路影格本身就有節奏感）
    if (walkTime > 0) {
        walkTimer += dt;
        double t = std::min(1.0, walkTimer / walkTime);
        posX = static_cast<float>(startX + (targetX - startX) * t);
        if (t >= 1) {
            walkTime = 0;
            if (hideWhenArrived) visible = false;
        }
    }

    bounceTimer = std::max(0.0, bounceTimer - dt);
    shakeTimer = std::max(0.0, shakeTimer - dt);
    popTimer = std::max(0.0, popTimer - dt);
    if (emoteTimer > 0) {
        emoteTimer -= dt;
        if (emoteTimer <= 0) emote = Emote::None;
    }
    if (hopTimer > 0) {
        hopTimer -= dt;
        if (hopTimer <= 0 && hopsLeft > 0) {
            hopsLeft--;
            if (hopsLeft > 0) hopTimer = HOP_SECONDS;
        }
    } else if (hopsLeft > 0) {
        hopTimer = HOP_SECONDS;
    }

    // 對嘴：說話中每隔一小段時間開／合一次
    if (mouthMoving) {
        mouthTimer -= dt;
        if (mouthTimer <= 0) {
            mouthOpen = !mouthOpen;
            mouthTimer = mouthInterval();
        }
    }

    // 眨眼：隨機 2~4 秒眨一次，閉眼 0.12 秒
    if (blinkLeft > 0) {
        blinkLeft -= dt;
    } else {
        blinkTimer -= dt;
        if (blinkTimer <= 0) {
            blinkLeft = BLINK_SECONDS;
            randomState = randomState * 1103515245u + 12345u;
            blinkTimer = 2.0 + (randomState >> 16) % 200 / 100.0;
        }
    }
}

void StoryActor::draw(ResourceManager& res, bool dimmed) const {
    if (!visible) return;
    bool flip = false;
    ALLEGRO_BITMAP* bmp = stageFrame(res, flip);
    if (!bmp) return;

    float w = static_cast<float>(al_get_bitmap_width(bmp));
    float h = static_cast<float>(al_get_bitmap_height(bmp));
    float scale = STAGE_SCALE * (dimmed ? DIM_SHRINK : 1.0f);
    // 呼吸：高度在 1.00～1.01 之間慢慢變化（以腳底為基準）
    float breath = 1.0f + 0.01f * static_cast<float>(std::sin(clock * 2 * PI / BREATH_PERIOD));
    float dw = w * scale;
    float dh = h * scale * breath;

    float offsetY = 0;
    if (bounceTimer > 0) offsetY -= BOUNCE_PX * static_cast<float>(std::sin(bounceTimer / BOUNCE_SECONDS * PI));
    if (hopTimer > 0) offsetY -= HOP_PX * static_cast<float>(std::sin(hopTimer / HOP_SECONDS * PI));
    float offsetX = 0;
    if (shakeTimer > 0) offsetX = SHAKE_PX * static_cast<float>(std::sin(shakeTimer * 70));

    float left = posX - dw / 2 + offsetX;
    float top = FEET_Y - dh + offsetY;

    ALLEGRO_COLOR tint = al_map_rgb(255, 255, 255);
    if (silhouette) tint = al_map_rgb(0, 0, 0);
    else if (dimmed) tint = al_map_rgb_f(0.5f, 0.5f, 0.56f);
    al_draw_tinted_scaled_bitmap(bmp, tint, 0, 0, w, h, left, top, dw, dh, flip ? ALLEGRO_FLIP_HORIZONTAL : 0);

    // 抱著蝸牛殼（計畫 013 M3）：有抱殼圖時殼已經在圖裡；沒有就在胸前（腰部高度）補畫，不再畫在頭上
    if (pose == ActorPose::Shell && !frameShowsShell()) {
        ALLEGRO_BITMAP* shellBmp = res.bitmap("assets/images/objects/snail_shell.png");
        float sw = static_cast<float>(al_get_bitmap_width(shellBmp));
        float sh = static_cast<float>(al_get_bitmap_height(shellBmp));
        float shellScale = 70.0f / std::max(sw, sh);
        float cy = FEET_Y + offsetY - dh * 0.42f;
        al_draw_scaled_bitmap(shellBmp, 0, 0, sw, sh, posX + offsetX - sw * shellScale / 2, cy - sh * shellScale / 2,
                              sw * shellScale, sh * shellScale, 0);
    }

    if (emote != Emote::None) drawEmote(posX, top - 12);
}

void StoryActor::drawEmote(float cx, float top) const {
    // 出現時彈一下：前 0.15 秒從 0.6 倍放大到 1 倍
    double age = EMOTE_SECONDS - emoteTimer;
    float s = (age < 0.15) ? static_cast<float>(0.6 + 0.4 * easeOut(age / 0.15)) : 1.0f;
    float cy = top - 30;
    ALLEGRO_COLOR black = al_map_rgb(30, 20, 25);
    ALLEGRO_COLOR white = al_map_rgb(255, 252, 240);

    auto bubble = [&](ALLEGRO_COLOR fill) {
        al_draw_filled_rounded_rectangle(cx - 24 * s, cy - 24 * s, cx + 24 * s, cy + 24 * s, 8 * s, 8 * s, fill);
        al_draw_rounded_rectangle(cx - 24 * s, cy - 24 * s, cx + 24 * s, cy + 24 * s, 8 * s, 8 * s, black, 3);
        al_draw_filled_triangle(cx - 8 * s, cy + 22 * s, cx + 8 * s, cy + 22 * s, cx, cy + 34 * s, black);
    };

    switch (emote) {
    case Emote::Exclaim:   // 黃底「！」
        bubble(al_map_rgb(255, 214, 70));
        al_draw_filled_rectangle(cx - 4 * s, cy - 16 * s, cx + 4 * s, cy + 5 * s, black);
        al_draw_filled_rectangle(cx - 4 * s, cy + 9 * s, cx + 4 * s, cy + 16 * s, black);
        break;
    case Emote::Question:  // 白底「？」（用線段拼出問號，不靠字型）
        bubble(white);
        al_draw_arc(cx, cy - 6 * s, 9 * s, -PI, PI * 1.4, black, 5 * s);
        al_draw_line(cx + 2 * s, cy + 1 * s, cx, cy + 6 * s, black, 5 * s);
        al_draw_filled_rectangle(cx - 3 * s, cy + 11 * s, cx + 3 * s, cy + 17 * s, black);
        break;
    case Emote::Sweat: {   // 藍色汗滴（頭的右上方）
        float x = cx + 46, y = cy + 20;
        al_draw_filled_triangle(x, y - 18 * s, x - 9 * s, y, x + 9 * s, y, al_map_rgb(120, 190, 255));
        al_draw_filled_circle(x, y + 2 * s, 9.5f * s, al_map_rgb(120, 190, 255));
        al_draw_filled_circle(x - 3 * s, y + 1 * s, 3 * s, white);
        break;
    }
    case Emote::Anger: {   // 紅色十字青筋（四段弧）
        float x = cx + 44, y = cy + 14;
        ALLEGRO_COLOR red = al_map_rgb(230, 50, 50);
        for (int i = 0; i < 4; i++) {
            float ox = (i % 2 == 0 ? -1.0f : 1.0f) * 9 * s;
            float oy = (i < 2 ? -1.0f : 1.0f) * 9 * s;
            double start = std::atan2(-oy, -ox) - PI / 4;
            al_draw_arc(x + ox, y + oy, 8 * s, start, PI / 2, red, 5 * s);
        }
        break;
    }
    case Emote::Note:      // 音符
        bubble(white);
        al_draw_filled_ellipse(cx - 5 * s, cy + 9 * s, 7 * s, 5 * s, black);
        al_draw_line(cx + 1 * s, cy + 9 * s, cx + 1 * s, cy - 15 * s, black, 3 * s);
        al_draw_line(cx + 1 * s, cy - 15 * s, cx + 11 * s, cy - 9 * s, black, 4 * s);
        break;
    case Emote::Dots:      // 「…」
        bubble(white);
        for (int i = -1; i <= 1; i++) al_draw_filled_circle(cx + i * 11 * s, cy, 4 * s, black);
        break;
    case Emote::None:
        break;
    }
}

void StoryActor::drawPortrait(ResourceManager& res, float x, float y, float size, bool faceLeft) const {
    // 換表情彈一下、說話者從外側滑進來
    float pop = (popTimer > 0) ? 1.0f + 0.05f * static_cast<float>(std::sin(popTimer / POP_SECONDS * PI)) : 1.0f;
    float breath = 1.0f + 0.01f * static_cast<float>(std::sin(clock * 2 * PI / BREATH_PERIOD));
    float drawSize = size * pop;
    float dh = drawSize * breath;
    float left = x + (size - drawSize) / 2;
    float top = y + size - dh;   // 底邊固定在對話框上

    ALLEGRO_COLOR tint = silhouette ? al_map_rgb(0, 0, 0) : al_map_rgb(255, 255, 255);
    int flags = faceLeft ? ALLEGRO_FLIP_HORIZONTAL : 0;

    // 有 M2 新立繪就用新立繪（對嘴、眨眼、表情）；沒有就用暫代立繪
    if (hasPortraitSheet) {
        ALLEGRO_BITMAP* sheet = res.bitmap(portraitSheetPath(characterKey));
        float cell = al_get_bitmap_width(sheet) / 3.0f;
        int column = 0;
        if (blinkLeft > 0) column = 2;
        else if (mouthOpen) column = 1;
        // 立繪只有一列（只做 normal）時，其他表情也用第一列
        int rows = static_cast<int>(al_get_bitmap_height(sheet) / cell);
        int row = static_cast<int>(expression);
        if (row >= rows) row = 0;
        al_draw_tinted_scaled_bitmap(sheet, tint, column * cell, row * cell, cell, cell, left, top, drawSize, dh,
                                     flags);
        return;
    }
    float sx = 0, sy = 0, sw = 0, sh = 0;
    ALLEGRO_BITMAP* bmp = fallbackPortrait(res, sx, sy, sw, sh);
    if (!bmp) return;
    al_draw_tinted_scaled_bitmap(bmp, tint, sx, sy, sw, sh, left, top, drawSize, dh, flags);
}

bool StoryActor::isVisible() const { return visible; }
bool StoryActor::isMoving() const { return walkTime > 0; }
float StoryActor::x() const { return posX; }

const std::string& StoryActor::key() const { return characterKey; }
const std::string& StoryActor::name() const { return displayName; }
void StoryActor::setName(const std::string& newName) { displayName = newName; }

bool StoryActor::isWalking() const { return walkTime > 0; }
int StoryActor::walkDirection() const { return (targetX >= startX) ? 1 : -1; }
int StoryActor::walkFrame() const { return static_cast<int>(walkTimer * WALK_FPS) % 4; }
int StoryActor::idleFrame() const { return speaking ? static_cast<int>(clock * IDLE_TALK_FPS) % 2 : 0; }
bool StoryActor::facingRight() const { return posX < Game::SCREEN_W / 2.0f; }
ActorPose StoryActor::currentPose() const { return pose; }

// ═════════════════════════ PlayerActor ═════════════════════════

PlayerActor::PlayerActor(CharacterId id, float homeX)
    : StoryActor(CharacterInfo::get(id).key(), CharacterInfo::get(id).displayName(), homeX),
      characterId(id),
      hasCarryFrames(CharacterInfo::get(id).hasAllFrames("carry")) {}   // 和搶蝸牛殼同一個規則：16 張都在才用

bool PlayerActor::frameShowsShell() const { return hasCarryFrames; }

std::string PlayerActor::blipSound() const { return "assets/audio/sfx/story_blip_" + key() + ".wav"; }

double PlayerActor::textSpeed() const {
    // 個性：Roachy 講話快、Bob 講話慢
    if (characterId == CharacterId::Roachy) return 36;
    if (characterId == CharacterId::Bob) return 22;
    return 30;
}

double PlayerActor::mouthInterval() const {
    if (characterId == CharacterId::Roachy) return 0.08;
    if (characterId == CharacterId::Bob) return 0.14;
    return 0.1;
}

ALLEGRO_BITMAP* PlayerActor::stageFrame(ResourceManager& res, bool& flip) const {
    const std::string folder = "assets/images/characters/" + key() + "/";
    // 走路：用四方向走路圖（本身就有方向，不用翻轉）
    if (isWalking()) {
        flip = false;
        const char* dir = walkDirection() > 0 ? "right" : "left";
        // 抱著殼走路：用抱殼走路圖（計畫 013 M3）
        const char* kind = (currentPose() == ActorPose::Shell && hasCarryFrames) ? "carry_" : "walk_";
        return res.bitmap(folder + kind + dir + "_" + std::to_string(walkFrame()) + ".png");
    }
    // 站著：用對打的側身影格（原圖面向右；站右邊的人翻轉成面向左）
    flip = !facingRight();
    switch (currentPose()) {
    case ActorPose::Win: return res.bitmap(folder + "fight_ult_2.png");
    case ActorPose::Lose: return res.bitmap(folder + "fight_hit_0.png");
    // 抱殼站著：抱殼走路圖的第 0 格（面向右，站右邊的人照上面的規則翻轉）；沒有抱殼圖就用對打站姿，殼在 draw() 補畫
    case ActorPose::Shell:
        return res.bitmap(folder + (hasCarryFrames ? "carry_right_0.png" : "fight_idle_0.png"));
    default: return res.bitmap(folder + "fight_idle_" + std::to_string(idleFrame()) + ".png");
    }
}

ALLEGRO_BITMAP* PlayerActor::fallbackPortrait(ResourceManager& res, float& sx, float& sy, float& sw,
                                              float& sh) const {
    // 暫代立繪：取正面走路圖的上半部（頭＋肩膀）
    ALLEGRO_BITMAP* bmp = res.bitmap("assets/images/characters/" + key() + "/walk_down_0.png");
    sw = static_cast<float>(al_get_bitmap_width(bmp));
    sh = sw;
    sx = 0;
    sy = 0;
    return bmp;
}

// ═════════════════════════ KaoActor ═════════════════════════

KaoActor::KaoActor(float homeX) : StoryActor("kao", "高維園", homeX) {}

std::string KaoActor::blipSound() const { return "assets/audio/sfx/story_blip_kao.wav"; }
double KaoActor::textSpeed() const { return 26; }
double KaoActor::mouthInterval() const { return 0.12; }

ALLEGRO_BITMAP* KaoActor::stageFrame(ResourceManager& res, bool& flip) const {
    const std::string folder = "assets/images/characters/dorm_supervisor/";
    flip = false;
    if (isWalking()) {
        const char* dir = walkDirection() > 0 ? "right" : "left";
        return res.bitmap(folder + "walk_" + dir + "_" + std::to_string(walkFrame()) + ".png");
    }
    if (currentPose() == ActorPose::Back) return res.bitmap(folder + "walk_up_0.png");
    return res.bitmap(folder + "walk_down_0.png");
}

ALLEGRO_BITMAP* KaoActor::fallbackPortrait(ResourceManager& res, float& sx, float& sy, float& sw, float& sh) const {
    ALLEGRO_BITMAP* bmp = res.bitmap("assets/images/characters/dorm_supervisor/walk_down_0.png");
    sw = static_cast<float>(al_get_bitmap_width(bmp));
    sh = sw;
    sx = 0;
    sy = 0;
    return bmp;
}
