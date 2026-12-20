#include "scenes/StoryScene.h"

#include "core/AssetPaths.h"
#include "core/Game.h"
#include "ui/UiDraw.h"

#include <utility>

namespace {
struct Backdrop {
    const char* title;
    const char* path;
};

Backdrop backdropFor(StoryChapter chapter) {
    switch (chapter) {
    case StoryChapter::Prologue: return {"序章", "assets/images/maps/campus/background.png"};
    case StoryChapter::AfterCrown: return {"第一關轉場", "assets/images/maps/fighting/rooftop_bg.png"};
    case StoryChapter::AfterFighting: return {"第二關轉場", "assets/images/maps/supply_game/courtyard.png"};
    case StoryChapter::Ending:
    case StoryChapter::EndingComeback:
        return {"結局對話預覽", AssetPaths::MENU_BACKGROUND};
    }
    return {"", AssetPaths::MENU_BACKGROUND};
}

ALLEGRO_BITMAP* loadStoryImage(ResourceManager& resources, const std::string& path) {
    if (!al_filename_exists(path.c_str())) return nullptr;
    auto* image = resources.bitmap(path);
    // 資源管理器在讀圖失敗時回傳 64 × 64 的診斷圖片。
    if (image && al_get_bitmap_width(image) == 64 && al_get_bitmap_height(image) == 64) return nullptr;
    return image;
}
}

StoryScene::StoryScene(Game& game, StoryChapter chapter, Outcome outcome, std::function<void()> onFinish)
    : Scene(game), chapter(chapter), dialogue(game.resources().font(AssetPaths::FONT_CHINESE, 32)),
      onFinish(std::move(onFinish)) {
    auto& resources = game.resources();
    background = loadStoryImage(resources, backdropFor(chapter).path);
    if (!background) background = loadStoryImage(resources, AssetPaths::MENU_BACKGROUND);
    if (chapter == StoryChapter::Prologue) {
        landmark = loadStoryImage(resources, "assets/images/maps/campus/auditorium.png");
    }
    shell = loadStoryImage(resources, "assets/images/objects/snail_shell.png");

    const CharacterId players[] = {game.session().p1Char, game.session().p2Char};
    for (std::size_t i = 0; i < portraits.size(); ++i) {
        const auto& character = CharacterInfo::get(players[i]);
        names[i] = "P" + std::to_string(i + 1) + "  " + character.displayName();
        portraits[i] = loadStoryImage(resources, character.portraitPath(false));
        if (!portraits[i]) portraits[i] = loadStoryImage(resources, character.framePath("walk", "down", 0));
    }
    dialogue.reset(storyLines(chapter, outcome));
}

void StoryScene::onEnter() { game.audio().playBgm(AssetPaths::BGM_LOBBY); }

void StoryScene::update(double dt) {
    if (finished || !dialogue.update(game, dt)) return;
    finished = true;
    if (onFinish) onFinish();
}

void StoryScene::applyDebugOption(const std::string& key, const std::string& value) {
    if (!game.isScreenshotMode() || key != "outcome") return;
    if (value == "p1win") dialogue.reset(storyLines(chapter, Outcome::P1Win));
    else if (value == "p2win") dialogue.reset(storyLines(chapter, Outcome::P2Win));
    else if (value == "draw") dialogue.reset(storyLines(chapter, Outcome::Draw));
}

void StoryScene::draw() {
    al_clear_to_color(al_map_rgb(36, 31, 47));
    if (background) UiDraw::coverScreen(background, al_map_rgb(140, 132, 150));
    if (landmark) UiDraw::fitImage(landmark, 640, 248, 620, 355, al_map_rgb(180, 170, 186));

    const auto outline = al_map_rgb(16, 12, 22);
    const auto neutral = al_map_rgb(226, 214, 204);
    const auto gold = al_map_rgb(255, 214, 104);
    const ALLEGRO_COLOR team[] = {al_map_rgb(119, 185, 255), al_map_rgb(255, 128, 132)};
    const StorySpeaker active = dialogue.speaker();
    auto* labelFont = game.resources().font(AssetPaths::FONT_CHINESE, 23);
    UiDraw::outlinedText(labelFont, gold, outline, 640, 31, ALLEGRO_ALIGN_CENTRE, backdropFor(chapter).title);

    const float centers[] = {300, 980};
    const StorySpeaker players[] = {StorySpeaker::P1, StorySpeaker::P2};
    for (std::size_t i = 0; i < portraits.size(); ++i) {
        const bool dimmed = active != StorySpeaker::Narrator && active != players[i];
        const unsigned char brightness = dimmed ? 134 : 255;
        if (portraits[i]) {
            UiDraw::fitImage(portraits[i], centers[i], 248, 296, 296,
                             al_map_rgb(brightness, brightness, brightness));
        }
        UiDraw::outlinedText(labelFont, team[i], outline, centers[i], 416, ALLEGRO_ALIGN_CENTRE, names[i]);
    }

    if (active == StorySpeaker::Shell && shell) {
        UiDraw::fitImage(shell, 640, 330, 109, 109, al_map_rgb(255, 249, 218));
    }

    switch (active) {
    case StorySpeaker::P1: dialogue.draw(game, names[0], team[0]); break;
    case StorySpeaker::P2: dialogue.draw(game, names[1], team[1]); break;
    case StorySpeaker::Shell: dialogue.draw(game, "蝸牛殼", gold); break;
    default: dialogue.draw(game, "旁白", neutral); break;
    }
}
