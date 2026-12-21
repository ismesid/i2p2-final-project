#pragma once

#include "entities/CharacterInfo.h"
#include "entities/GameObject.h"

#include <allegro5/allegro.h>

#include <vector>

// 格擋成功的特效（計畫 011，取代原本藍色的格擋火花）：在防守部位爆開一下，0.22 秒後自己 kill()
// 四個角色各有自己的樣子：
//   Student 白色撞擊星＋米白紙片往上飛、Roachy 琥珀色 X＋棕金碎光、
//   Bob 藍白四芒星＋木屑與石墨、Mystery 黃色「!」碎成小方塊
// 碎片部分是「資料驅動」：建構子依角色填顏色、大小、數量，同一段程式畫；
// 中心圖形用 BurstShape 分支畫
class BlockBurst : public GameObject {
public:
    // where = 防守部位；facing = 防守方面向（碎片往攻擊者那一側、往上飛）
    BlockBurst(CharacterId defender, const Vec2& where, int facing);

    void update(double dt) override;
    void draw() override;

private:
    enum class BurstShape { Star, Cross, FourPointStar, Exclaim };

    struct Debris {
        Vec2 offset;     // 相對爆開點的位置
        Vec2 velocity;
        float w;
        float h;
        ALLEGRO_COLOR color;
    };

    void drawCenter(float t) const;   // t = 0～1

    BurstShape shape = BurstShape::Star;
    ALLEGRO_COLOR centerColor;
    std::vector<Debris> debris;
    double gravity = 600;    // 碎片往下掉的加速度（紙片比較輕，掉得慢）
    double timer = 0;
};
