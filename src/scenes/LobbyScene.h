#pragma once

#include "core/Scene.h"
#include "ui/ButtonMenu.h"

#include <allegro5/allegro.h>

// 自由模式大廳，上排遊戲卡片、下排功能按鈕。
// 小遊戲按鈕能不能按只看 SceneFactory::isAvailable()
class LobbyScene : public Scene {
public:
    explicit LobbyScene(Game& game);

    void onEnter() override;
    void update(double dt) override;
    void draw() override;

private:
    void moveInRow(int first, int count, int step);
    ButtonMenu menu;
    ALLEGRO_BITMAP* previews[3]{}; // 由 ResourceManager 持有
    int lastGame = 0;
    int lastAction = 3;
    bool leaving = false;
};
