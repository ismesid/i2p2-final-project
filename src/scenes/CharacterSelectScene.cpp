#include "scenes/CharacterSelectScene.h"

#include "core/AssetPaths.h"
#include "core/Game.h"
#include "entities/CharacterInfo.h"
#include "scenes/LobbyScene.h"
#include "scenes/ModeSelectScene.h"
#include "scenes/SceneFactory.h"
#include "scenes/StoryFlow.h"
#include "ui/UiDraw.h"

#include <allegro5/allegro_primitives.h>

#include <memory>

namespace {
const float CARD_W = 230;
const float CARD_H = 280;
const float CARD_Y = 120;
const double READY_DELAY = 0.5;

float cardX(int index) { return Game::SCREEN_W / 2.0f + (index - 1.5f) * 270.0f - CARD_W / 2; }

ALLEGRO_COLOR playerColor(int player) {
    return player == 1 ? al_map_rgb(70, 150, 255) : al_map_rgb(255, 80, 80);
}
}  // namespace

CharacterSelectScene::CharacterSelectScene(Game& game) : Scene(game) {
    // 每個角色準備一段「往下走」的動畫，被選到時播放
    for (int i = 0; i < CHARACTER_COUNT; i++) {
        const CharacterInfo& info = CharacterInfo::get(CharacterInfo::fromIndex(i));
        for (int f = 0; f < 4; f++) walkAnims[i].addFrame(game.resources().bitmap(info.framePath("walk", "down", f)));
    }
    // 故事模式：P2 游標一開始放在第二張卡，避免一開始就和 P1 撞在同一張
    if (game.session().mode == GameMode::Story) p2Cursor = 1;
}

bool CharacterSelectScene::takenByOther(int player, int index) const {
    if (game.session().mode != GameMode::Story) return false;
    if (player == 1) return p2Confirmed && p2Cursor == index;
    return p1Confirmed && p1Cursor == index;
}

void CharacterSelectScene::onEnter() { game.audio().playBgm(AssetPaths::BGM_LOBBY); }

void CharacterSelectScene::update(double dt) {
    if (leaving) return;
    if (game.input().backPressed()) {
        goBack();
        return;
    }

    updatePlayer(1, p1Cursor, p1Confirmed);
    updatePlayer(2, p2Cursor, p2Confirmed);

    // 播放被選到的角色的走路動畫
    for (int i = 0; i < CHARACTER_COUNT; i++) {
        if (i == p1Cursor || i == p2Cursor) {
            walkAnims[i].update(dt);
        } else {
            walkAnims[i].reset();
        }
    }

    if (p1Confirmed && p2Confirmed) {
        readyTimer += dt;
        if (readyTimer >= READY_DELAY) startGame();
    } else {
        readyTimer = 0;
    }
}

void CharacterSelectScene::updatePlayer(int player, int& cursor, bool& confirmed) {
    InputManager& in = game.input();
    if (!confirmed) {
        if (in.wasPressed(player, Action::Left)) cursor = (cursor + CHARACTER_COUNT - 1) % CHARACTER_COUNT;
        if (in.wasPressed(player, Action::Right)) cursor = (cursor + 1) % CHARACTER_COUNT;
        if (in.wasPressed(player, Action::Action1)) {
            if (takenByOther(player, cursor)) {
                game.audio().playSfx(AssetPaths::SFX_CLICK, 0.4);   // 被選走了：小聲的錯誤音
            } else {
                confirmed = true;
                game.audio().playSfx(AssetPaths::SFX_SELECT);
            }
        }
    } else if (in.wasPressed(player, Action::Action2)) {
        confirmed = false;   // 取消確認，可以重選
        game.audio().playSfx(AssetPaths::SFX_CLICK);
    }
}

void CharacterSelectScene::goBack() {
    leaving = true;
    if (game.session().mode == GameMode::Story) {
        game.scenes().changeScene(std::make_unique<ModeSelectScene>(game));
    } else {
        game.scenes().changeScene(std::make_unique<LobbyScene>(game));
    }
}

void CharacterSelectScene::startGame() {
    leaving = true;
    game.session().p1Char = CharacterInfo::fromIndex(p1Cursor);
    game.session().p2Char = CharacterInfo::fromIndex(p2Cursor);
    if (game.session().mode == GameMode::Story) {
        StoryFlow::start(game);
    } else {
        game.scenes().changeScene(SceneFactory::createMiniGame(game.session().currentGame, game));
    }
}

void CharacterSelectScene::draw() {
    ResourceManager& res = game.resources();
    UiDraw::coverScreen(res.bitmap(AssetPaths::SELECT_BACKGROUND), al_map_rgba_f(0.7f, 0.7f, 0.7f, 1));

    ALLEGRO_FONT* titleFont = res.font(AssetPaths::FONT_CHINESE, 48);
    UiDraw::outlinedText(titleFont, al_map_rgb(255, 236, 190), al_map_rgb(60, 30, 50), Game::SCREEN_W / 2.0f, 30,
                         ALLEGRO_ALIGN_CENTRE, "選擇角色", 3);

    for (int i = 0; i < CHARACTER_COUNT; i++) drawCard(i);
    drawPlayerPanel(1, p1Cursor, p1Confirmed);
    drawPlayerPanel(2, p2Cursor, p2Confirmed);

    if (p1Confirmed && p2Confirmed) {
        ALLEGRO_FONT* big = res.font(AssetPaths::FONT_CHINESE, 64);
        UiDraw::outlinedText(big, al_map_rgb(255, 220, 90), al_map_rgb(40, 20, 10), Game::SCREEN_W / 2.0f, 330,
                             ALLEGRO_ALIGN_CENTRE, "準備開始！", 4);
    }
}

