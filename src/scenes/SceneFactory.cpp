#include "scenes/SceneFactory.h"

#include "core/Game.h"
#include "games/crown/CrownGame.h"
#include "games/supply_game/SupplyGame.h"
#include "games/fighting/FightingGame.h"
#include "scenes/AboutScene.h"
#include "scenes/CharacterSelectScene.h"
#include "scenes/LobbyScene.h"
#include "scenes/MainMenuScene.h"
#include "scenes/ModeSelectScene.h"
#include "scenes/PlaceholderScene.h"
#include "scenes/ResultScene.h"
#include "scenes/StoryFlow.h"
#include "scenes/StoryScene.h"
#include "scenes/TitleScene.h"

std::unique_ptr<Scene> SceneFactory::createByName(const std::string& name, Game& game) {
    if (name == "title") return std::make_unique<TitleScene>(game);
    if (name == "menu") return std::make_unique<MainMenuScene>(game);
    if (name == "about") return std::make_unique<AboutScene>(game);
    if (name == "settings") return createSettings(game);
    if (name == "leaderboard") return createLeaderboard(game, false);
    if (name == "mode") return std::make_unique<ModeSelectScene>(game);
    if (name == "lobby") return std::make_unique<LobbyScene>(game);
    if (name == "charselect") return std::make_unique<CharacterSelectScene>(game);
    // D11-B 舊截圖名稱也走 012 的劇本與勝負判斷。
    std::string preview;
    if (game.isScreenshotMode()) {
        if (name == "story-prologue") preview = "prologue";
        if (name == "story-after-crown") preview = "after1";
        if (name == "story-after-fighting") preview = "after2";
        if (name == "story-ending") preview = "ending";
        if (name == "story-comeback") preview = "comeback";
    }
    if (name == "story" || !preview.empty()) {
        // 劇情（計畫 012）：預設播序章，可用 --set scene=／outcome1..3=／skipto= 指定
        GameSession& s = game.session();
        s.mode = GameMode::Story;
        auto scene = std::make_unique<StoryScene>(game, StoryFlow::scenesForStep(0, s.storyOutcomes), Outcome::Draw);
        if (!preview.empty()) {
            scene->applyDebugOption("scene", preview);
            scene->applyDebugOption("outcome", "p1win");
        }
        return scene;
    }
    if (name == "crown") return createMiniGame(GameId::Crown, game);
    if (name == "fighting") return createMiniGame(GameId::Fighting, game);
    if (name == "dandori" || name == "knitting") return createMiniGame(GameId::Dandori, game);
    if (name == "result") {
        // 截圖用的範例結果（可再用 --set outcome= 修改）
        GameResult& r = game.session().lastResult;
        r.game = GameId::Crown;
        r.outcome = Outcome::P1Win;
        r.p1Char = game.session().p1Char;
        r.p2Char = game.session().p2Char;
        r.elapsedSeconds = 102.4;
        r.stats = {{"P1 持有秒數", "30.0"}, {"P2 持有秒數", "17.4"}};
        return std::make_unique<ResultScene>(game);
    }
    return nullptr;
}

std::unique_ptr<Scene> SceneFactory::createMiniGame(GameId id, Game& game) {
    game.session().currentGame = id;
    if (id == GameId::Crown) return std::make_unique<CrownGame>(game);
    if (id == GameId::Fighting) return std::make_unique<FightingGame>(game);
    if (id == GameId::Dandori) return std::make_unique<SupplyGame>(game);

    // 尚未完成的小遊戲：佔位畫面，確認後回大廳
    std::string title = gameName(id);
    return std::make_unique<PlaceholderScene>(game, title, "這個小遊戲還在製作中，敬請期待！", [&game]() {
        game.scenes().changeScene(std::make_unique<LobbyScene>(game));
    });
}

bool SceneFactory::isAvailable(GameId id) {
    return id == GameId::Crown || id == GameId::Fighting || id == GameId::Dandori;
}

std::string SceneFactory::gameName(GameId id) {
    switch (id) {
    case GameId::Crown: return "Snail Scramble";
    case GameId::Fighting: return "Shell Showdown";
    case GameId::Dandori: return "Dorm Supply Showdown";
    }
    return "";
}

std::unique_ptr<Scene> SceneFactory::createSettings(Game& game) {
    return std::make_unique<PlaceholderScene>(game, "Settings", "遊戲中按 ESC，可在暫停選單調整音樂與音效音量。",
                                              [&game]() {
                                                  game.scenes().changeScene(std::make_unique<MainMenuScene>(game));
                                              });
}

std::unique_ptr<Scene> SceneFactory::createLeaderboard(Game& game, bool backToLobby) {
    return std::make_unique<PlaceholderScene>(game, "Leaderboard", "排行榜製作中，敬請期待！", [&game, backToLobby]() {
        if (backToLobby) {
            game.scenes().changeScene(std::make_unique<LobbyScene>(game));
        } else {
            game.scenes().changeScene(std::make_unique<MainMenuScene>(game));
        }
    });
}
