#include "scenes/ResultScene.h"

#include <cstdlib>

#include "core/AssetPaths.h"
#include "core/Game.h"
#include "scenes/LobbyScene.h"
#include "scenes/MainMenuScene.h"
#include "scenes/SceneFactory.h"
#include "scenes/StoryFlow.h"
#include "ui/UiDraw.h"

#include <algorithm>
#include <cstdio>
#include <memory>

namespace {
enum Item { RESTART = 0, NEXT, MAIN_MENU };
const double WALK_SECONDS = 2.0;
const double CROWN_WALK_SECONDS = 3.0;
const float SHELL_WIDTH = 56;
const float SHELL_GAP = 4;
const float HEAD_INSET = 7;   // 四位角色的左向影格上方留有透明像素
const int TAG_OUTLINE = 2;
constexpr const char* SHELL_IMAGE = "assets/images/objects/snail_shell.png";
const float WALK_FROM_X = 140;
const float WALK_TO_X = 470;
const float LOSER_X = 810;
const float FEET_Y = 470;           // 角色腳底的 y
const float SPRITE_SCALE = 1.3f;

bool isVersus(Outcome o) { return o == Outcome::P1Win || o == Outcome::P2Win; }
}  // namespace

ResultScene::ResultScene(Game& game) : Scene(game), result(game.session().lastResult) {
    bool story = game.session().mode == GameMode::Story;
    menu.addButton(Button(Rect(170, 600, 280, 84), "Restart", ButtonStyle::Red));
    menu.addButton(Button(Rect(500, 600, 280, 84), story ? "Next Stage" : "Back to Lobby", ButtonStyle::Red));
    menu.addButton(Button(Rect(830, 600, 280, 84), "Main Menu", ButtonStyle::Red));
    // 故事模式最常按的是「下一關」，游標預設停在那裡（自由模式維持 Restart）
    if (story) menu.setSelected(NEXT);
    setupCharacters();
    recordToLeaderboard();
}

void ResultScene::recordToLeaderboard() {
    // 只記錄有勝方的對戰；平手不記錄（計畫 013 §3.3）
    if (!isVersus(result.outcome)) return;
    LeaderboardEntry entry;
    entry.game = result.game;
    entry.winner = (result.outcome == Outcome::P2Win) ? result.p2Char : result.p1Char;
    entry.seconds = result.elapsedSeconds;
    entry.score = result.score;
    recordRank = game.save().addRecord(entry);
}

void ResultScene::setupCharacters() {
    winnerWalk = Animation(8);
    winnerHalfWidth = 0;
    walkTimer = 0;
    if (!isVersus(result.outcome)) return;

    CharacterId winner = (result.outcome == Outcome::P2Win) ? result.p2Char : result.p1Char;
    const CharacterInfo& info = CharacterInfo::get(winner);
    const char* direction = (result.game == GameId::Crown) ? "left" : "right";
    for (int f = 0; f < 4; f++) {
        ALLEGRO_BITMAP* frame = game.resources().bitmap(info.framePath("walk", direction, f));
        winnerWalk.addFrame(frame);
        winnerHalfWidth = std::max(winnerHalfWidth, al_get_bitmap_width(frame) * SPRITE_SCALE / 2.0f);
    }
}

double ResultScene::walkDuration() const {
    return (result.game == GameId::Crown) ? CROWN_WALK_SECONDS : WALK_SECONDS;
}

void ResultScene::onEnter() { game.audio().playBgm(AssetPaths::BGM_RESULT); }

void ResultScene::applyDebugOption(const std::string& key, const std::string& value) {
    if (key == "storystep") {
        // 截圖驗收（計畫 012）：假裝故事模式正在第幾步，按 Next Stage 時 StoryFlow 會依此記錄勝負
        game.session().storyStep = std::atoi(value.c_str());
        return;
    }
    if (key == "outcome") {
        if (value == "p1win") result.outcome = Outcome::P1Win;
        if (value == "p2win") result.outcome = Outcome::P2Win;
        if (value == "draw") result.outcome = Outcome::Draw;
        if (value == "coopclear") result.outcome = Outcome::CoopClear;
        if (value == "coopfail") result.outcome = Outcome::CoopFail;
    } else if (key == "game") {
        if (value == "crown") result.game = GameId::Crown;
        if (value == "fighting") result.game = GameId::Fighting;
        if (value == "dandori" || value == "knitting") result.game = GameId::Dandori;
    } else {
        return;
    }
    recordRank = -1;   // 截圖除錯改了結果：建構時記的那筆不算（截圖模式本來就不寫檔）
    setupCharacters();
    game.session().lastResult = result;
}

