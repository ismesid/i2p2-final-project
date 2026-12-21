#include "scenes/StoryScene.h"

#include "core/AssetPaths.h"
#include "core/AudioManager.h"
#include "core/Game.h"
#include "core/InputManager.h"
#include "core/ResourceManager.h"
#include "scenes/StoryFlow.h"
#include "ui/UiDraw.h"

#include <allegro5/allegro_primitives.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <utility>

namespace {
const float W = static_cast<float>(Game::SCREEN_W);
const float H = static_cast<float>(Game::SCREEN_H);

// 角色固定站位（P1 左、P2 右，和選角、小遊戲一致）
const float P1_X = 330;
const float P2_X = 950;
const float KAO_X = 640;

const int TEXT_SIZE = 30;
const int NAME_SIZE = 26;
const double BACKGROUND_FADE_SECONDS = 0.4;
const double CG_FADE_SECONDS = 0.4;
const double TITLE_AUTO_SECONDS = 2.5;     // 標題卡停多久自動繼續
const double TITLE_FADE_SECONDS = 0.3;
const double BLIP_GAIN = 0.5;
const char* HINT_TEXT = "F / , / Space 繼續";
const Rect SKIP_BUTTON(W - 146, 6, 132, 34);

// M2 新圖還沒放進來時的暫代圖
struct Fallback {
    const char* storyImage;
    const char* temporary;
};
const Fallback FALLBACKS[] = {
    {"images/story/bg_bulletin.png", AssetPaths::MENU_BACKGROUND},
    {"images/story/bg_room_luxury.png", AssetPaths::SELECT_BACKGROUND},
    {"images/story/bg_room_shabby.png", AssetPaths::SELECT_BACKGROUND},
    {"images/story/bg_room_normal.png", AssetPaths::SELECT_BACKGROUND},
    {"images/story/bg_rooftop_garden.png", "assets/images/maps/fighting/rooftop_bg.png"},
    {"images/story/bg_lake_sunset.png", "assets/images/maps/fighting/lakeside_bg.png"},
    {"images/story/bg_tsmc_night.png", "assets/images/maps/fighting/rooftop_bg.png"},
};

// 背景濾鏡：normal、dim（壓暗）、night（夜晚偏藍）、warm、cool
ALLEGRO_COLOR filterTint(const std::string& name) {
    if (name == "dim") return al_map_rgb_f(0.55f, 0.55f, 0.55f);
    if (name == "night") return al_map_rgb_f(0.45f, 0.5f, 0.75f);
    if (name == "warm") return al_map_rgb_f(1.0f, 0.9f, 0.75f);
    if (name == "cool") return al_map_rgb_f(0.7f, 0.8f, 1.0f);
    return al_map_rgb_f(1, 1, 1);
}

// 顏色乘上透明度（Allegro 預設是 premultiplied alpha）
ALLEGRO_COLOR withAlpha(ALLEGRO_COLOR c, float a) {
    float r, g, b, oldA;
    al_unmap_rgba_f(c, &r, &g, &b, &oldA);
    return al_map_rgba_f(r * a, g * a, b * a, a);
}

Expression parseExpression(const std::string& s) {
    if (s == "happy") return Expression::Happy;
    if (s == "upset") return Expression::Upset;
    return Expression::Normal;
}

Emote parseEmote(const std::string& s) {
    if (s == "!") return Emote::Exclaim;
    if (s == "?") return Emote::Question;
    if (s == "sweat") return Emote::Sweat;
    if (s == "anger") return Emote::Anger;
    if (s == "note") return Emote::Note;
    if (s == "dots") return Emote::Dots;
    return Emote::None;
}

ActorPose parsePose(const std::string& s) {
    if (s == "win") return ActorPose::Win;
    if (s == "lose") return ActorPose::Lose;
    if (s == "shell") return ActorPose::Shell;
    if (s == "back") return ActorPose::Back;
    if (s == "front") return ActorPose::Front;
    return ActorPose::Idle;
}

bool hasArg(const StoryCommand& cmd, const std::string& word) {
    return std::find(cmd.args.begin(), cmd.args.end(), word) != cmd.args.end();
}

// 句子以驚嘆號結尾 → 說話者跳一下
bool endsWithExclaim(const std::string& text) {
    const std::string full = "！";
    if (!text.empty() && text.back() == '!') return true;
    return text.size() >= full.size() && text.compare(text.size() - full.size(), full.size(), full) == 0;
}

}  // namespace