void CharacterSelectScene::drawCard(int index) {
    ResourceManager& res = game.resources();
    const CharacterInfo& info = CharacterInfo::get(CharacterInfo::fromIndex(index));
    float x = cardX(index);
    bool chosen = (index == p1Cursor || index == p2Cursor);

    UiDraw::panel(x, CARD_Y, CARD_W, CARD_H, al_premul_rgba(30, 22, 30, chosen ? 230 : 170), al_map_rgb(200, 170, 120));
    UiDraw::fitImage(res.bitmap(info.portraitPath(chosen)), x + CARD_W / 2, CARD_Y + 105, 170, 170,
                     al_map_rgb(255, 255, 255));

    ALLEGRO_FONT* font = res.font(AssetPaths::FONT_CHINESE, 26);
    ALLEGRO_FONT* small = res.font(AssetPaths::FONT_CHINESE, 20);
    al_draw_text(font, al_map_rgb(255, 245, 225), x + CARD_W / 2, CARD_Y + 200, ALLEGRO_ALIGN_CENTRE,
                 info.displayName().c_str());
    al_draw_text(small, al_map_rgb(220, 200, 170), x + CARD_W / 2, CARD_Y + 238, ALLEGRO_ALIGN_CENTRE,
                 info.role().c_str());

    // 選擇框：P1 藍框在內、P2 紅框在外（兩人選同一角色時兩個框都看得到）
    ALLEGRO_FONT* tagFont = res.font(AssetPaths::FONT_CHINESE, 24);
    if (index == p1Cursor) {
        al_draw_rounded_rectangle(x - 4, CARD_Y - 4, x + CARD_W + 4, CARD_Y + CARD_H + 4, 12, 12, playerColor(1), 5);
        UiDraw::outlinedText(tagFont, playerColor(1), al_map_rgb(10, 10, 30), x + 8, CARD_Y + 6, 0, "P1", 2);
    }
    if (index == p2Cursor) {
        al_draw_rounded_rectangle(x - 11, CARD_Y - 11, x + CARD_W + 11, CARD_Y + CARD_H + 11, 14, 14,
                                  playerColor(2), 5);
        UiDraw::outlinedText(tagFont, playerColor(2), al_map_rgb(30, 10, 10), x + CARD_W - 8, CARD_Y + 6,
                             ALLEGRO_ALIGN_RIGHT, "P2", 2);
    }

    // 故事模式：另一位玩家已確認、自己的游標停在這張卡 → 標示「已被選走」
    int takenBy = 0;
    if (takenByOther(1, index) && p1Cursor == index && !p1Confirmed) takenBy = 1;
    if (takenByOther(2, index) && p2Cursor == index && !p2Confirmed) takenBy = 2;
    if (takenBy != 0) {
        al_draw_filled_rounded_rectangle(x + 20, CARD_Y + 150, x + CARD_W - 20, CARD_Y + 192, 8, 8,
                                         al_premul_rgba(0, 0, 0, 200));
        UiDraw::outlinedText(tagFont, al_map_rgb(255, 120, 110), al_map_rgb(20, 0, 0), x + CARD_W / 2, CARD_Y + 158,
                             ALLEGRO_ALIGN_CENTRE, "已被選走", 2);
    }
}

void CharacterSelectScene::drawPlayerPanel(int player, int cursor, bool confirmed) {
    ResourceManager& res = game.resources();
    const CharacterInfo& info = CharacterInfo::get(CharacterInfo::fromIndex(cursor));
    float x = (player == 1) ? 60.0f : 660.0f;
    float y = 430;
    float w = 560;
    float h = 270;

    UiDraw::panel(x, y, w, h, al_premul_rgba(20, 16, 24, 225), playerColor(player));

    // 左邊：角色往下走的動畫
    ALLEGRO_BITMAP* frame = walkAnims[cursor].currentFrame();
    if (frame) UiDraw::fitImage(frame, x + 80, y + h / 2, 120, 220, al_map_rgb(255, 255, 255));

    // 右邊：文字說明
    ALLEGRO_FONT* head = res.font(AssetPaths::FONT_CHINESE, 30);
    ALLEGRO_FONT* font = res.font(AssetPaths::FONT_CHINESE, 22);
    float tx = x + 160;
    std::string header = (player == 1 ? "P1  " : "P2  ") + info.displayName();
    UiDraw::outlinedText(head, playerColor(player), al_map_rgb(10, 10, 10), tx, y + 18, 0, header, 2);
    al_draw_text(font, al_map_rgb(230, 220, 200), tx, y + 66, 0, ("定位：" + info.role()).c_str());
    al_draw_multiline_text(font, al_map_rgb(255, 245, 225), tx, y + 102, w - 180, al_get_font_line_height(font) + 6,
                           0, ("大招：" + info.crownSkill()).c_str());

    std::string status;
    if (confirmed) {
        status = player == 1 ? "已確認！（G 取消）" : "已確認！（. 取消）";
    } else {
        status = player == 1 ? "A / D 選擇，F 確認" : "← / → 選擇，, 確認";
    }
    ALLEGRO_COLOR statusColor = confirmed ? al_map_rgb(120, 255, 140) : al_map_rgb(255, 220, 120);
    UiDraw::outlinedText(head, statusColor, al_map_rgb(10, 10, 10), tx, y + h - 52, 0, status, 2);
}
