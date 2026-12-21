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
    setupCharacters();
}

void ResultScene::setupCharacters() {
    if (game.session().mode == GameMode::Story)
        menu.button(NEXT).setLabel(result.game == GameId::Dandori ? "Continue" : "Next Stage");
    if (result.supply) return;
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
    // 僅供 result 截圖入口預覽，正式遊戲直接傳入實際統計。
    result.supply.reset();
    if (result.game == GameId::Dandori) {
        const int p1 = result.outcome == Outcome::P2Win ? 85 : 120;
        const int p2 = result.outcome == Outcome::P1Win ? 85 : 120;
        result.supply = SupplyResult{{p1, p2}, {8, 7}, {3, 5}};
    }
    setupCharacters();
    game.session().lastResult = result;
}

void ResultScene::update(double dt) {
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

std::string ResultScene::headline() const {
    switch (result.outcome) {
    case Outcome::P1Win: return "P1 Wins!";
    case Outcome::P2Win: return "P2 Wins!";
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

void ResultScene::drawSupplyResult(const SupplyResult& stats) {
    auto& res = game.resources();
    auto* title = res.font(AssetPaths::FONT_NUMBER, 48);
    auto* number = res.font(AssetPaths::FONT_NUMBER, 76);
    auto* label = res.font(AssetPaths::FONT_CHINESE, 28);
    const auto gold = al_map_rgb(255, 218, 105);
    const auto white = al_map_rgb(255, 248, 231);
    const auto ink = al_map_rgb(27, 19, 33);
    UiDraw::outlinedText(title, gold, ink, 640, 36, ALLEGRO_ALIGN_CENTRE, headline(), 4);
    for (int i = 0; i < 2; ++i) {
        const float x = i == 0 ? 360 : 920;
        const auto team = i == 0 ? al_map_rgb(120, 188, 255) : al_map_rgb(255, 146, 146);
        const bool won = stats.scores[i] > stats.scores[1 - i];
        UiDraw::panel(x - 248, 126, 496, 426, al_premul_rgba(24, 20, 36, 235), won ? gold : team);
        al_draw_text(title, team, x, 148, ALLEGRO_ALIGN_CENTRE, i == 0 ? "P1" : "P2");
        drawCharacter(i == 0 ? result.p1Char : result.p2Char, nullptr, x - 132, 370, false);
        al_draw_text(label, white, x + 70, 221, ALLEGRO_ALIGN_CENTRE, "得分");
        UiDraw::outlinedText(number, won ? gold : white, ink, x + 70, 262,
                             ALLEGRO_ALIGN_CENTRE, std::to_string(stats.scores[i]), 3);
        al_draw_text(label, white, x - 176, 410, 0, "搬運件數");
        al_draw_textf(label, white, x + 176, 410, ALLEGRO_ALIGN_RIGHT, "%d", stats.delivered[i]);
        al_draw_text(label, white, x - 176, 467, 0, "新增精靈");
        al_draw_textf(label, white, x + 176, 467, ALLEGRO_ALIGN_RIGHT, "+%d", stats.newWorkers[i]);
    }
}

void ResultScene::draw() {
    ResourceManager& res = game.resources();
    UiDraw::coverScreen(res.bitmap(AssetPaths::MENU_BACKGROUND), al_map_rgba_f(0.45f, 0.45f, 0.5f, 1));
    if (result.supply) {
        drawSupplyResult(*result.supply);
        menu.draw(res);
        return;
    }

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
        drawWinner(winner, p1Won ? "P1 Wins" : "P2 Wins", tag, gold);
        drawCharacter(loser, nullptr, LOSER_X, FEET_Y, true);
        UiDraw::outlinedText(tag, al_map_rgb(180, 180, 190), al_map_rgb(20, 20, 20), LOSER_X, FEET_Y + 6,
                             ALLEGRO_ALIGN_CENTRE, p1Won ? "P2" : "P1", 2);
    } else {
        bool dim = (result.outcome == Outcome::CoopFail);
        drawCharacter(result.p1Char, nullptr, 420, FEET_Y, dim);
        drawCharacter(result.p2Char, nullptr, 640, FEET_Y, dim);
    }

    // 數據
    ALLEGRO_FONT* font = res.font(AssetPaths::FONT_CHINESE, 28);
    float sx = 930;
    float sy = 230;
    UiDraw::panel(sx - 30, sy - 20, 340, 280, al_premul_rgba(20, 16, 24, 210), al_map_rgb(230, 190, 120));
    for (const auto& kv : result.stats) {
        al_draw_text(font, al_map_rgb(240, 232, 220), sx, sy, 0, kv.first.c_str());
        al_draw_text(font, gold, sx + 280, sy, ALLEGRO_ALIGN_RIGHT, kv.second.c_str());
        sy += 46;
    }
    char timeText[32];
    int total = static_cast<int>(result.elapsedSeconds);
    std::snprintf(timeText, sizeof(timeText), "%d:%02d", total / 60, total % 60);
    al_draw_text(font, al_map_rgb(240, 232, 220), sx, sy, 0, "用時");
    al_draw_text(font, gold, sx + 280, sy, ALLEGRO_ALIGN_RIGHT, timeText);

    menu.draw(res);
}