StoryScene::StoryScene(Game& game, std::vector<std::string> sceneIds, Outcome roles)
    : Scene(game), sceneIds(std::move(sceneIds)), roles(roles) {
    script.load("assets/data/story/scenes.txt", "assets/data/story/lines.txt");

    // 啟動時檢查一次字型缺字（缺的字會印在 stderr）
    static bool glyphsChecked = false;
    if (!glyphsChecked) {
        glyphsChecked = true;
        std::vector<std::string> extra = {HINT_TEXT, "ESC 跳過", "高維園", "???", "THE END"};
        for (int i = 0; i < CharacterInfo::count(); i++) {
            extra.push_back(CharacterInfo::get(CharacterInfo::fromIndex(i)).displayName());
        }
        script.checkGlyphs(game.resources().font(AssetPaths::FONT_CHINESE, TEXT_SIZE), extra);
    }
    reset();
}

// ───────────────────────── 播放流程 ─────────────────────────

void StoryScene::reset() {
    const GameSession& s = game.session();
    p1 = std::make_unique<PlayerActor>(s.p1Char, P1_X);
    p2 = std::make_unique<PlayerActor>(s.p2Char, P2_X);
    kao = std::make_unique<KaoActor>(KAO_X);
    speaker = nullptr;

    sceneIndex = 0;
    commandIndex = 0;
    finished = false;
    wait = Wait::None;
    linesShown = 0;
    camera = StoryCamera();
    background = Background();
    previousBackground = Background();
    backgroundFade = 1;
    cgOn = false;
    cgAlpha = 0;
    cutInOn = false;
    titleText.clear();
}

bool StoryScene::winnerIsP2() const { return roles == Outcome::P2Win; }

StoryActor* StoryScene::actorFor(const std::string& who) const {
    if (who == "P1") return p1.get();
    if (who == "P2") return p2.get();
    if (who == "KAO") return kao.get();
    // 平手時 W＝P1、L＝P2
    if (who == "W") return winnerIsP2() ? p2.get() : p1.get();
    if (who == "L") return winnerIsP2() ? p1.get() : p2.get();
    std::fprintf(stderr, "[StoryScene] 不認得的角色代號 %s\n", who.c_str());
    return nullptr;
}

std::vector<StoryActor*> StoryScene::allActors() const { return {kao.get(), p1.get(), p2.get()}; }

bool StoryScene::anyActorMoving() const {
    for (StoryActor* a : allActors()) {
        if (a->isMoving()) return true;
    }
    return false;
}

std::string StoryScene::imagePath(const std::string& relative) const {
    std::string full = "assets/" + relative;
    if (al_filename_exists(full.c_str())) return full;
    for (const Fallback& f : FALLBACKS) {
        if (relative == f.storyImage) return f.temporary;
    }
    std::fprintf(stderr, "[StoryScene] 找不到圖片 %s\n", full.c_str());
    return "";
}

void StoryScene::runCommands() {
    while (wait == Wait::None && !finished) {
        if (sceneIndex >= sceneIds.size()) {
            finish();
            return;
        }
        const std::vector<StoryCommand>& cmds = script.commands(sceneIds[sceneIndex]);
        if (commandIndex >= cmds.size()) {
            sceneIndex++;          // 這段場景播完 → 下一段
            commandIndex = 0;
            continue;
        }
        execute(cmds[commandIndex++]);
    }
}

void StoryScene::finish() {
    if (finished) return;
    finished = true;
    StoryFlow::next(game);
}

