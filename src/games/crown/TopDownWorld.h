#pragma once

#include "utils/Rect.h"

class TopDownCharacter;

// 介面：俯視角角色移動時問「世界」這個腳底框能不能站
// 角色不需要認識地圖，所以同一個角色類別可以放在不同場地（M1 空場地、M2 屋頂）
class TopDownWorld {
public:
    virtual ~TopDownWorld() = default;
    virtual bool isBlocked(const Rect& feet, const TopDownCharacter& who) const = 0;
};
