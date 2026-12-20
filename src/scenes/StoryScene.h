#pragma once

#include "core/Scene.h"
#include "scenes/StoryDialogue.h"

#include <array>
#include <functional>
#include <string>

struct ALLEGRO_BITMAP;

class StoryScene : public Scene {
public:
    StoryScene(Game& game, StoryChapter chapter, Outcome outcome, std::function<void()> onFinish);
    void onEnter() override;
    void update(double dt) override;
    void draw() override;
    void applyDebugOption(const std::string& key, const std::string& value) override;

private:
    StoryChapter chapter;
    StoryDialogue dialogue;
    std::function<void()> onFinish;
    ALLEGRO_BITMAP* background = nullptr;
    ALLEGRO_BITMAP* landmark = nullptr;
    ALLEGRO_BITMAP* shell = nullptr;
    std::array<ALLEGRO_BITMAP*, 2> portraits{};
    std::array<std::string, 2> names;
    bool finished = false;
};
