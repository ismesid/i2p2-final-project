#pragma once

#include "entities/CharacterInfo.h"

#include <array>
#include <optional>
#include <string>
#include <utility>
#include <vector>

// 遊戲模式
enum class GameMode { Story, Free };

// 三款小遊戲
enum class GameId { Crown, Fighting, Dandori };

// 一場遊戲的結果種類（對戰：勝／敗／平手；合作：成功／失敗）
enum class Outcome { P1Win, P2Win, Draw, CoopClear, CoopFail };

// 固定依 P1、P2 排列，結算和故事都能直接讀取原始數值。
struct SupplyResult {
    std::array<int, 2> scores{};
    std::array<int, 2> delivered{};
    std::array<int, 2> newWorkers{};
};

// 一場小遊戲結束時交給結算畫面（與之後的排行榜）的資料
struct GameResult {
    GameId game = GameId::Crown;
    Outcome outcome = Outcome::Draw;
    CharacterId p1Char = CharacterId::Student;
    CharacterId p2Char = CharacterId::Roachy;
    double elapsedSeconds = 0;   // 排行榜：搶蝸牛殼最快獲勝時間
    int score = 0;               // 排行榜：小遊戲分數
    // 結算畫面顯示用的「標籤, 數值」，例如 {"P1 持有秒數", "30.0"}
    std::vector<std::pair<std::string, std::string>> stats;
    std::optional<unsigned> restartSeed; // Keeps a seeded match reproducible from its result screen.
    bool demoUsed = false;       // 這一場開過 Demo 模式（計畫 014）→ 不寫進排行榜
    std::optional<SupplyResult> supply;

    bool recordable() const {
        return !demoUsed && (outcome == Outcome::P1Win || outcome == Outcome::P2Win);
    }
};

// 跨場景共用的資料（模式、選了哪個角色、故事進度、最近一場結果）
struct GameSession {
    GameMode mode = GameMode::Free;
    CharacterId p1Char = CharacterId::Student;
    CharacterId p2Char = CharacterId::Roachy;
    GameId currentGame = GameId::Crown;
    int storyStep = 0;           // StoryFlow 使用
    // 故事模式三關的結果（劇情依勝負換台詞，計畫 012）；StoryFlow::start 時重設
    Outcome storyOutcomes[3] = {Outcome::Draw, Outcome::Draw, Outcome::Draw};
    // true = 下一場小遊戲不顯示開場按鍵說明（Restart 用；MiniGame 建構時讀出後立刻清掉）
    bool skipNextControlsGuide = false;
    // Demo 模式（計畫 014，遊戲中按 0 切換）：存在 session 裡，Restart、換遊戲時仍保持
    bool demoMode = false;
    GameResult storyResults[3]; // 按 Next 才採計，結局後統一登記
    GameResult lastResult;
};
