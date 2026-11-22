#include "scenes/ResultScene.h"

#include "core/AssetPaths.h"
#include "core/Game.h"
#include "scenes/LobbyScene.h"
#include "scenes/MainMenuScene.h"
#include "scenes/SceneFactory.h"
#include "scenes/StoryFlow.h"
#include "ui/UiDraw.h"

#include <cstdio>
#include <memory>

namespace {
enum Item { RESTART = 0, NEXT, MAIN_MENU };
const double WALK_SECONDS = 2.0;    // 勝者走路時間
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
    // 勝者是誰（平手或合作時用 P1 的角色當走路動畫，但不會播放）
    CharacterId winner = (result.outcome == Outcome::P2Win) ? result.p2Char : result.p1Char;
    const CharacterInfo& info = CharacterInfo::get(winner);
    winnerWalk = Animation(8);
    for (int f = 0; f < 4; f++) winnerWalk.addFrame(game.resources().bitmap(info.framePath("walk", "right", f)));
    walkTimer = 0;
}

void ResultScene::onEnter() { game.audio().playBgm(AssetPaths::BGM_RESULT); }

void ResultScene::applyDebugOption(const std::string& key, const std::string& value) {
    if (key == "outcome") {
        if (value == "p1win") result.outcome = Outcome::P1Win;
        if (value == "p2win") result.outcome = Outcome::P2Win;
        if (value == "draw") result.outcome = Outcome::Draw;
        if (value == "coopclear") result.outcome = Outcome::CoopClear;
        if (value == "coopfail") result.outcome = Outcome::CoopFail;
        setupCharacters();
    } else if (key == "game") {
        if (value == "crown") result.game = GameId::Crown;
        if (value == "fighting") result.game = GameId::Fighting;
        if (value == "knitting") result.game = GameId::Knitting;
    }
    game.session().lastResult = result;
}

void ResultScene::update(double dt) {
    if (leaving) return;
    if (walkTimer < WALK_SECONDS) {
        walkTimer += dt;
        winnerWalk.update(dt);
    }

    int chosen = menu.update(game.input());
    if (chosen < 0) return;
    game.audio().playSfx(AssetPaths::SFX_CLICK);
    leaving = true;

    if (chosen == RESTART) {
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
        double t = walkTimer / WALK_SECONDS;
        if (t > 1) t = 1;
        float x = WALK_FROM_X + static_cast<float>(t) * (WALK_TO_X - WALK_FROM_X);
        // 走完後轉身面向前方
        ALLEGRO_BITMAP* frame = (t < 1) ? winnerWalk.currentFrame() : nullptr;
        drawCharacter(winner, frame, x, FEET_Y, false);
        drawCharacter(loser, nullptr, LOSER_X, FEET_Y, true);

        ALLEGRO_FONT* tag = res.font(AssetPaths::FONT_NUMBER, 24);
        UiDraw::outlinedText(tag, gold, al_map_rgb(20, 10, 0), x, FEET_Y + 6, ALLEGRO_ALIGN_CENTRE,
                             p1Won ? "P1 Wins" : "P2 Wins", 2);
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
