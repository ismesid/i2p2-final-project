#include "scenes/LeaderboardScene.h"

#include "core/AssetPaths.h"
#include "core/Game.h"
#include "scenes/LobbyScene.h"
#include "scenes/MainMenuScene.h"
#include "scenes/SceneFactory.h"
#include "ui/UiDraw.h"

#include <allegro5/allegro_primitives.h>

#include <cstdio>
#include <cstdlib>
#include <memory>

namespace {
const float PANEL_X = 160;
const float PANEL_Y = 40;
const float PANEL_W = 960;
const float PANEL_H = 540;
const float TAB_Y = PANEL_Y + 100;
const float TAB_W = 290;
const float TAB_H = 50;
const float HEADER_Y = PANEL_Y + 180;
const float ROW_Y = PANEL_Y + 230;
const float ROW_H = 52;
// 欄位的 x：名次、角色、成績、日期
const float COL_RANK = PANEL_X + 110;
const float COL_NAME = PANEL_X + 190;
const float COL_VALUE = PANEL_X + 620;
const float COL_DATE = PANEL_X + 800;
}  // namespace

LeaderboardScene::LeaderboardScene(Game& game, bool backToLobby)
    : Scene(game), backToLobby(backToLobby), backButton(Rect(Game::SCREEN_W / 2.0 - 140, 600, 280, 88), "Back") {}

GameId LeaderboardScene::tabGame(int index) {
    switch (index) {
    case 1: return GameId::Fighting;
    case 2: return GameId::Dandori;
    default: return GameId::Crown;
    }
}

void LeaderboardScene::setTab(GameId id) {
    for (int i = 0; i < TAB_COUNT; ++i) {
        if (tabGame(i) == id) tab = i;
    }
}

Rect LeaderboardScene::tabRect(int index) const {
    float gap = 20;
    float totalW = TAB_COUNT * TAB_W + (TAB_COUNT - 1) * gap;
    float x = (Game::SCREEN_W - totalW) / 2 + index * (TAB_W + gap);
    return Rect(x, TAB_Y, TAB_W, TAB_H);
}

void LeaderboardScene::applyDebugOption(const std::string& key, const std::string& value) {
    if (key == "tab") tab = std::atoi(value.c_str()) % TAB_COUNT;
}

void LeaderboardScene::goBack() {
    if (leaving) return;
    leaving = true;
    game.audio().playSfx(AssetPaths::SFX_CLICK);
    if (backToLobby) {
        game.scenes().changeScene(std::make_unique<LobbyScene>(game));
    } else {
        game.scenes().changeScene(std::make_unique<MainMenuScene>(game));
    }
}

void LeaderboardScene::update(double /*dt*/) {
    if (leaving) return;
    InputManager& in = game.input();
    if (in.backPressed() || in.menuConfirm()) {
        goBack();
        return;
    }
    // 左右鍵切換分頁
    int before = tab;
    if (in.menuLeft()) tab = (tab + TAB_COUNT - 1) % TAB_COUNT;
    if (in.menuRight()) tab = (tab + 1) % TAB_COUNT;
    // 滑鼠：點分頁切換、點 Back 返回
    if (in.mouseClicked()) {
        for (int i = 0; i < TAB_COUNT; i++) {
            if (tabRect(i).contains(in.mouseX(), in.mouseY())) tab = i;
        }
        if (backButton.contains(in.mouseX(), in.mouseY())) goBack();
    }
    if (tab != before) game.audio().playSfx(AssetPaths::SFX_SELECT);
}

