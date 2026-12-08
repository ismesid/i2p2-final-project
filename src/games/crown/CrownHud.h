#pragma once

#include "ui/CooldownIcon.h"

#include <array>
#include <vector>

class CrownPlayer;
class ResourceManager;

// 搶蝸牛殼的 HUD：
//   左上 P1、右上 P2 各一個面板：頭像、名字、持有秒數條（持殼時旁邊閃小蝸牛殼）
//   面板下方：兩個技能冷卻圖示（加速、大招；M4）；再下一排是狀態圖示列（M5）：
//     暈眩、加速、減速、視野、隱形各附剩餘秒數；撿到 +5 秒／瞬移時短暫顯示 1.5 秒
//   上方中央：比賽用時 mm:ss
//   畫面上方約 1/3：開場倒數「3、2、1、開始！」（不蓋住中央的殼）；勝利橫幅置中
class CrownHud {
public:
    explicit CrownHud(ResourceManager& resources);

    void update(double dt);   // 短暫圖示倒數
    // 在某位玩家的狀態列短暫顯示一個圖示 1.5 秒（+5 秒、瞬移）；playerIndex 為 1 或 2
    void flashIcon(int playerIndex, const char* iconPath);

    // 不是 const：要透過 Character::skill() 讀技能冷卻
    void drawPlayerPanels(std::array<CrownPlayer, 2>& players, double elapsed);
    void drawClock(double elapsed);
    void drawCountdown(double remaining);   // 顯示 3、2、1
    void drawGoText();                       // 顯示「開始！」
    void drawWinBanner(int winner);          // 「P1 搶到入住憑證！」

private:
    void drawPanel(const CrownPlayer& player, float x, double elapsed);
    void drawSkillIcons(CrownPlayer& player, float x);
    // 狀態圖示列：P1 從 x 往右排、P2 從 x 往左排
    void drawStatusIcons(const CrownPlayer& player, float x, bool growRight);
    void drawStatusIcon(const char* iconPath, float x, double seconds, bool showSeconds);
    void drawCenterText(const char* text, int fontSize, bool chinese);

    ResourceManager& resources;
    CooldownIcon skillIcon;

    // 短暫圖示：哪張圖、還剩幾秒
    struct Flash {
        const char* iconPath;
        double remaining;
    };
    std::array<std::vector<Flash>, 2> flashes;   // [0] = P1、[1] = P2
};