void ResultScene::update(double dt) {
    clock += dt;
    if (leaving) return;
    if (walkTimer < walkDuration()) {
        walkTimer = std::min(walkTimer + dt, walkDuration());
        winnerWalk.update(dt);
    }

    int chosen = menu.update(game.input());
    if (chosen < 0) return;
    game.audio().playSfx(AssetPaths::SFX_CLICK);
    leaving = true;

    if (chosen == RESTART) {
        game.session().skipNextControlsGuide = true;   // 重來不再顯示開場按鍵說明（要在建立新場景之前設）
        game.scenes().changeScene(SceneFactory::createMiniGame(result.game, game));
    } else if (chosen == NEXT) {
        if (game.session().mode == GameMode::Story) {
            StoryFlow::next(game);
        } else {
            game.scenes().changeScene(std::make_unique<LobbyScene>(game));
        }
    } else {
        game.scenes().changeScene(std::make_unique<MainMenuScene>(game));
    }
}

std::string ResultScene::playerName(bool p1, bool withTag) const {
    CharacterId id = p1 ? result.p1Char : result.p2Char;
    const std::string& full = CharacterInfo::get(id).displayName();   // 例："Roachy 蟑螂"
    std::string name = full.substr(0, full.find(' '));                // 只取空白前的英文名
    if (withTag && result.p1Char == result.p2Char) name += p1 ? " (P1)" : " (P2)";
    return name;
}

std::string ResultScene::statLabel(const std::string& label) const {
    std::string text = label;
    const std::pair<const char*, bool> tokens[] = {{"{P1}", true}, {"{P2}", false}};
    for (const auto& token : tokens) {
        size_t pos = text.find(token.first);
        if (pos != std::string::npos) text.replace(pos, 4, playerName(token.second, false));
    }
    return text;
}

std::string ResultScene::headline() const {
    switch (result.outcome) {
    case Outcome::P1Win: return playerName(true) + " Wins!";
    case Outcome::P2Win: return playerName(false) + " Wins!";
    case Outcome::Draw: return "Draw!";
    case Outcome::CoopClear: return "Co-op Clear!";
    case Outcome::CoopFail: return "Co-op Failed";
    }
    return "";
}

void ResultScene::drawCharacter(CharacterId id, ALLEGRO_BITMAP* frame, float x, float y, bool dimmed) {
    if (!frame) frame = game.resources().bitmap(CharacterInfo::get(id).framePath("walk", "down", 0));
    float w = al_get_bitmap_width(frame) * SPRITE_SCALE;
    float h = al_get_bitmap_height(frame) * SPRITE_SCALE;
    ALLEGRO_COLOR tint = dimmed ? al_map_rgb(90, 90, 100) : al_map_rgb(255, 255, 255);
    al_draw_tinted_scaled_bitmap(frame, tint, 0, 0, al_get_bitmap_width(frame), al_get_bitmap_height(frame),
                                 x - w / 2, y - h, w, h, 0);
}

void ResultScene::drawWinner(CharacterId id, const char* label, ALLEGRO_FONT* font, ALLEGRO_COLOR color) {
    const bool crown = result.game == GameId::Crown;
    const double progress = walkTimer / walkDuration();
    if (crown && progress >= 1) return;

    float fromX = WALK_FROM_X;
    float toX = WALK_TO_X;
    if (crown) {
        // 把角色、殼和名字最寬的部分都移過左緣，才算走完。
        const float labelHalfWidth = al_get_text_width(font, label) / 2.0f + TAG_OUTLINE;
        fromX = Game::SCREEN_W / 2.0f;
        toX = -std::max({winnerHalfWidth, SHELL_WIDTH / 2.0f, labelHalfWidth});
    }
    const float x = fromX + static_cast<float>(progress) * (toX - fromX);
    ALLEGRO_BITMAP* frame = (progress < 1) ? winnerWalk.currentFrame() : nullptr;
    drawCharacter(id, frame, x, FEET_Y, false);

    if (crown && frame) {
        ALLEGRO_BITMAP* shell = game.resources().bitmap(SHELL_IMAGE);
        const float height = SHELL_WIDTH * al_get_bitmap_height(shell) / al_get_bitmap_width(shell);
        const float headY = FEET_Y - (al_get_bitmap_height(frame) - HEAD_INSET) * SPRITE_SCALE;
        const float top = headY - SHELL_GAP - height;
        al_draw_scaled_bitmap(shell, 0, 0, al_get_bitmap_width(shell), al_get_bitmap_height(shell),
                              x - SHELL_WIDTH / 2.0f, top, SHELL_WIDTH, height, 0);
    }

    UiDraw::outlinedText(font, color, al_map_rgb(20, 10, 0), x, FEET_Y + 6,
                         ALLEGRO_ALIGN_CENTRE, label, TAG_OUTLINE);
}

