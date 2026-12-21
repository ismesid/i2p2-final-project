#include "scenes/SettingsScene.h"

#include "core/AssetPaths.h"
#include "core/Game.h"
#include "scenes/MainMenuScene.h"
#include "ui/UiDraw.h"

#include <allegro5/allegro_primitives.h>

#include <memory>

namespace {
const float PANEL_W = 680;
const float PANEL_H = 440;
const float PANEL_X = (Game::SCREEN_W - PANEL_W) / 2;
const float PANEL_Y = 110;
const Rect MUSIC_ROW(PANEL_X + 50, PANEL_Y + 120, PANEL_W - 100, 64);
const Rect SOUND_ROW(PANEL_X + 50, PANEL_Y + 200, PANEL_W - 100, 64);
}  // namespace

SettingsScene::SettingsScene(Game& game)
    : Scene(game), backButton(Rect(Game::SCREEN_W / 2.0 - 140, PANEL_Y + PANEL_H - 130, 280, 88), "Back") {
    musicSlider.setRect(MUSIC_ROW);
    soundSlider.setRect(SOUND_ROW);
}

void SettingsScene::onExit() {
    // 不論怎麼離開（Back、ESC），都把目前音量存起來
    game.save().saveSettings(game.audio().bgmVolume(), game.audio().sfxVolume());
}

void SettingsScene::goBack() {
    if (leaving) return;
    leaving = true;
    game.audio().playSfx(AssetPaths::SFX_CLICK);
    game.scenes().changeScene(std::make_unique<MainMenuScene>(game));
}

void SettingsScene::update(double dt) {
    if (leaving) return;
    InputManager& in = game.input();
    if (in.backPressed()) {
        goBack();
        return;
    }

    // 上下移動游標；滑鼠移到哪一列就選哪一列（拖曳中不換）
    const bool dragging = musicSlider.isDragging() || soundSlider.isDragging();
    if (in.menuUp()) selected = (selected + ITEM_COUNT - 1) % ITEM_COUNT;
    if (in.menuDown()) selected = (selected + 1) % ITEM_COUNT;
    int hovered = -1;
    if (MUSIC_ROW.contains(in.mouseX(), in.mouseY())) hovered = MUSIC;
    if (SOUND_ROW.contains(in.mouseX(), in.mouseY())) hovered = SOUND;
    if (backButton.contains(in.mouseX(), in.mouseY())) hovered = BACK;
    if ((in.mouseMoved() || in.mouseClicked()) && hovered >= 0 && !dragging) selected = hovered;

    // 拉桿：調整立刻套用；音效拉桿每動一格播一次試聽音效
    AudioManager& audio = game.audio();
    audio.setBgmVolume(musicSlider.update(in, dt, selected == MUSIC, audio.bgmVolume()));
    double newSfx = soundSlider.update(in, dt, selected == SOUND, audio.sfxVolume());
    if (newSfx != audio.sfxVolume()) {
        audio.setSfxVolume(newSfx);
        audio.playSfx(AssetPaths::SFX_SELECT);
    }

    bool clickBack = in.mouseClicked() && hovered == BACK;
    if (clickBack || (selected == BACK && in.menuConfirm())) goBack();
}

void SettingsScene::draw() {
    ResourceManager& res = game.resources();
    UiDraw::coverScreen(res.bitmap(AssetPaths::MENU_BACKGROUND), al_map_rgba_f(0.35f, 0.35f, 0.35f, 1));
    UiDraw::panel(PANEL_X, PANEL_Y, PANEL_W, PANEL_H, al_premul_rgba(40, 28, 24, 235), al_map_rgb(230, 190, 120));

    ALLEGRO_COLOR gold = al_map_rgb(255, 210, 90);
    ALLEGRO_COLOR dark = al_map_rgb(30, 15, 10);
    UiDraw::outlinedText(res.font(AssetPaths::FONT_NUMBER, 48), gold, dark, Game::SCREEN_W / 2.0f, PANEL_Y + 30,
                         ALLEGRO_ALIGN_CENTRE, "Settings", 3);

    // 被選到的列畫淡金色底（和暫停選單一樣）
    for (int i = MUSIC; i <= SOUND; i++) {
        if (selected != i) continue;
        const Rect& r = (i == MUSIC) ? MUSIC_ROW : SOUND_ROW;
        al_draw_filled_rounded_rectangle(r.x, r.y, r.right(), r.bottom(), 8, 8, al_premul_rgba(255, 220, 140, 60));
        al_draw_rounded_rectangle(r.x, r.y, r.right(), r.bottom(), 8, 8, gold, 2);
    }
    musicSlider.draw(res, game.audio().bgmVolume(), selected == MUSIC);
    soundSlider.draw(res, game.audio().sfxVolume(), selected == SOUND);
    backButton.draw(res, selected == BACK, false);

    ALLEGRO_FONT* hint = res.font(AssetPaths::FONT_NUMBER, 18);
    al_draw_text(hint, al_map_rgb(220, 210, 200), Game::SCREEN_W / 2.0f, PANEL_Y + PANEL_H + 24, ALLEGRO_ALIGN_CENTRE,
                 "Up / Down: select    Left / Right: adjust (hold)    Mouse: drag    ESC: back");
}
