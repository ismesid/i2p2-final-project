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
#include <cmath>
#include <cstdio>
#include <memory>

namespace {
enum Item { RESTART = 0, NEXT, MAIN_MENU };
const double WALK_SECONDS = 2.0;
const double CROWN_WALK_SECONDS = 3.0;
const float SHELL_WIDTH = 56;
const float SHELL_HELD_Y = 0.42f;   // 沒有抱殼圖時，殼畫在身高 42% 的位置（約腰部）
const double DANCE_FPS = 6;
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
    // 截圖入口會在建構後依序套用 --set，等結果確定才登記一次。
    pendingRecord = game.isScreenshotMode();
    if (!pendingRecord) recordToLeaderboard();
}

void ResultScene::recordToLeaderboard() {
    if (!result.recordable()) return;
    auto entry = LeaderboardEntry::fromResult(result);
    int rank = game.save().previewRank(entry);
    if (game.session().mode == GameMode::Story) {
        recordRank = rank;
    } else if (rank < 0) {
        recordRank = game.save().addRecord(entry);
    } else {
        bool p1 = result.outcome == Outcome::P1Win;
        nameInput.open((p1 ? "P1 " : "P2 ") + playerName(p1, false) +
                       " - New Record! #" + std::to_string(rank + 1));
    }
}

void ResultScene::drawRegistration(ResourceManager& res) {
    if (game.session().mode == GameMode::Story && recordRank >= 0) {
        UiDraw::outlinedText(res.font(AssetPaths::FONT_NUMBER, 20), al_map_rgb(255, 230, 180),
                             al_map_rgb(30, 15, 10), 640, result.supply ? 562 : 140,
                             ALLEGRO_ALIGN_CENTRE, "Enter your name after the story");
    }
    nameInput.draw(res);
}

void ResultScene::setupCharacters() {
    if (game.session().mode == GameMode::Story)
        menu.button(NEXT).setLabel(result.game == GameId::Dandori ? "Continue" : "Next Stage");
    if (result.supply) return;
    winnerWalk = Animation(8);
    winnerHalfWidth = 0;
    walkTimer = 0;
    winnerCarries = false;
    winnerDance = Animation(DANCE_FPS);
    hasDanceFrames = false;
    danceTimer = 0;
    if (!isVersus(result.outcome)) return;

    CharacterId winner = (result.outcome == Outcome::P2Win) ? result.p2Char : result.p1Char;
    const CharacterInfo& info = CharacterInfo::get(winner);
    const bool crown = result.game == GameId::Crown;
    // 搶蝸牛殼：勝方抱著殼往左走出畫面（用 left 才不會像倒退走）；16 張抱殼圖不齊就用一般走路圖＋胸前畫殼
    winnerCarries = crown && info.hasAllFrames("carry");
    const char* kind = winnerCarries ? "carry" : "walk";
    const char* direction = crown ? "left" : "right";
    for (int f = 0; f < 4; f++) {
        ALLEGRO_BITMAP* frame = game.resources().bitmap(info.framePath(kind, direction, f));
        winnerWalk.addFrame(frame);
        winnerHalfWidth = std::max(winnerHalfWidth, al_get_bitmap_width(frame) * SPRITE_SCALE / 2.0f);
    }

    // 對打：跳舞圖 dance_0..3 四張都在才用（ResourceManager 缺檔會回傳洋紅方塊）
    if (result.game != GameId::Fighting) return;
    const std::string folder = "assets/images/characters/" + info.key() + "/";
    hasDanceFrames = true;
    for (int f = 0; f < 4; f++) {
        if (!al_filename_exists((folder + "dance_" + std::to_string(f) + ".png").c_str())) hasDanceFrames = false;
    }
    if (!hasDanceFrames) return;
    for (int f = 0; f < 4; f++) {
        winnerDance.addFrame(game.resources().bitmap(folder + "dance_" + std::to_string(f) + ".png"));
    }
    // 跳舞圖和走路圖的畫布高度可能不同 → 縮放到和 walk_right_0 一樣高
    ALLEGRO_BITMAP* walkFrame = game.resources().bitmap(info.framePath("walk", "right", 0));
    danceScale = SPRITE_SCALE * al_get_bitmap_height(walkFrame) / al_get_bitmap_height(winnerDance.currentFrame());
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
    if (key == "seconds") {
        result.elapsedSeconds = std::atof(value.c_str());
    } else if (key == "score") {
        result.score = std::atoi(value.c_str());
    } else if (key == "outcome") {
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
        const int lower = std::max(0, std::min(85, result.score - 1));
        const int p1 = result.outcome == Outcome::P2Win ? lower : result.score;
        const int p2 = result.outcome == Outcome::P1Win ? lower : result.score;
        result.supply = SupplyResult{{p1, p2}, {8, 7}, {3, 5}};
    }
    setupCharacters();
    game.session().lastResult = result;
}

