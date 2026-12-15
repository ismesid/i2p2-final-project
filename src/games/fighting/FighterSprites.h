#pragma once

#include "entities/CharacterInfo.h"

#include <allegro5/allegro.h>

#include <vector>

class ResourceManager;

// 對打角色的動作
// Ultimate = 大招凍結時的戰場內起手影格（計畫 011）
enum class FighterAction { Idle, Walk, Jump, Fall, Light, Heavy, Hit, Guard, Skill, Ko, Ultimate, Count };

// 一個角色在對打中所有動作的影格（只畫朝右，朝左時翻轉）
// 檔名：assets/images/characters/<角色>/fight_<動作>_<n>.png；走路沿用 walk_right_0..3
// 缺圖的動作退回「走路第 0 格」，畫面不會出現洋紅色方塊
class FighterSprites {
public:
    FighterSprites(ResourceManager& res, CharacterId id);

    ALLEGRO_BITMAP* frame(FighterAction action, int index) const;   // index 超出範圍會夾在最後一格
    int frameCount(FighterAction action) const;
    double scale() const;   // 繪製縮放：讓四個角色畫面高度都約 95 px

private:
    std::vector<ALLEGRO_BITMAP*> frames[static_cast<int>(FighterAction::Count)];
    double drawScale = 1;
};
