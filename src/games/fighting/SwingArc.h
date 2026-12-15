#pragma once

#include "entities/GameObject.h"
#include "utils/Rect.h"

#include <allegro5/allegro.h>

class PlatformCharacter;
class ResourceManager;

// 揮擊範圍特效（計畫 011 試玩回饋）：近戰招式進入判定階段時，在判定框上畫角色專屬的刀光，
// 圖片縮放到剛好等於判定框 → 玩家看得出「打得到哪裡」。
//   Student 撕頁拳／紅勾、Roachy 甲翅刃／觸角抓取、Mystery 問號拳／驚嘆號（GPT 依 Astra 設計繪製）
// 兩格動畫：前半段畫第 0 格（出手），後半段畫第 1 格（消散並淡出）。
// 刀光跟著出招者移動（輕攻擊可以邊走邊打），0.14 秒（重攻擊 0.22 秒）後自己 kill()。
class SwingArc : public GameObject {
public:
    SwingArc(ResourceManager& res, const PlatformCharacter& owner, bool heavy);

    void update(double dt) override;
    void draw() override;

private:
    const PlatformCharacter& owner;   // 每回合重建角色時特效也會清掉，所以參考一定有效
    Rect offset;                      // 判定框相對出招者腳底的位置
    int facing;
    ALLEGRO_BITMAP* frames[2];        // 圖片由 ResourceManager 擁有；缺圖時是 nullptr（不畫）
    double life;
    double timer = 0;
};
