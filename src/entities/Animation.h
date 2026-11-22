#pragma once

#include <allegro5/allegro.h>

#include <vector>

// 逐格動畫：一串圖片依固定 FPS 輪流顯示
class Animation {
public:
    explicit Animation(double fps = 8);

    void addFrame(ALLEGRO_BITMAP* frame);
    void update(double dt);
    void reset();                      // 回到第 0 格

    ALLEGRO_BITMAP* currentFrame() const;
    int frameIndex() const;
    bool empty() const;

private:
    std::vector<ALLEGRO_BITMAP*> frames;
    double frameTime;                  // 每格秒數
    double timer = 0;
    int index = 0;
};
