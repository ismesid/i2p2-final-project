#pragma once

#include "core/Scene.h"

// 開場畫面：封面 + 閃爍的「按任意鍵開始」
class TitleScene : public Scene {
public:
    explicit TitleScene(Game& game);

    void onEnter() override;
    void update(double dt) override;
    void draw() override;

    // 主選單也會畫同一個封面（背景 + 標題），所以做成共用函式
    static void drawCover(Game& game, float dim, bool compact);

private:
    double timer = 0;
};
