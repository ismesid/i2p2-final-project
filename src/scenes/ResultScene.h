#pragma once

#include "core/GameSession.h"
#include "core/Scene.h"
#include "entities/Animation.h"
#include "ui/ButtonMenu.h"
#include "ui/NameInput.h"

#include <allegro5/allegro_font.h>

// 共用結算畫面：依 Outcome 顯示勝／敗／平手／合作成功／合作失敗
// 按鈕：再玩一次 / 下一關（故事模式）或回大廳（自由模式）/ 主選單
class ResultScene : public Scene {
public:
    explicit ResultScene(Game& game);

    void onEnter() override;
    void update(double dt) override;
    void draw() override;
    void applyDebugOption(const std::string& key, const std::string& value) override;

private:
    void setupCharacters();
    void drawSupplyResult(const SupplyResult& stats);
    double walkDuration() const;
    void drawWinner(CharacterId id, const char* label, ALLEGRO_FONT* font, ALLEGRO_COLOR color);
    void drawCharacter(CharacterId id, ALLEGRO_BITMAP* frame, float x, float y, bool dimmed);
    // 對打勝方走到定位後跳舞：有 dance_0..3 就播放，沒有就用正面站姿做程式動畫（計畫 013 M3）
    void drawDance(CharacterId id, float x);
    std::string headline() const;
    // 角色英文名（標題字型沒有中文字形，所以不用 displayName）；自由模式兩人同角色時加上 (P1)／(P2)
    // withTag = false：不加 (P1)／(P2)（右邊數據欄用，組員 A 2026-12-21）
    std::string playerName(bool p1, bool withTag = true) const;
    void recordToLeaderboard();
    // 數據標籤裡的 {P1}／{P2} 換成角色名（各小遊戲不用知道角色名怎麼顯示）
    std::string statLabel(const std::string& label) const;

    void drawRegistration(ResourceManager& res);
    NameInput nameInput;
    bool pendingRecord = false;
    GameResult result;
    ButtonMenu menu;
    bool leaving = false;
    double clock = 0;      // 畫面開了幾秒（「New Record!」閃爍用）
    int recordRank = -1;   // 這場進了排行榜第幾名（0 = 第 1 名），沒進是 -1

    // 勝者走路動畫與影格寬度，供搶蝸牛殼結算計算離場終點。
    Animation winnerWalk;
    float winnerHalfWidth = 0;
    double walkTimer = 0;
    bool winnerCarries = false;   // 搶蝸牛殼：走路圖是抱殼圖（殼已在圖裡）；false = 殼用程式畫在胸前

    // 對打勝方的跳舞（計畫 013 M3）
    Animation winnerDance;
    bool hasDanceFrames = false;
    float danceScale = 1;         // 跳舞圖的放大倍率：用 walk_right_0 的高度算，切換時角色不會忽大忽小
    double danceTimer = 0;        // 開始跳舞後經過幾秒（程式動畫用）
};