void StoryScene::execute(const StoryCommand& cmd) {
    const std::string& op = cmd.op;
    const std::vector<std::string>& a = cmd.args;
    ResourceManager& res = game.resources();
    auto arg = [&](size_t i) -> std::string { return i < a.size() ? a[i] : ""; };

    // ── 台詞類：SAY、NARRATE、TITLE、NAME（會停下來等玩家按鍵）──
    if (op == "SAY") {
        StoryActor* actor = actorFor(arg(0));
        if (!actor) return;
        std::string text = script.resolveText(cmd.text, actor->key());
        for (StoryActor* other : allActors()) other->setSpeaking(false);
        actor->setSpeaking(true);
        actor->setExpression(parseExpression(arg(1)));
        speaker = actor;
        PortraitSide side = (actor == p1.get()) ? PortraitSide::Left : PortraitSide::Right;
        dialog.setLine(res.font(AssetPaths::FONT_CHINESE, TEXT_SIZE), actor->name(), text, side, false,
                       actor->textSpeed());
        if (endsWithExclaim(text)) actor->hop();
        blipCounter = 0;
        linesShown++;
        wait = Wait::Line;
    } else if (op == "NARRATE") {
        for (StoryActor* other : allActors()) other->setSpeaking(false);
        speaker = nullptr;
        dialog.setLine(res.font(AssetPaths::FONT_CHINESE, TEXT_SIZE), "", cmd.text, PortraitSide::None, true, 26);
        linesShown++;
        wait = Wait::Line;
    } else if (op == "TITLE") {
        titleText = cmd.text;
        titleTime = 0;
        wait = Wait::Title;
    } else if (op == "NAME") {
        if (StoryActor* actor = actorFor(arg(0))) actor->setName(cmd.text);
    // ── 舞台類：背景、音樂、角色走位與姿勢 ──
    } else if (op == "BG" || op == "BG_SPLIT") {
        previousBackground = background;
        background = Background();
        if (op == "BG_SPLIT") {
            background.black = false;
            background.split = true;
            background.winPath = imagePath(arg(0));
            background.losePath = imagePath(arg(1));
        } else if (arg(0) != "black") {
            background.black = false;
            background.path = imagePath(arg(0));
            background.tint = filterTint(arg(1));
        }
        backgroundFade = 0;
    } else if (op == "BGM") {
        game.audio().playBgm("assets/" + arg(0));
    } else if (op == "ENTER") {
        if (StoryActor* actor = actorFor(arg(0))) {
            bool edge = arg(1) == "edge";
            int from = (arg(1) == "left") ? -1 : 1;
            actor->enter(from, edge, hasArg(cmd, "now"));
        }
    } else if (op == "EXIT") {
        if (StoryActor* actor = actorFor(arg(0))) actor->exitTo(arg(1) == "left" ? -1 : 1, hasArg(cmd, "fast"));
    } else if (op == "MOVE") {
        if (StoryActor* actor = actorFor(arg(0))) actor->moveTo(static_cast<float>(std::atof(arg(1).c_str())));
    } else if (op == "HIDE") {
        if (StoryActor* actor = actorFor(arg(0))) actor->hide();
    } else if (op == "POSE") {
        if (StoryActor* actor = actorFor(arg(0))) actor->setPose(parsePose(arg(1)));
    } else if (op == "SILHOUETTE") {
        if (StoryActor* actor = actorFor(arg(0))) actor->setSilhouette(arg(1) == "on");
    } else if (op == "SHAKE") {
        if (StoryActor* actor = actorFor(arg(0))) actor->shake();
    } else if (op == "EMOTE") {
        if (StoryActor* actor = actorFor(arg(0))) actor->showEmote(parseEmote(arg(1)));
    // ── 鏡頭與特效類 ──
    } else if (op == "CAM") {
        bool cut = hasArg(cmd, "cut");
        cutInOn = false;   // 換鏡頭時對峙切入結束
        if (arg(0) == "close") {
            if (StoryActor* actor = actorFor(arg(1))) camera.closeOn(actor->x(), StoryActor::FEET_Y - 200, cut);
        } else if (arg(0) == "two") {
            camera.two(p1->x(), p2->x(), cut);
        } else if (arg(0) == "pan") {
            camera.pan(arg(1) != "left");
        } else {
            camera.wide(cut);
        }
    } else if (op == "LETTERBOX") {
        camera.setLetterbox(arg(0) == "on");
    } else if (op == "CUTIN") {
        if (arg(0) == "off") {
            cutInOn = false;
        } else if (StoryActor* actor = actorFor(arg(0))) {
            cutInOn = true;
            cutInSide = (actor == p2.get()) ? 2 : 1;
            cutInTime = 0;
        }
    } else if (op == "CG") {
        if (arg(0) == "off") {
            cgOn = false;
        } else {
            // 檔案不存在（M2 美術還沒做好）就略過，不顯示洋紅方塊
            std::string full = "assets/" + arg(0);
            if (al_filename_exists(full.c_str())) {
                cgPath = full;
                cgOn = true;
                cgTime = 0;
            }
        }
    } else if (op == "FLASH") {
        camera.flash();
    } else if (op == "QUAKE") {
        camera.quake();
    // ── 流程類 ──
    } else if (op == "WAIT") {
        if (a.empty()) {
            wait = Wait::Actors;
        } else {
            waitTimer = std::atof(arg(0).c_str());
            wait = Wait::Timer;
        }
    } else {
        std::fprintf(stderr, "[StoryScene] 第 %d 行：不認得的指令 %s\n", cmd.lineNumber, op.c_str());
    }
}

