#include "scenes/StoryFlow.h"

#include "core/Game.h"
#include "scenes/MainMenuScene.h"
#include "scenes/PlaceholderScene.h"
#include "scenes/SceneFactory.h"
#include "scenes/StoryScene.h"

#include <memory>

namespace {
enum Step { PROLOGUE, CROWN, AFTER_CROWN, FIGHTING, AFTER_FIGHTING, SUPPLY, ENDING };
}

void StoryFlow::start(Game& game) {
    game.session().mode = GameMode::Story;
    goToStep(game, PROLOGUE);
}

void StoryFlow::next(Game& game) { goToStep(game, game.session().storyStep + 1); }

void StoryFlow::goToStep(Game& game, int step) {
    auto& session = game.session();
    session.storyStep = step;
    const auto advance = [&game]() { StoryFlow::next(game); };
    switch (step) {
    case PROLOGUE:
        game.scenes().changeScene(std::make_unique<StoryScene>(game, StoryChapter::Prologue, Outcome::Draw, advance));
        break;
    case CROWN:
        game.scenes().changeScene(SceneFactory::createMiniGame(GameId::Crown, game));
        break;
    case AFTER_CROWN:
        game.scenes().changeScene(std::make_unique<StoryScene>(game, StoryChapter::AfterCrown,
                                                               session.lastResult.outcome, advance));
        break;
    case FIGHTING:
        game.scenes().changeScene(SceneFactory::createMiniGame(GameId::Fighting, game));
        break;
    case AFTER_FIGHTING:
        game.scenes().changeScene(std::make_unique<StoryScene>(game, StoryChapter::AfterFighting,
                                                               session.lastResult.outcome, advance));
        break;
    case SUPPLY:
        game.scenes().changeScene(SceneFactory::createMiniGame(GameId::Dandori, game));
        break;
    case ENDING:
        game.scenes().changeScene(
            std::make_unique<PlaceholderScene>(game, "結局", "宿舍物資爭奪戰結束，兩人迎向各自的宿舍生活。", advance));
        break;
    default:
        game.scenes().changeScene(std::make_unique<MainMenuScene>(game));
        break;
    }
}
