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
    {true, GameId::Crown, "Stage 1", ""},
    {false, GameId::Crown, "劇情", "沒搶到的人不甘心，發起決鬥！\n（劇情系統由組員 B 實作）"},
    {true, GameId::Fighting, "Stage 2", ""},
    {false, GameId::Crown, "劇情", "兩人取得宿舍資格，但宿舍資源不足！\n下一場比賽將決定宿舍設備與物資。\n（劇情系統由組員 B 實作）"},
    {true, GameId::Dandori, "Stage 3", ""},
    {false, GameId::Crown, "結局", "宿舍物資爭奪戰結束，兩人迎向各自的宿舍生活。\n（結局畫面由組員 B 實作）"},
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
    std::string title = s.title;
    if (s.isGame) title += " - " + SceneFactory::gameName(s.game);
    std::string text = s.isGame ? "這一關還在製作中，先跳過。" : s.text;
    game.scenes().changeScene(
        std::make_unique<PlaceholderScene>(game, title, text, [&game]() { StoryFlow::next(game); }));
}