void LeaderboardScene::draw() {
    ResourceManager& res = game.resources();
    UiDraw::coverScreen(res.bitmap(AssetPaths::MENU_BACKGROUND), al_map_rgba_f(0.35f, 0.35f, 0.35f, 1));
    UiDraw::panel(PANEL_X, PANEL_Y, PANEL_W, PANEL_H, al_premul_rgba(40, 28, 24, 235), al_map_rgb(230, 190, 120));

    ALLEGRO_COLOR gold = al_map_rgb(255, 210, 90);
    ALLEGRO_COLOR white = al_map_rgb(245, 236, 222);
    ALLEGRO_COLOR gray = al_map_rgb(170, 160, 150);
    ALLEGRO_COLOR dark = al_map_rgb(30, 15, 10);
    ALLEGRO_FONT* titleFont = res.font(AssetPaths::FONT_NUMBER, 44);
    ALLEGRO_FONT* tabFont = res.font(AssetPaths::FONT_NUMBER, 20);
    ALLEGRO_FONT* font = res.font(AssetPaths::FONT_NUMBER, 26);
    ALLEGRO_FONT* number = res.font(AssetPaths::FONT_NUMBER, 28);

    UiDraw::outlinedText(titleFont, gold, dark, Game::SCREEN_W / 2.0f, PANEL_Y + 26, ALLEGRO_ALIGN_CENTRE,
                         "Leaderboard", 3);

    // 分頁：目前分頁亮金色底，其他暗色
    for (int i = 0; i < TAB_COUNT; i++) {
        Rect r = tabRect(i);
        bool on = (i == tab);
        al_draw_filled_rounded_rectangle(r.x, r.y, r.right(), r.bottom(), 8, 8,
                                         on ? al_map_rgb(200, 70, 55) : al_map_rgb(70, 50, 44));
        al_draw_rounded_rectangle(r.x, r.y, r.right(), r.bottom(), 8, 8, on ? gold : al_map_rgb(120, 95, 80), 2);
        float ty = r.y + r.h / 2 - al_get_font_line_height(tabFont) / 2.0f;
        UiDraw::outlinedText(tabFont, on ? white : gray, dark, r.center().x, ty, ALLEGRO_ALIGN_CENTRE,
                             SceneFactory::gameName(tabGame(i)));
    }
    // 左右箭頭提示可以切換
    float ay = TAB_Y + TAB_H / 2;
    float lx = tabRect(0).x - 24;
    float rx = tabRect(TAB_COUNT - 1).right() + 24;
    al_draw_filled_triangle(lx - 14, ay, lx, ay - 12, lx, ay + 12, gold);
    al_draw_filled_triangle(rx + 14, ay, rx, ay - 12, rx, ay + 12, gold);

    // 表頭
    GameId game_ = tabGame(tab);
    bool score = SaveManager::usesScore(game_);
    al_draw_text(font, gold, COL_RANK, HEADER_Y, ALLEGRO_ALIGN_CENTRE, "Rank");
    al_draw_text(font, gold, COL_NAME, HEADER_Y, 0, "Player");
    al_draw_text(font, gold, COL_VALUE, HEADER_Y, ALLEGRO_ALIGN_RIGHT, score ? "Score" : "Win Time");
    al_draw_text(font, gold, COL_DATE, HEADER_Y, ALLEGRO_ALIGN_CENTRE, "Date");
    al_draw_line(PANEL_X + 60, HEADER_Y + 42, PANEL_X + PANEL_W - 60, HEADER_Y + 42, al_map_rgb(150, 115, 80), 2);

    std::vector<LeaderboardEntry> list = game.save().top(game_);
    if (list.empty()) {
        al_draw_text(font, gray, Game::SCREEN_W / 2.0f, ROW_Y + 90, ALLEGRO_ALIGN_CENTRE, "No records yet - go play a round!");
    }
    for (int i = 0; i < static_cast<int>(list.size()); i++) {
        const LeaderboardEntry& e = list[i];
        float y = ROW_Y + i * ROW_H;
        // 前三名用金、銀、銅色
        ALLEGRO_COLOR rankColor = (i == 0) ? gold : (i == 1) ? al_map_rgb(215, 215, 225)
                                            : (i == 2) ? al_map_rgb(220, 150, 90) : white;
        UiDraw::outlinedText(number, rankColor, dark, COL_RANK, y, ALLEGRO_ALIGN_CENTRE, std::to_string(i + 1));
        // 全英文介面（組員 A 2026-12-21）：只取 displayName 空白前的英文名
        const std::string& full = CharacterInfo::get(e.winner).displayName();
        std::string character = full.substr(0, full.find(' '));
        const auto& player = e.name.empty() ? character : e.name;
        al_draw_text(number, white, COL_NAME, y, 0, player.c_str());
        if (!e.name.empty()) {
            float x = COL_NAME + al_get_text_width(number, player.c_str()) + 14;
            al_draw_text(res.font(AssetPaths::FONT_NUMBER, 18), gray, x, y + 8, 0, character.c_str());
        }
        char value[32];
        if (score) {
            std::snprintf(value, sizeof(value), "%d", e.score);
        } else {
            int tenths = static_cast<int>(e.seconds * 10 + 0.5);
            std::snprintf(value, sizeof(value), "%d:%02d.%d", tenths / 600, (tenths / 10) % 60, tenths % 10);
        }
        UiDraw::outlinedText(number, rankColor, dark, COL_VALUE, y, ALLEGRO_ALIGN_RIGHT, value);
        al_draw_text(number, gray, COL_DATE, y, ALLEGRO_ALIGN_CENTRE, e.date.c_str());
    }

    backButton.draw(res, true, false);
    ALLEGRO_FONT* hint = res.font(AssetPaths::FONT_NUMBER, 18);
    al_draw_text(hint, al_map_rgb(220, 210, 200), Game::SCREEN_W / 2.0f, PANEL_Y + PANEL_H - 40, ALLEGRO_ALIGN_CENTRE,
                 "Left / Right: switch game    Confirm / ESC: back");
}
