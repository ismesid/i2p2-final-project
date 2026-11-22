#pragma once

#include <random>

// 亂數產生器：可以用固定種子，讓除錯截圖每次結果都一樣
class Random {
public:
    explicit Random(unsigned seed = 12345);

    void seed(unsigned value);
    int range(int low, int high);           // [low, high] 的整數
    double real(double low, double high);   // [low, high) 的小數

private:
    std::mt19937 engine;
};
