#pragma once

#include "core/GameSession.h"
#include "core/Scene.h"
#include "entities/Animation.h"
#include "ui/ButtonMenu.h"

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
    std::string headline() const;

    GameResult result;
    ButtonMenu menu;
    bool leaving = false;

    // 勝者走路動畫與影格寬度，供搶蝸牛殼結算計算離場終點。
    Animation winnerWalk;
    float winnerHalfWidth = 0;
    double walkTimer = 0;
};
