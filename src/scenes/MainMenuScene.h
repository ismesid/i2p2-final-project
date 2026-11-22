#pragma once

#include "core/Scene.h"
#include "ui/ButtonMenu.h"

// 主選單：開始遊戲 / 關於 / 設定 / 排行榜 / 離開
class MainMenuScene : public Scene {
public:
    explicit MainMenuScene(Game& game);

    void onEnter() override;
    void update(double dt) override;
    void draw() override;

private:
    ButtonMenu menu;
};
