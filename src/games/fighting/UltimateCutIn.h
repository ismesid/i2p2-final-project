#pragma once

#include "entities/CharacterInfo.h"
#include "utils/Vec2.h"

#include <allegro5/allegro.h>

#include <memory>
#include <string>

class ResourceManager;

// 大招演出（計畫 011）：重攻擊發動時凍結全場，分兩段演出，演完才恢復戰鬥
//   ① 起手（windup）：還在戰場上，場景變暗，只有發動者亮著演自己的起手影格＋小特效
//   ② 滿版（scene）：整個畫面換成該角色的插畫與分鏡
// 這個父類別負責「計時、分段、共用的畫圖工具」；每個角色的子類別只寫自己的分鏡（多型）
// FightingGame 只透過父類別的函式使用它，不需要知道是哪個角色
class UltimateCutIn {
public:
    // flip = 發動者面向左：插畫水平翻轉、畫面左右鏡射（文字不翻）
    UltimateCutIn(ResourceManager& res, const char* artPath, bool flip);
    virtual ~UltimateCutIn() = default;

    // 依角色建立對應的子類別（工廠函式）
    static std::unique_ptr<UltimateCutIn> create(CharacterId id, ResourceManager& res, bool flip);

    void update(double dt);
    bool isFinished() const;
    bool inWindup() const;
    double windupProgress() const;   // 0 → 1：給發動者選起手影格

    // ① 起手：遮罩與腳下光圈（畫在場景上、發動者下面）
    double windupElapsed() const;    // 起手段已經過幾秒（真實時間，給鏡頭拉近用）
    void drawWindupBackdrop() const;                  // 全螢幕壓暗（在鏡頭轉換外畫）
    void drawWindupSpotlight(const Vec2& feet) const;  // 腳下光圈（在鏡頭轉換內畫）
    // ① 起手：發動者身上的特效（畫在發動者上面）。facing = +1 朝右、-1 朝左
    void drawWindupEffects(const Vec2& feet, int facing);
    // ② 滿版（蓋住整個畫面，含 HUD）
    void drawFullScreen();

protected:
    virtual double windupTime() const = 0;
    virtual double sceneTime() const = 0;
    virtual double holdAt() const = 0;   // 滿版段在第幾秒定格（標題打完、退場之前）
    // t = 這一段開始後經過的秒數
    virtual void drawWindupFx(double t, const Vec2& feet, int facing) = 0;
    virtual void drawScene(double t) = 0;

    // ── 子類別共用的小工具 ──
    static double progress(double t, double from, double to);   // (t - from) / (to - from)，夾在 0～1
    static double easeOut(double x);                             // 先快後慢
    static ALLEGRO_COLOR fade(ALLEGRO_COLOR c, float alpha);     // 半透明（Allegro 預設是預乘 alpha）
    static void fillScreen(ALLEGRO_COLOR c);
    // 以 5 欄 × 7 列的字串畫像素圖形（'#' = 一格），(x, y) 是左上角
    static void drawPixelShape(const char* const rows[7], float x, float y, float cell, ALLEGRO_COLOR fill,
                               ALLEGRO_COLOR outline);

    // 戰場內的小對話泡泡（白底黑框），(cx, cy) 是中心；起手特效用，畫在角色頭上（不鏡射）
    static void drawBubble(float cx, float cy, float w, float h);
    // 戰場內的小文字（不鏡射）
    void drawSmallText(const std::string& text, float x, float y, int size, ALLEGRO_COLOR fill) const;

    float sx(float x) const;   // 翻轉時把畫面 x 座標左右鏡射
    // 插畫：以畫面中心為準縮放 scale，再位移 (dx, dy)
    void drawArt(double scale, double dx, double dy, float alpha) const;
    // 招式名：align 用 ALLEGRO_ALIGN_LEFT / CENTRE / RIGHT（翻轉時左右對調）
    // scale = 以 (x, y) 為中心縮放（砸下來的效果）；angleDeg = 旋轉角度（歪斜的字）
    void drawTitle(const std::string& text, float x, float y, int size, ALLEGRO_COLOR fill, ALLEGRO_COLOR outline,
                   float alpha, int align, float scale = 1, float angleDeg = 0) const;
    // 填滿矩形（x 會跟著翻轉鏡射）
    void fillRect(float x1, float y1, float x2, float y2, ALLEGRO_COLOR c) const;

    ResourceManager& res;
    ALLEGRO_BITMAP* art;
    bool flip;

private:
    double windupDuration() const;   // 真實起手時間＝設計時間 × 放慢倍率
    double timer = 0;
    double holdZoom = 0;             // 定格期間插畫額外慢慢推近（0→1）
};
