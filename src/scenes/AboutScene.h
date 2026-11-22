#pragma once

#include "core/Scene.h"

#include <string>
#include <vector>

// 關於：製作人員與素材來源（文字讀自 assets/data/about.txt，單頁）
class AboutScene : public Scene {
public:
    explicit AboutScene(Game& game);

    void update(double dt) override;
    void draw() override;

private:
    std::vector<std::string> lines;
};
