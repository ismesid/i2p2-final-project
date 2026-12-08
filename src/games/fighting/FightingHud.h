#pragma once

#include <string>

class PlatformCharacter;
class ResourceManager;

// 對打的畫面資訊：HP 條（含白色殘影）、勝場圓點、計時、頭上 P1/P2、中央大字幕
// HUD 只負責「畫」，不改任何遊戲狀態；資料由 FightingGame 每幀傳進來
class FightingHud {
public:
    // 每回合開始呼叫：殘影回到滿血
    void resetRound();
    // 每幀呼叫：讓殘影慢慢追上真正的 HP
    void update(double dt, const PlatformCharacter& p1, const PlatformCharacter& p2);

    void draw(ResourceManager& res, const PlatformCharacter& p1, const PlatformCharacter& p2, const int wins[2],
              double timeLeft, bool overtime) const;
    // 中央大字幕（Round 1、Fight!、P1 Wins…）；text 為空就不畫
    void drawBanner(ResourceManager& res, const std::string& text, const std::string& subText) const;

private:
    void drawPlayerPanel(ResourceManager& res, const PlatformCharacter& p, int wins, int index) const;
    void drawHeadLabel(ResourceManager& res, const PlatformCharacter& p) const;
    void drawOffscreenArrow(const PlatformCharacter& p) const;   // 角色在畫面外時，邊緣的指示箭頭

    double ghostHp[2] = {0, 0};      // 白色殘影目前的 HP 值
    double ghostDelay[2] = {0, 0};   // 被打後先停一下才開始減少
    int lastHp[2] = {-1, -1};
    double blinkTime = 0;            // 能量集滿時閃爍用
};
