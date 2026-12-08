#pragma once

#include "ui/CooldownIcon.h"

#include <array>

class CrownPlayer;
class ResourceManager;

// 搶蝸牛殼的 HUD：
//   左上 P1、右上 P2 各一個面板：頭像、名字、持有秒數條（持殼時旁邊閃小蝸牛殼）
//   面板下方：兩個技能冷卻圖示（加速、大招；M4），狀態圖示列（M5）之後接在旁邊
//   上方中央：比賽用時 mm:ss
//   畫面上方約 1/3：開場倒數「3、2、1、開始！」（不蓋住中央的殼）；勝利橫幅置中
class CrownHud {
public:
    explicit CrownHud(ResourceManager& resources);

    // 不是 const：要透過 Character::skill() 讀技能冷卻
    void drawPlayerPanels(std::array<CrownPlayer, 2>& players, double elapsed);
    void drawClock(double elapsed);
    void drawCountdown(double remaining);   // 顯示 3、2、1
    void drawGoText();                       // 顯示「開始！」
    void drawWinBanner(int winner);          // 「P1 搶到入住憑證！」

private:
    void drawPanel(const CrownPlayer& player, float x, double elapsed);
    void drawSkillIcons(CrownPlayer& player, float x);
    void drawCenterText(const char* text, int fontSize, bool chinese);

    ResourceManager& resources;
    CooldownIcon skillIcon;
};
