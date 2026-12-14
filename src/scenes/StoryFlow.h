#pragma once

class Game;

// 故事模式的關卡順序（唯一控制點）
// 順序：序章劇情 → 第一關 搶蝸牛殼 → 劇情 → 第二關 對打 → 劇情 → 第三關 宿舍物資爭奪戰 → 結局
// 關卡順序由組員 A 維護；劇情與結局畫面由組員 B 實作，目前都是 PlaceholderScene
class StoryFlow {
public:
    static void start(Game& game);   // 從序章開始
    static void next(Game& game);    // 前往下一步

private:
    static void goToStep(Game& game, int step);
};
