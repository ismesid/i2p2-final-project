#pragma once

#include "core/GameSession.h"
#include "core/Scene.h"
#include "scenes/StoryActor.h"
#include "scenes/StoryCamera.h"
#include "scenes/StoryScript.h"
#include "ui/DialogBox.h"

#include <allegro5/allegro.h>

#include <memory>
#include <string>
#include <vector>

// 故事模式的劇情畫面（計畫 012）
//
// 劇本在 assets/data/story/scenes.txt；這個場景只負責「照劇本播放」：
// 一條一條執行指令，遇到台詞（SAY／NARRATE）或標題卡（TITLE）就停下來等玩家按鍵，
// 其他指令（換背景、走位、鏡頭、特效…）立刻執行，動畫在背景播。
// 一次可以播好幾段場景（例如 after2_steal 接 after2_common），全部播完就交給 StoryFlow 前往下一關。
//
// 繪製分兩層：
//   舞台層（背景＋角色）：套 StoryCamera 的鏡頭 transform，可以推近、橫移、震動
//   UI 層（CG、對峙切入、黑邊、對話框、標題卡、白閃、操作提示）：螢幕座標，不受鏡頭影響
class StoryScene : public Scene {
public:
    // sceneIds：要依序播放的場景；roles：決定劇本裡 W／L 是誰的那一關結果
    StoryScene(Game& game, std::vector<std::string> sceneIds, Outcome roles);

    void update(double dt) override;
    void draw() override;
    // 截圖驗收用：scene=<步驟名或場景 id>、outcome1..3=p1win|p2win|draw、skipto=<第幾句>
    void applyDebugOption(const std::string& key, const std::string& value) override;

private:
    // 正在等什麼（等到了才執行下一條指令）
    enum class Wait { None, Line, Title, Timer, Actors };

    // 一張背景的狀態（換背景時舊的淡出、新的淡入）
    struct Background {
        bool black = true;
        std::string path;            // 完整路徑（已換成暫代圖）
        ALLEGRO_COLOR tint;
        bool split = false;          // 左右對切（結局）
        std::string winPath, losePath;
    };

    void reset();                                  // 從頭開始播 sceneIds
    void runCommands();                            // 一直執行到需要等待為止
    void execute(const StoryCommand& cmd);
    void finish();                                 // 全部播完 → 下一關
    void fastForwardTo(int lineNumber);            // 截圖用：快轉到第 n 句台詞

    StoryActor* actorFor(const std::string& who) const;
    bool winnerIsP2() const;
    std::vector<StoryActor*> allActors() const;
    bool anyActorMoving() const;
    std::string imagePath(const std::string& relative) const;   // 找不到 M2 新圖就用暫代圖

    void drawBackground(const Background& bg, float alpha) const;
    void drawCoverRect(const std::string& path, ALLEGRO_COLOR tint, float x, float y, float w, float h) const;
    void drawCg() const;
    void drawCutIn() const;
    void drawTitle() const;
    void drawHint() const;

    StoryScript script;
    std::vector<std::string> sceneIds;
    Outcome roles;
    size_t sceneIndex = 0;
    size_t commandIndex = 0;
    bool finished = false;

    // 角色：P1 永遠站左、P2 永遠站右、校長站中間
    std::unique_ptr<StoryActor> p1, p2, kao;
    StoryActor* speaker = nullptr;   // 正在說話的人（旁白時為 nullptr）

    Wait wait = Wait::None;
    double waitTimer = 0;
    DialogBox dialog;
    int blipCounter = 0;             // 每打 2 個字播一次打字音
    int linesShown = 0;              // 已播到第幾句（skipto 用）
    int pendingSkipTo = -1;
    bool fastForwarding = false;

    StoryCamera camera;
    Background background, previousBackground;
    double backgroundFade = 1;       // 0→1：新背景淡入

    std::string cgPath;
    bool cgOn = false;
    double cgAlpha = 0;
    double cgTime = 0;

    bool cutInOn = false;
    int cutInSide = 1;               // 強調哪一側：1＝P1（左）、2＝P2（右）
    double cutInTime = 0;

    std::string titleText;
    double titleTime = 0;

    double clock = 0;
    std::string debugScene;          // 截圖用：指定的場景
};
