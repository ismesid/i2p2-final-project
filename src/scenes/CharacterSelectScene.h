#pragma once

#include "core/Scene.h"
#include "entities/Animation.h"

// 角色選擇（三款小遊戲共用）：兩位玩家同時各自選角
// P1：A/D 換角、F 確認、G 取消；P2：←/→ 換角、, 確認、. 取消；ESC 回上一頁
class CharacterSelectScene : public Scene {
public:
    explicit CharacterSelectScene(Game& game);

    void onEnter() override;
    void update(double dt) override;
    void draw() override;

private:
    static constexpr int CHARACTER_COUNT = 4;

    void updatePlayer(int player, int& cursor, bool& confirmed);
    // 故事模式兩人不能選同一個角色（劇情對話才分得出誰是誰，計畫 012）：對方已確認這張卡 → 不能確認
    bool takenByOther(int player, int index) const;
    void drawCard(int index);
    void drawPlayerPanel(int player, int cursor, bool confirmed);
    void goBack();
    void startGame();

    int p1Cursor = 0;
    int p2Cursor = 0;
    bool p1Confirmed = false;
    bool p2Confirmed = false;
    double readyTimer = 0;     // 兩人都確認後等 0.5 秒再開始
    bool leaving = false;
    Animation walkAnims[CHARACTER_COUNT];
};