void StoryScene::fastForwardTo(int lineNumber) {
    // 一路執行指令，所有等待都直接跳過，直到第 lineNumber 句台詞出現
    while (!finished) {
        if (wait == Wait::Line && linesShown >= lineNumber) break;
        if (wait == Wait::Title) titleText.clear();
        wait = Wait::None;
        for (StoryActor* actor : allActors()) actor->finishMovement();
        runCommands();
    }
    for (StoryActor* actor : allActors()) actor->finishMovement();
    dialog.showAll();
    camera.snap();
    camera.snapEffects();
    backgroundFade = 1;
    cgAlpha = cgOn ? 1 : 0;
}

void StoryScene::update(double dt) {
    if (finished) return;
    clock += dt;

    if (pendingSkipTo > 0) {
        int target = pendingSkipTo;
        pendingSkipTo = -1;
        fastForwardTo(target);
        if (finished) return;
    }

    InputManager& in = game.input();
    const bool clickedSkip = titleText.empty() && in.mouseClicked() &&
                             SKIP_BUTTON.contains(in.mouseX(), in.mouseY());
    if (in.backPressed() || clickedSkip) {
        finish();
        return;
    }

    // 動畫
    for (StoryActor* actor : allActors()) actor->update(dt);
    camera.update(dt);
    backgroundFade = std::min(1.0, backgroundFade + dt / BACKGROUND_FADE_SECONDS);
    cgTime += dt;
    cgAlpha = cgOn ? std::min(1.0, cgAlpha + dt / CG_FADE_SECONDS) : std::max(0.0, cgAlpha - dt / CG_FADE_SECONDS);
    cutInTime += dt;

    // 等待中的事情
    switch (wait) {
    case Wait::Line: {
        int typed = dialog.update(dt);
        if (speaker) {
            speaker->onCharsTyped(typed);
            speaker->setMouthMoving(!dialog.isDone() && !dialog.text().lastShownIsPause());
            // 每打 2 個字播一次打字音（說話者各自的音高）
            for (int i = 0; i < typed; i++) {
                if (blipCounter % 2 == 0) game.audio().playSfx(speaker->blipSound(), BLIP_GAIN);
                blipCounter++;
            }
        }
        if (in.menuConfirm()) {
            if (!dialog.isDone()) {
                dialog.showAll();   // 第一次按：整句出現
            } else {
                wait = Wait::None;  // 第二次按：下一句
                if (speaker) speaker->setMouthMoving(false);
            }
        }
        break;
    }
    case Wait::Title:
        titleTime += dt;
        if (titleTime >= TITLE_AUTO_SECONDS || (titleTime > TITLE_FADE_SECONDS && in.menuConfirm())) {
            wait = Wait::None;
            titleText.clear();
        }
        break;
    case Wait::Timer:
        waitTimer -= dt;
        if (waitTimer <= 0) wait = Wait::None;
        break;
    case Wait::Actors:
        if (!anyActorMoving()) wait = Wait::None;
        break;
    case Wait::None:
        break;
    }

    runCommands();
}