void ResultScene::draw() {
    ResourceManager& res = game.resources();
    UiDraw::coverScreen(res.bitmap(AssetPaths::MENU_BACKGROUND), al_map_rgba_f(0.45f, 0.45f, 0.5f, 1));

    ALLEGRO_FONT* big = res.font(AssetPaths::FONT_NUMBER, 48);
    ALLEGRO_COLOR gold = al_map_rgb(255, 215, 90);
    UiDraw::outlinedText(big, gold, al_map_rgb(50, 20, 10), Game::SCREEN_W / 2.0f, 30, ALLEGRO_ALIGN_CENTRE,
                         SceneFactory::gameName(result.game) + " - " + headline(), 4);

    // 角色
    if (isVersus(result.outcome)) {
        bool p1Won = result.outcome == Outcome::P1Win;
        CharacterId winner = p1Won ? result.p1Char : result.p2Char;
        CharacterId loser = p1Won ? result.p2Char : result.p1Char;
        ALLEGRO_FONT* tag = res.font(AssetPaths::FONT_NUMBER, 24);
        const std::string winnerTag = playerName(p1Won) + " Wins";
        drawWinner(winner, winnerTag.c_str(), tag, gold);
        drawCharacter(loser, nullptr, LOSER_X, FEET_Y, true);
        UiDraw::outlinedText(tag, al_map_rgb(180, 180, 190), al_map_rgb(20, 20, 20), LOSER_X, FEET_Y + 6,
                             ALLEGRO_ALIGN_CENTRE, playerName(!p1Won), 2);
    } else {
        bool dim = (result.outcome == Outcome::CoopFail);
        drawCharacter(result.p1Char, nullptr, 420, FEET_Y, dim);
        drawCharacter(result.p2Char, nullptr, 640, FEET_Y, dim);
    }

    // 進了排行榜前 5 名：在標題下方閃爍「New Record!」
    if (recordRank >= 0 && static_cast<int>(clock * 3) % 2 == 0) {
        UiDraw::outlinedText(res.font(AssetPaths::FONT_NUMBER, 32), al_map_rgb(255, 120, 90), al_map_rgb(50, 20, 10),
                             Game::SCREEN_W / 2.0f, 100, ALLEGRO_ALIGN_CENTRE,
                             "New Record! #" + std::to_string(recordRank + 1), 3);
    }

    // 數據（全英文，組員 A 2026-12-21）
    // 英文標籤比較長（例："Mystery (P1) Damage"），面板加寬、字縮小；高度跟著列數變，不會蓋到敗方名字
    ALLEGRO_FONT* font = res.font(AssetPaths::FONT_NUMBER, 18);
    const float rowH = 40;
    const float panelX = 870;
    const float panelW = 380;
    const float panelY = 210;
    const float panelH = (result.stats.size() + 1) * rowH + 30;   // +1 是最後一列「Time」
    float sx = panelX + 24;
    float valueX = panelX + panelW - 24;
    float sy = panelY + 22;
    UiDraw::panel(panelX, panelY, panelW, panelH, al_premul_rgba(20, 16, 24, 210), al_map_rgb(230, 190, 120));
    for (const auto& kv : result.stats) {
        al_draw_text(font, al_map_rgb(240, 232, 220), sx, sy, 0, statLabel(kv.first).c_str());
        al_draw_text(font, gold, valueX, sy, ALLEGRO_ALIGN_RIGHT, kv.second.c_str());
        sy += rowH;
    }
    char timeText[32];
    int total = static_cast<int>(result.elapsedSeconds);
    std::snprintf(timeText, sizeof(timeText), "%d:%02d", total / 60, total % 60);
    al_draw_text(font, al_map_rgb(240, 232, 220), sx, sy, 0, "Time");
    al_draw_text(font, gold, valueX, sy, ALLEGRO_ALIGN_RIGHT, timeText);

    menu.draw(res);
}
