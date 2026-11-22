#pragma once

#include <string>

// 通用狀態效果種類（小遊戲專屬的短暫提示由各遊戲 HUD 自己處理）
enum class StatusType { SpeedUp, SlowDown, Blind, Invisible };

// 一筆狀態效果：同一種類可以來自不同來源（例如技能加速 "boost"、道具加速 "item"），各自計時
struct StatusEffect {
    StatusType type;
    std::string source;
    double remaining;   // 剩餘秒數
    double value;       // 倍率（加速 1.5 = 速度 ×1.5；減速 2 = 速度 ÷2）
};