// ───────────────────────── 截圖驗收 ─────────────────────────

void StoryScene::applyDebugOption(const std::string& key, const std::string& value) {
    GameSession& s = game.session();
    if (key == "outcome") {
        int step = StoryFlow::stepFromName(debugScene);
        if (step > 0) {
            // 只有舊逆襲預覽需要由第三關勝者反推前兩關。
            if (debugScene == "comeback") {
                s.storyOutcomes[0] = s.storyOutcomes[1] =
                    value == "p1win" ? Outcome::P2Win : Outcome::P1Win;
            }
            applyDebugOption("outcome" + std::to_string(step / 2), value);
        }
        return;
    }
    if (key == "skipto") {
        // 先記著，第一次 update 才快轉（scene=／outcome= 可能排在後面，會重設播放位置）
        pendingSkipTo = std::atoi(value.c_str());
        return;
    }
    if (key == "scene") {
        debugScene = value;
    } else if (key.size() == 8 && key.compare(0, 7, "outcome") == 0 && key[7] >= '1' && key[7] <= '3') {
        Outcome o = Outcome::Draw;
        if (value == "p1win") o = Outcome::P1Win;
        if (value == "p2win") o = Outcome::P2Win;
        s.storyOutcomes[key[7] - '1'] = o;
    } else {
        return;
    }

    // 依指定的場景重建（步驟名走 StoryFlow 的分支函式；具體場景 id 直接播）
    std::string name = debugScene.empty() ? "prologue" : debugScene;
    int step = StoryFlow::stepFromName(name);
    if (step >= 0) {
        sceneIds = StoryFlow::scenesForStep(step, s.storyOutcomes);
        roles = StoryFlow::rolesOutcome(step, s.storyOutcomes);
    } else {
        sceneIds = {name};
        int stage = (name.compare(0, 6, "after1") == 0) ? 0 : (name.compare(0, 6, "after2") == 0) ? 1 : 2;
        roles = (name.compare(0, 8, "prologue") == 0) ? Outcome::Draw : s.storyOutcomes[stage];
    }
    s.storyStep = (step >= 0) ? step : 0;
    reset();
}

// ───────────────────────── 繪製 ─────────────────────────

void StoryScene::drawCoverRect(const std::string& path, ALLEGRO_COLOR tint, float x, float y, float w,
                               float h) const {
    if (path.empty()) return;
    ALLEGRO_BITMAP* bmp = game.resources().bitmap(path);
    float bw = static_cast<float>(al_get_bitmap_width(bmp));
    float bh = static_cast<float>(al_get_bitmap_height(bmp));
    // 等比例放大到蓋滿 (w, h)，多出的部分從中間裁掉
    float scale = std::max(w / bw, h / bh);
    float sw = w / scale;
    float sh = h / scale;
    al_draw_tinted_scaled_bitmap(bmp, tint, (bw - sw) / 2, (bh - sh) / 2, sw, sh, x, y, w, h, 0);
}

