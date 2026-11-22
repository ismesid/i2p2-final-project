#pragma once

// 冷卻計時器：start() 之後倒數，倒數到 0 就 ready()
class Cooldown {
public:
    explicit Cooldown(double totalSeconds = 0);

    void start();                       // 以預設總時間開始冷卻
    void start(double seconds);         // 以指定秒數開始冷卻
    void update(double dt);
    void reset();                       // 立即可用

    bool ready() const;
    double remaining() const;
    double total() const;
    // 0 = 可用，1 = 剛開始冷卻（給 UI 畫扇形）
    double ratio() const;

private:
    double totalTime;
    double remainingTime = 0;
};
