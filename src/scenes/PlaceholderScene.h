#pragma once

#include "core/Scene.h"
#include "ui/ButtonMenu.h"

#include <functional>
#include <string>

// 通用佔位畫面：顯示標題與說明，按「確認」後執行傳進來的動作
// 用在：設定、排行榜（組員 B）、故事劇情與結局（組員 B）、還沒做好的關卡
class PlaceholderScene : public Scene {
public:
    PlaceholderScene(Game& game, const std::string& title, const std::string& message,
                     std::function<void()> onConfirm);

    void update(double dt) override;
    void draw() override;

private:
    std::string title;
    std::string message;
    std::function<void()> onConfirm;
    ButtonMenu menu;
    bool done = false;
};
