#pragma once

#include "core/Scene.h"
#include "ui/Button.h"
#include "ui/VolumeSlider.h"

// 主選單的 Settings：音樂、音效兩條拉桿 + Back（計畫 013）
// 調整時立刻套用到 AudioManager；離開畫面時才存檔（不在每次按鍵時寫檔）
class SettingsScene : public Scene {
public:
    explicit SettingsScene(Game& game);

    void update(double dt) override;
    void draw() override;
    void onExit() override;

private:
    enum Item { MUSIC = 0, SOUND, BACK, ITEM_COUNT };

    void goBack();

    VolumeSlider musicSlider{"Music"};
    VolumeSlider soundSlider{"Sound"};
    Button backButton;
    int selected = MUSIC;
    bool leaving = false;
};
