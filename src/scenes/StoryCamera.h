#pragma once

#include <allegro5/allegro.h>

// 劇情的鏡頭（分鏡，計畫 012）
//
// 做法：畫「舞台層」（背景＋角色）之前套一個 ALLEGRO_TRANSFORM（放大＋平移），
// 畫完換回原本的 transform，對話框等 UI 就不會跟著縮放。
// 鏡頭切換用 0.35 秒的緩動過渡（像攝影機推過去），也可以硬切（cut）。
//
// 另外管理三種「全畫面效果」：上下電影黑邊、白閃、震動。
class StoryCamera {
public:
    StoryCamera();

    // ── 鏡位 ──
    void wide(bool cut);                              // 全景：1 倍
    void closeOn(float x, float y, bool cut);         // 推近：1.6 倍對準 (x, y)
    void two(float x1, float x2, bool cut);           // 雙人：1.25 倍對準兩人中點
    void pan(bool toRight);                           // 橫移：1.15 倍，2.5 秒從一側移到另一側
    void snap();                                      // 鏡位立刻到目標
    void snapEffects();                               // 黑邊立刻到位（快轉用）

    // ── 效果 ──
    void setLetterbox(bool on);
    void flash();
    void quake();

    void update(double dt);

    // 套用鏡頭：saved 存原本的 transform，畫完舞台後呼叫 end(saved) 換回去
    void begin(ALLEGRO_TRANSFORM& saved) const;
    void end(const ALLEGRO_TRANSFORM& saved) const;

    void drawLetterbox() const;   // 畫在對話框底下
    void drawFlash() const;       // 畫在最上面

private:
    void setTarget(float zoom, float x, float y, bool cut);
    // 讓畫面不要露出背景外面
    void clampCenter(float zoom, float& x, float& y) const;

    // 目前與目標鏡位（中心點是舞台座標）
    float zoom = 1, centerX, centerY;
    float fromZoom = 1, fromX, fromY;
    float toZoom = 1, toX, toY;
    double moveTime = 0, moveTimer = 0;
    bool panning = false;

    double letterbox = 0;        // 0（沒有）→ 1（完全滑入）
    bool letterboxOn = false;
    double flashTimer = 0;
    double quakeTimer = 0;
};
