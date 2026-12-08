#pragma once

#include <memory>
#include <string>

class CrownGame;
class CrownPlayer;
class Random;

// 道具效果的抽象父類別：道具箱裡放一個 ItemEffect，撿到時只呼叫 apply()（多型）。
// 6 種效果是 6 個子類別；「隨機挑哪一種」只寫在 create() 這一個 switch 裡。
class ItemEffect {
public:
    // 除錯用的種類編號（--set spawnitem=<編號>@x,y），順序同計畫 002 §3.11
    enum Type { BLIND = 0, SPEED_UP = 1, SLOW_DOWN = 2, SELF_STUN = 3, TIME_BONUS = 4, TELEPORT = 5 };

    virtual ~ItemEffect() = default;

    // picker：撿到的人；opponent：另一位玩家
    virtual void apply(CrownPlayer& picker, CrownPlayer& opponent, CrownGame& game) = 0;
    virtual std::string name() const = 0;   // 撿到時頭上漂浮的文字
    virtual bool isGood() const = 0;        // 對撿到的人是好事（綠字）還是壞事（紅字）

    static std::unique_ptr<ItemEffect> createRandom(Random& random);   // 6 種等機率
    static std::unique_ptr<ItemEffect> create(int type);               // 編號不對回傳 nullptr
};