void StoryScene::drawBackground(const Background& bg, float alpha) const {
    if (bg.black || alpha <= 0) return;
    if (!bg.split) {
        drawCoverRect(bg.path, withAlpha(bg.tint, alpha), 0, 0, W, H);
        return;
    }
    // 左右對切：勝方那一側放勝方圖（暖色）、敗方那一側放敗方圖（冷色）
    bool leftIsWinner = !winnerIsP2();
    ALLEGRO_COLOR warm = withAlpha(filterTint("warm"), alpha);
    ALLEGRO_COLOR cool = withAlpha(al_map_rgb_f(0.65f, 0.72f, 0.9f), alpha);
    drawCoverRect(leftIsWinner ? bg.winPath : bg.losePath, leftIsWinner ? warm : cool, 0, 0, W / 2, H);
    drawCoverRect(leftIsWinner ? bg.losePath : bg.winPath, leftIsWinner ? cool : warm, W / 2, 0, W / 2, H);
    al_draw_filled_rectangle(W / 2 - 3, 0, W / 2 + 3, H, al_premul_rgba_f(1, 1, 1, alpha * 0.9f));
}

void StoryScene::drawCg() const {
    if (cgAlpha <= 0 || cgPath.empty()) return;
    // 緩慢推近（Ken Burns）：6 秒內從 1.0 倍放大到 1.06 倍
    float zoom = 1.0f + 0.06f * static_cast<float>(std::min(1.0, cgTime / 6.0));
    float w = W * zoom;
    float h = H * zoom;
    drawCoverRect(cgPath, al_map_rgba_f(static_cast<float>(cgAlpha), static_cast<float>(cgAlpha),
                                        static_cast<float>(cgAlpha), static_cast<float>(cgAlpha)),
                  (W - w) / 2, (H - h) / 2, w, h);
}

void StoryScene::drawCutIn() const {
    if (!cutInOn) return;
    ResourceManager& res = game.resources();
    // 0.2 秒從兩側滑進來
    float slide = static_cast<float>(std::min(1.0, cutInTime / 0.2));
    float offset = (1 - slide) * 400;
    // 強調的一側閃亮
    float pulse = 0.75f + 0.25f * static_cast<float>(std::sin(clock * 10));
    float leftBright = (cutInSide == 1) ? pulse : 0.6f;
    float rightBright = (cutInSide == 2) ? pulse : 0.6f;

    // 斜切成兩半：左＝P1（藍）、右＝P2（紅）
    // 注意：al_draw_filled_polygon 的頂點要在畫面上「逆時針」排（左下→右下→右上→左上，y 軸朝下），方向反了會畫不出來；從哪個點開始沒關係
    float leftPoly[] = {-offset, H, 580 - offset, H, 700 - offset, 0, -offset, 0};
    float rightPoly[] = {580 + offset, H, W + offset, H, W + offset, 0, 700 + offset, 0};
    al_draw_filled_polygon(leftPoly, 4, al_map_rgb_f(0.18f * leftBright, 0.32f * leftBright, 0.8f * leftBright));
    al_draw_filled_polygon(rightPoly, 4, al_map_rgb_f(0.8f * rightBright, 0.2f * rightBright, 0.25f * rightBright));

    // 速度線：從中間往兩側流動的細白線
    for (int i = 0; i < 18; i++) {
        float y = 20.0f + i * 40.0f;
        float len = 120.0f + (i * 37) % 160;
        float travel = std::fmod(static_cast<float>(clock) * 900.0f + i * 173.0f, 760.0f);
        float dir = (i % 2 == 0) ? -1.0f : 1.0f;   // 偶數往左、奇數往右
        float x = 640 + dir * travel;
        al_draw_line(x, y, x + dir * len, y, al_premul_rgba_f(1, 1, 1, 0.22f), 3);
    }
    al_draw_line(700, 0, 580, H, al_map_rgb(255, 255, 255), 8);

    // 兩張放大的立繪（對嘴、眨眼照常）
    const float size = 420;
    p1->drawPortrait(res, 110 - offset, DialogBox::BOX_Y - size, size, false);
    p2->drawPortrait(res, W - 110 - size + offset, DialogBox::BOX_Y - size, size, true);
}

