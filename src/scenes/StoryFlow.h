#pragma once

#include "core/GameSession.h"

#include <string>
#include <vector>

class Game;

// 故事模式的關卡順序（唯一控制點）
// 順序：序章劇情 → 第一關 搶蝸牛殼 → 劇情 → 第二關 對打 → 劇情 → 第三關 宿舍物資爭奪戰 → 結局
// 劇情畫面是 StoryScene（計畫 012，組員 A 實作）；劇本在 assets/data/story/
class StoryFlow {
public:
    static void start(Game& game);   // 從序章開始
    static void next(Game& game);    // 前往下一步

    // 劇情步驟要播哪幾段場景（依三關的勝負選分支，見計畫 012 §3.2）
    // step：0 序章、2 第一關後、4 第二關後、6 結局
    // 這是「純函式」：只看參數，正式流程和截圖驗收都呼叫它，兩邊的分支邏輯保證一樣
    static std::vector<std::string> scenesForStep(int step, const Outcome outcomes[3]);
    // 劇情裡 W／L（勝方／敗方）要看哪一關的結果：序章回傳 Draw（W＝P1、L＝P2）
    static Outcome rolesOutcome(int step, const Outcome outcomes[3]);
    // 劇情步驟名稱（prologue／after1／after2／ending）→ step；不是步驟名回傳 -1
    static int stepFromName(const std::string& name);

private:
    static void goToStep(Game& game, int step);
};
