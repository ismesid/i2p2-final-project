#include "scenes/NameEntryScene.h"

#include "core/AssetPaths.h"
#include "core/Game.h"
#include "scenes/LeaderboardScene.h"
#include "scenes/SceneFactory.h"
#include "ui/UiDraw.h"

#include <cstdio>
#include <memory>

NameEntryScene::NameEntryScene(Game& game) : Scene(game) {
    for (const auto& result : game.session().storyResults) {
        if (!result.recordable()) continue;
        auto entry = LeaderboardEntry::fromResult(result);
        int owner = result.outcome == Outcome::P1Win ? 0 : 1;
        int rank = game.save().previewRank(entry);
        if (entries.empty()) firstTab = entry.game;
        if (rank >= 0) {
            if (!ask[0] && !ask[1]) firstTab = entry.game;
            ask[owner] = true;
        }
        entries.push_back({entry, owner, rank});
    }
}

void NameEntryScene::update(double dt) {
    if (nameInput.isOpen()) {
        auto action = nameInput.update(game.input(), dt);
        if (action == NameInput::Result::Confirmed) names[player] = nameInput.text();
        if (action != NameInput::Result::None) ++player;
        return; // 下一幀才開另一位的輸入框，避免共用一次 Enter。
    }
    while (player < 2 && !ask[player]) ++player;
    if (player < 2) {
        auto& session = game.session();
        auto id = player == 0 ? session.p1Char : session.p2Char;
        const auto& full = CharacterInfo::get(id).displayName();
        nameInput.open((player == 0 ? "P1 " : "P2 ") + full.substr(0, full.find(' ')) + " - Story Records");
        return;
    }
    commitRecords();
    auto board = std::make_unique<LeaderboardScene>(game, false);
    board->setTab(firstTab);
    game.scenes().changeScene(std::move(board));
}

void NameEntryScene::commitRecords() {
    // 角色可以相同，名字一律依玩家編號套用到該玩家的所有勝場。
    for (auto& pending : entries) {
        pending.entry.name = names[pending.player];
        game.save().addRecord(pending.entry);
    }
    for (auto& result : game.session().storyResults) result = GameResult{};
}

void NameEntryScene::draw() {
    auto& res = game.resources();
    UiDraw::coverScreen(res.bitmap(AssetPaths::MENU_BACKGROUND), al_map_rgba_f(0.3f, 0.3f, 0.3f, 1));
    auto* font = res.font(AssetPaths::FONT_NUMBER, 24);
    float y = 58;
    for (const auto& pending : entries) {
        if (pending.rank < 0) continue;
        const auto& e = pending.entry;
        char value[32];
        if (SaveManager::usesScore(e.game)) {
            std::snprintf(value, sizeof(value), "%d", e.score);
        } else {
            int t = static_cast<int>(e.seconds * 10 + 0.5);
            std::snprintf(value, sizeof(value), "%d:%02d.%d", t / 600, t / 10 % 60, t % 10);
        }
        auto color = pending.player == 0 ? al_map_rgb(145, 206, 255) : al_map_rgb(255, 166, 151);
        al_draw_textf(font, color, 640, y, ALLEGRO_ALIGN_CENTRE, "P%d    %s    %s    #%d",
                      pending.player + 1, SceneFactory::gameName(e.game).c_str(), value, pending.rank + 1);
        y += 44;
    }
    nameInput.draw(res);
}
