#pragma once

// 所有共用素材路徑集中在這裡（相對於專案根目錄，Game 啟動時會切換到那裡）
// 素材檔名規則見 assets/README.md
struct AssetPaths {
    // 字型
    static constexpr const char* FONT_CHINESE = "assets/fonts/cubic_11.ttf";
    static constexpr const char* FONT_NUMBER = "assets/fonts/manaspace.ttf";

    // 介面圖片
    static constexpr const char* TITLE_IMAGE = "assets/images/ui/title_king_of_the_house.png";
    static constexpr const char* MENU_BACKGROUND = "assets/images/ui/mainmenu_background.png";
    static constexpr const char* SELECT_BACKGROUND = "assets/images/ui/character_select_background.png";
    static constexpr const char* SELECT_MODE_TITLE = "assets/images/ui/select_mode_title.png";
    static constexpr const char* BUTTON_RED = "assets/images/ui/button_red.png";
    static constexpr const char* BUTTON_RED_HOVER = "assets/images/ui/button_red_hover.png";
    static constexpr const char* BUTTON_RED_PRESSED = "assets/images/ui/button_red_pressed.png";
    static constexpr const char* BUTTON_WHITE = "assets/images/ui/button_white.png";
    static constexpr const char* BUTTON_WHITE_HOVER = "assets/images/ui/button_white_hover.png";
    static constexpr const char* BUTTON_WHITE_PRESSED = "assets/images/ui/button_white_pressed.png";
    static constexpr const char* TEXT_VICTORY = "assets/images/ui/text_victory.png";
    static constexpr const char* TEXT_DEFEAT = "assets/images/ui/text_defeat.png";
    static constexpr const char* ICON_DIZZY = "assets/images/ui/icons/effect_dizzy.png";
    // 像素風框與音量拉桿（計畫 013 M3）
    static constexpr const char* FRAME_PANEL = "assets/images/ui/frame_panel.png";
    static constexpr const char* FRAME_SLOT = "assets/images/ui/frame_slot.png";
    static constexpr const char* SLIDER_TRACK = "assets/images/ui/slider_track.png";
    static constexpr const char* SLIDER_FILL = "assets/images/ui/slider_fill.png";
    static constexpr const char* SLIDER_KNOB = "assets/images/ui/slider_knob.png";

    // 音樂與音效
    static constexpr const char* BGM_MENU = "assets/audio/bgm/menu_1.ogg";
    static constexpr const char* BGM_LOBBY = "assets/audio/bgm/menu_2.ogg";
    static constexpr const char* BGM_RESULT = "assets/audio/bgm/game_over.ogg";
    static constexpr const char* SFX_CLICK = "assets/audio/sfx/click.wav";
    static constexpr const char* SFX_SELECT = "assets/audio/sfx/select.wav";

    // 文字資料
    static constexpr const char* ABOUT_TEXT = "assets/data/about.txt";
};
