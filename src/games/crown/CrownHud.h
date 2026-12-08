#pragma once

#include <array>

class CrownPlayer;
class ResourceManager;

// 搶蝸牛殼的 HUD（基本版，M3）：
//   左上 P1、右上 P2 各一個面板：頭像、名字、持有秒數條（持殼時旁邊閃小蝸牛殼）
//   上方中央：比賽用時 mm:ss
//   畫面中央：開場倒數「3、2、1、開始！」與勝利橫幅
// 技能冷卻圖示（M4）與狀態圖示列（M5）之後加在玩家面板下方。
class CrownHud {
public:
    explicit CrownHud(ResourceManager& resources);

    void drawPlayerPanels(const std::array<CrownPlayer, 2>& players, double elapsed);
    void drawClock(double elapsed);
    void drawCountdown(double remaining);   // 顯示 3、2、1
    void drawGoText();                       // 顯示「開始！」
    void drawWinBanner(int winner);          // 「P1 搶到入住憑證！」

private:
    void drawPanel(const CrownPlayer& player, float x, double elapsed);
    void drawCenterText(const char* text, int fontSize, bool chinese);

    ResourceManager& resources;
};