void ResultScene::update(double dt) {
    clock += dt;
    if (leaving) return;
    if (walkTimer < walkDuration()) {
        walkTimer = std::min(walkTimer + dt, walkDuration());
        winnerWalk.update(dt);
    } else {
        // 走到定位之後才開始跳舞
        danceTimer += dt;
        winnerDance.update(dt);
    }

    if (pendingRecord) {
        pendingRecord = false;
        recordToLeaderboard();
    }
    if (nameInput.isOpen()) {
        auto action = nameInput.update(game.input(), dt);
        if (action != NameInput::Result::None) {
            auto entry = LeaderboardEntry::fromResult(result);
            if (action == NameInput::Result::Confirmed) entry.name = nameInput.text();
            recordRank = game.save().addRecord(entry);
        }
        return; // 確認名字的 Enter 不可以再按到 Restart。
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

void ResultScene::drawDance(CharacterId id, float x) {
    if (hasDanceFrames) {
        ALLEGRO_BITMAP* frame = winnerDance.currentFrame();
        const float srcW = static_cast<float>(al_get_bitmap_width(frame));
        const float srcH = static_cast<float>(al_get_bitmap_height(frame));
        const float w = srcW * danceScale;
        const float h = srcH * danceScale;
        al_draw_scaled_bitmap(frame, 0, 0, srcW, srcH, x - w / 2, FEET_Y - h, w, h, 0);
        return;
    }
    // 退回方案：正面站姿 + 每拍左右翻轉、上下彈跳、落地時壓扁（擠壓伸展）
    ALLEGRO_BITMAP* stand = game.resources().bitmap(CharacterInfo::get(id).framePath("walk", "down", 0));
    const double beat = danceTimer * 2.5;                          // 每秒 2.5 拍
    const float hop = static_cast<float>(std::abs(std::sin(beat * ALLEGRO_PI)));   // 0 = 落地、1 = 最高點
    const float squash = 1 + 0.12f * (1 - hop);                    // 落地時寬一點、矮一點
    const float srcW = static_cast<float>(al_get_bitmap_width(stand));
    const float srcH = static_cast<float>(al_get_bitmap_height(stand));
    const float w = srcW * SPRITE_SCALE * squash;
    const float h = srcH * SPRITE_SCALE / squash;
    const int flip = (static_cast<int>(beat) % 2 == 0) ? 0 : ALLEGRO_FLIP_HORIZONTAL;
    al_draw_scaled_bitmap(stand, 0, 0, srcW, srcH, x - w / 2, FEET_Y - h - hop * 24, w, h, flip);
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
    if (!frame && result.game == GameId::Fighting) {
        drawDance(id, x);
    } else {
        drawCharacter(id, frame, x, FEET_Y, false);
    }

    // 搶蝸牛殼：沒有抱殼圖時，殼畫在胸前（計畫 013 M3：不再頂在頭上）
    if (crown && frame && !winnerCarries) {
        ALLEGRO_BITMAP* shell = game.resources().bitmap(SHELL_IMAGE);
        const float height = SHELL_WIDTH * al_get_bitmap_height(shell) / al_get_bitmap_width(shell);
        const float centerY = FEET_Y - al_get_bitmap_height(frame) * SPRITE_SCALE * SHELL_HELD_Y;
        al_draw_scaled_bitmap(shell, 0, 0, al_get_bitmap_width(shell), al_get_bitmap_height(shell),
                              x - SHELL_WIDTH / 2.0f, centerY - height / 2, SHELL_WIDTH, height, 0);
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
        drawRegistration(res);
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
    drawRegistration(res);
}
