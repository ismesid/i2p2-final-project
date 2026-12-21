#pragma once

#include "core/InputManager.h"
#include "entities/CharacterInfo.h"
#include "utils/Rect.h"

#include <functional>
#include <string>
#include <vector>

class ResourceManager;

// 說明表的一列：按鍵、英文動作名稱、一句話效果
struct ControlRow {
    // 按鍵怎麼排：
    //   Keys  = 一個或並排幾個鍵（A D）
    //   Combo = 同時按，中間畫「+」（S + W）
    //   Pad   = 上左下右排成鍵盤上的倒 T 形（keys 要依序放 Up、Left、Down、Right）
    enum class Style { Keys, Combo, Pad };

    Style style = Style::Keys;
    std::vector<Action> keys;
    std::string name;   // 例："Jump"
    std::string text;   // 例："跳躍，空中再按一次二段跳"
};

// 一張說明表（純資料）：每款小遊戲自己填，ControlsGuide 只負責畫
struct ControlsSheet {
    std::string title;                 // 小遊戲名稱
    std::string goal;                  // 遊戲目標一句話
    std::vector<ControlRow> rows[2];   // [0] = P1 這欄、[1] = P2 這欄（招式依各自的角色）
    // 三列短表可在兩欄下方補充圖文規則。空白時沿用完整欄高。
    std::function<void(ResourceManager&, const Rect&)> drawRules;

    bool empty() const { return title.empty(); }
};

// 按鍵說明彈出視窗（共用 UI：搶蝸牛殼、對打）
//   Ready 模式：開場用。P1 按 F、P2 按 , 切換自己的 READY，兩人都 READY 後 0.4 秒關閉
//   View  模式：從暫停選單打開，只看不用準備（計畫 010 M2）
// 它不知道是哪款遊戲，只吃 ControlsSheet 資料 → 可以重用
class ControlsGuide {
public:
    enum class Mode { Ready, View };

    void open(const ControlsSheet& sheet, CharacterId p1, CharacterId p2, Mode mode);
    bool isOpen() const;
    Mode mode() const;

    void update(const InputManager& input, double dt);
    void draw(ResourceManager& resources) const;

private:
    static constexpr double CLOSE_DELAY = 0.4;   // 兩人都 READY 後，停一下讓玩家看到兩個 READY

    void drawColumn(ResourceManager& resources, int playerIndex, float x, float y, float w) const;
    void drawReadyBadge(ResourceManager& resources, int playerIndex, float cx, float y) const;
    static void drawKeys(ResourceManager& resources, const ControlRow& row, int player, float x, float cy);
    static void drawKeyCap(ResourceManager& resources, const std::string& label, float x, float y);

    ControlsSheet sheet;
    CharacterId chars[2] = {CharacterId::Student, CharacterId::Roachy};
    Mode currentMode = Mode::Ready;
    bool opened = false;
    bool ready[2] = {false, false};
    double closeTimer = -1;   // < 0 = 還沒開始倒數關閉
};
