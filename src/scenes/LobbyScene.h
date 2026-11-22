#pragma once

#include "core/Scene.h"
#include "ui/ButtonMenu.h"

// 大廳（自由模式）— 最小佔位版本，細節由組員 B 之後重做
// 小遊戲按鈕能不能按只看 SceneFactory::isAvailable()
class LobbyScene : public Scene {
public:
    explicit LobbyScene(Game& game);

    void onEnter() override;
    void update(double dt) override;
    void draw() override;

private:
    ButtonMenu menu;
};
