#pragma once

#include "core/Scene.h"
#include "ui/ButtonMenu.h"

// 模式選擇：故事模式（固定三關）／自由模式（大廳自選）／返回
class ModeSelectScene : public Scene {
public:
    explicit ModeSelectScene(Game& game);

    void onEnter() override;
    void update(double dt) override;
    void draw() override;

private:
    ButtonMenu menu;
};
