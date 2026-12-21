#include "scenes/StoryFlow.h"

#include "core/Game.h"
#include "scenes/MainMenuScene.h"
#include "scenes/NameEntryScene.h"
#include "scenes/PlaceholderScene.h"
#include "scenes/SceneFactory.h"
#include "scenes/StoryScene.h"

#include <memory>
#include <string>

namespace {
// 故事中的每一步：劇情或小遊戲
struct StoryStep {
    bool isGame;
    GameId game;
    int stage;   // 小遊戲是第幾關（0~2）；劇情填 -1
};

const StoryStep STEPS[] = {
    {false, GameId::Crown, -1},      // 0 序章
    {true, GameId::Crown, 0},        // 1 第一關 搶蝸牛殼
    {false, GameId::Crown, -1},      // 2 第一關後
    {true, GameId::Fighting, 1},     // 3 第二關 對打
    {false, GameId::Crown, -1},      // 4 第二關後（校長現身）
    {true, GameId::Dandori, 2},      // 5 第三關 宿舍物資爭奪戰
    {false, GameId::Crown, -1},      // 6 結局
};
const int STEP_COUNT = sizeof(STEPS) / sizeof(STEPS[0]);

// P1Win／P2Win 以外（平手，或第三關日後可能出現的合作結果）一律當平手
bool hasWinner(Outcome o) { return o == Outcome::P1Win || o == Outcome::P2Win; }
}  // namespace

void StoryFlow::start(Game& game) {
    GameSession& s = game.session();
    s.mode = GameMode::Story;
    s.lastResult = GameResult{};
    s.skipNextControlsGuide = false;
    for (auto& result : s.storyResults) result = GameResult{};
    for (Outcome& o : s.storyOutcomes) o = Outcome::Draw;
    goToStep(game, 0);
}

void StoryFlow::next(Game& game) {
    GameSession& s = game.session();
    // 剛打完一關（結算畫面按 Next Stage）→ 記下這一關的結果給劇情用。
    // 比對 game，避免異常流程把別關的舊結果寫進來；Restart 重打時記到的是最後一次的結果
    if (s.storyStep >= 0 && s.storyStep < STEP_COUNT) {
        const StoryStep& current = STEPS[s.storyStep];
        if (current.isGame && s.lastResult.game == current.game) {
            s.storyOutcomes[current.stage] = s.lastResult.outcome;
            s.storyResults[current.stage] = s.lastResult;
        }
    }
    goToStep(game, s.storyStep + 1);
}

std::vector<std::string> StoryFlow::scenesForStep(int step, const Outcome outcomes[3]) {
    switch (step) {
    case 0:
        return {"prologue"};
    case 2:
        // 搶蝸牛殼目前不會平手；after1_draw 是保險用
        return {hasWinner(outcomes[0]) ? "after1" : "after1_draw"};
    case 4: {
        // 只看第二關：平手 → draw；勝方和第一關一樣 → 守住；否則（含第一關平手）→ 搶走
        if (!hasWinner(outcomes[1])) return {"after2_draw", "after2_common"};
        const bool defended = outcomes[1] == outcomes[0];
        return {defended ? "after2_defend" : "after2_steal", "after2_waitlist", "after2_common"};
    }
    case 6:
        if (!hasWinner(outcomes[2])) return {"ending_draw", "ending_common"};
        if (hasWinner(outcomes[0]) && outcomes[0] == outcomes[1] && outcomes[2] != outcomes[0])
            return {"ending_win", "ending_comeback", "ending_common"};
        return {"ending_win", "ending_common"};
    default:
        return {};
    }
}

Outcome StoryFlow::rolesOutcome(int step, const Outcome outcomes[3]) {
    if (step == 2) return outcomes[0];
    if (step == 4) return outcomes[1];
    if (step == 6) return outcomes[2];
    return Outcome::Draw;
}

int StoryFlow::stepFromName(const std::string& name) {
    if (name == "prologue") return 0;
    if (name == "after1") return 2;
    if (name == "after2") return 4;
    if (name == "ending" || name == "comeback") return 6;
    return -1;
}

void StoryFlow::goToStep(Game& game, int step) {
    game.session().storyStep = step;
    if (step >= STEP_COUNT) {
        for (const auto& result : game.session().storyResults) {
            if (result.recordable()) {
                game.scenes().changeScene(std::make_unique<NameEntryScene>(game));
                return;
            }
        }
        game.scenes().changeScene(std::make_unique<MainMenuScene>(game));
        return;
    }

    const StoryStep& s = STEPS[step];
    if (!s.isGame) {
        const Outcome* outcomes = game.session().storyOutcomes;
        game.scenes().changeScene(std::make_unique<StoryScene>(game, scenesForStep(step, outcomes),
                                                               rolesOutcome(step, outcomes)));
        return;
    }
    if (SceneFactory::isAvailable(s.game)) {
        game.scenes().changeScene(SceneFactory::createMiniGame(s.game, game));
        return;
    }

    // 還沒做好的小遊戲：顯示佔位畫面，確認後前往下一步
    std::string title = "Stage " + std::to_string(s.stage + 1) + " - " + SceneFactory::gameName(s.game);
    game.scenes().changeScene(std::make_unique<PlaceholderScene>(game, title, "這一關還在製作中，先跳過。",
                                                                 [&game]() { StoryFlow::next(game); }));
}