void StoryScene::drawTitle() const {
    if (titleText.empty()) return;
    ResourceManager& res = game.resources();
    float a = static_cast<float>(std::min(1.0, titleTime / TITLE_FADE_SECONDS));
    al_draw_filled_rectangle(0, 0, W, H, al_premul_rgba_f(0, 0, 0, a));
    ALLEGRO_COLOR gold = withAlpha(al_map_rgb(255, 214, 110), a);
    al_draw_line(W / 2 - 300 * a, H / 2 - 70, W / 2 + 300 * a, H / 2 - 70, gold, 2);
    al_draw_line(W / 2 - 300 * a, H / 2 + 70, W / 2 + 300 * a, H / 2 + 70, gold, 2);
    ALLEGRO_FONT* font = res.font(AssetPaths::FONT_CHINESE, 60);
    UiDraw::outlinedText(font, gold, withAlpha(al_map_rgb(60, 25, 10), a), W / 2,
                         H / 2 - al_get_font_line_height(font) / 2.0f, ALLEGRO_ALIGN_CENTRE, titleText, 3);
}

void StoryScene::drawHint() const {
    ALLEGRO_FONT* font = game.resources().font(AssetPaths::FONT_CHINESE, 18);
    // 放右上角（右下角會壓到對話框的邊框）
    UiDraw::outlinedText(font, al_map_rgb(235, 230, 220), al_map_rgb(20, 15, 25), SKIP_BUTTON.x - 16, 12, ALLEGRO_ALIGN_RIGHT,
                         HINT_TEXT, 2);
    const auto& in = game.input();
    const bool hover = SKIP_BUTTON.contains(in.mouseX(), in.mouseY());
    const auto color = hover ? al_map_rgb(255, 218, 105) : al_map_rgb(235, 230, 220);
    UiDraw::panel(SKIP_BUTTON.x, SKIP_BUTTON.y, SKIP_BUTTON.w, SKIP_BUTTON.h,
                  al_premul_rgba(20, 15, 25, 190), color);
    al_draw_text(font, color, SKIP_BUTTON.center().x, 12, ALLEGRO_ALIGN_CENTRE, "ESC 跳過");
}

void StoryScene::draw() {
    ResourceManager& res = game.resources();
    al_clear_to_color(al_map_rgb(0, 0, 0));

    // ── 舞台層（套鏡頭）──
    ALLEGRO_TRANSFORM saved;
    camera.begin(saved);
    // 舊背景：新背景淡入完成就不用畫；新背景是黑畫面時，舊背景跟著淡出
    if (backgroundFade < 1) {
        float oldAlpha = background.black ? 1.0f - static_cast<float>(backgroundFade) : 1.0f;
        drawBackground(previousBackground, oldAlpha);
    }
    drawBackground(background, static_cast<float>(backgroundFade));
    bool someoneTalking = (wait == Wait::Line) && speaker != nullptr;
    // 先畫沒說話的人，說話的人最後畫（在最上面）
    for (StoryActor* actor : allActors()) {
        if (actor != speaker || !someoneTalking) actor->draw(res, someoneTalking);
    }
    if (someoneTalking) speaker->draw(res, false);
    camera.end(saved);   // 一定要換回原本的 transform（淡入淡出黑幕會用到）

    // ── UI 層（螢幕座標）──
    drawCg();
    drawCutIn();
    camera.drawLetterbox();
    if (wait == Wait::Line) {
        dialog.drawBox();
        float px = 0, py = 0;
        if (speaker && !cutInOn && dialog.portraitTopLeft(px, py)) {
            speaker->drawPortrait(res, px, py, DialogBox::PORTRAIT_SIZE, speaker != p1.get());
        }
        dialog.drawText(res.font(AssetPaths::FONT_CHINESE, NAME_SIZE));
    }
    drawTitle();
    camera.drawFlash();
    if (titleText.empty()) drawHint();
}
