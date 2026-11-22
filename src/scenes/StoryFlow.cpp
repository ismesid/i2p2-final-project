#include "scenes/StoryFlow.h"

#include "core/Game.h"
#include "scenes/MainMenuScene.h"
#include "scenes/PlaceholderScene.h"
#include "scenes/SceneFactory.h"

#include <memory>
#include <string>

namespace {
// 故事中的每一步：劇情或小遊戲
struct StoryStep {
    bool isGame;
    GameId game;
    const char* title;
    const char* text;
};

const StoryStep STEPS[] = {
    {false, GameId::Crown, "序章", "清大宿舍永遠不夠住……\n傳說擁有「魔幻蝸牛殼」的人保證抽中宿舍！\n（劇情系統由組員 B 實作）"},
    {true, GameId::Crown, "第一關 搶蝸牛殼", ""},
    {false, GameId::Crown, "劇情", "沒搶到的人不甘心，發起決鬥！\n（劇情系統由組員 B 實作）"},
    {true, GameId::Fighting, "第二關 蝸牛殼保衛戰", ""},
    {false, GameId::Crown, "劇情", "蝸牛殼大發慈悲，讓兩個人都入住……\n但宿舍沒有暖氣！\n（劇情系統由組員 B 實作）"},
    {true, GameId::Knitting, "第三關 寒冬織圍巾", ""},
    {false, GameId::Crown, "結局", "兩人圍著親手織的圍巾，在宿舍度過冬天。\n（結局畫面由組員 B 實作）"},
};
const int STEP_COUNT = sizeof(STEPS) / sizeof(STEPS[0]);
}  // namespace

void StoryFlow::start(Game& game) {
    game.session().mode = GameMode::Story;
    goToStep(game, 0);
}

void StoryFlow::next(Game& game) { goToStep(game, game.session().storyStep + 1); }

void StoryFlow::goToStep(Game& game, int step) {
    game.session().storyStep = step;
    if (step >= STEP_COUNT) {
        // 故事結束 → 回主選單
        game.scenes().changeScene(std::make_unique<MainMenuScene>(game));
        return;
    }

    const StoryStep& s = STEPS[step];
    if (s.isGame && SceneFactory::isAvailable(s.game)) {
        game.scenes().changeScene(SceneFactory::createMiniGame(s.game, game));
        return;
    }

    // 劇情，或還沒做好的小遊戲：顯示佔位畫面，確認後前往下一步
    std::string text = s.isGame ? "這一關還在製作中，先跳過。" : s.text;
    game.scenes().changeScene(
        std::make_unique<PlaceholderScene>(game, s.title, text, [&game]() { StoryFlow::next(game); }));
}
