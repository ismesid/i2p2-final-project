#include "games/fighting/FightingMap.h"

#include "core/Game.h"
#include "games/fighting/FightingConfig.h"

#include <allegro5/allegro_primitives.h>

FightingMap FightingMap::lakeside() {
    FightingMap m;
    m.mapName = "成功湖畔";

    // 地面：寬 900 置中，從 y=600 一路到畫面底部（兩側是湖）
    const double groundW = 900;
    const double groundX = (Game::SCREEN_W - groundW) / 2;
    m.platformList.push_back({Rect(groundX, 600, groundW, Game::SCREEN_H - 600), false});

    // 3 個可下穿平台：左、右比地面高 130 px（一段跳約 180 px 跳得上去），中間再高 130 px
    m.platformList.push_back({Rect(250, 470, 200, 16), true});
    m.platformList.push_back({Rect(540, 340, 200, 16), true});
    m.platformList.push_back({Rect(830, 470, 200, 16), true});

    m.spawns[0] = Vec2(440, 600);
    m.spawns[1] = Vec2(840, 600);

    // 出局邊界：左右超出畫面 100 px、或掉到畫面下方 100 px（上方不設限，被打高還會掉回來）
    m.safeArea = Rect(-100, -100000, Game::SCREEN_W + 200, 100000 + Game::SCREEN_H + 100);
    m.waterY = 630;
    return m;
}

const std::string& FightingMap::name() const { return mapName; }
const std::vector<Platform>& FightingMap::platforms() const { return platformList; }
Vec2 FightingMap::spawnPoint(int playerIndex) const { return spawns[playerIndex == 1 ? 0 : 1]; }

void FightingMap::drawEdgeWarning(double x, double y) {
    const double w = FightingConfig::EDGE_WARNING_W;
    const double h = 14;
    al_draw_filled_rectangle(x, y, x + w, y + h, al_map_rgb(205, 60, 50));
    for (double k = 0; k + 8 <= w; k += 10) {
        al_draw_line(x + k, y + h, x + k + 8, y, al_map_rgb(245, 235, 225), 3);
    }
}

bool FightingMap::isOutOfBounds(const Vec2& feet) const { return !safeArea.contains(feet.x, feet.y); }

void FightingMap::draw() const {
    // 天空（低彩度，不搶角色焦點）
    al_clear_to_color(al_map_rgb(176, 196, 214));
    // 遠方樹林
    al_draw_filled_rectangle(0, 520, Game::SCREEN_W, waterY, al_map_rgb(120, 150, 125));
    // 湖
    al_draw_filled_rectangle(0, waterY, Game::SCREEN_W, Game::SCREEN_H, al_map_rgb(92, 130, 170));
    for (int i = 0; i < 6; ++i) {   // 水波紋
        double y = waterY + 18 + i * 16;
        al_draw_line(0, y, Game::SCREEN_W, y, al_map_rgb(110, 150, 190), 2);
    }

    for (const Platform& p : platformList) {
        const Rect& b = p.box;
        if (p.passThrough) {
            // 木板平台
            al_draw_filled_rectangle(b.x, b.y, b.right(), b.bottom(), al_map_rgb(150, 105, 70));
            al_draw_line(b.x, b.y + 2, b.right(), b.y + 2, al_map_rgb(190, 145, 100), 3);
        } else {
            // 地面：草皮 + 泥土
            al_draw_filled_rectangle(b.x, b.y, b.right(), b.bottom(), al_map_rgb(120, 95, 70));
            al_draw_filled_rectangle(b.x, b.y, b.right(), b.y + 14, al_map_rgb(95, 150, 80));
            // 兩端邊緣：紅白警示斜線，提醒「再過去就會掉進湖裡」
            drawEdgeWarning(b.x, b.y);
            drawEdgeWarning(b.right() - FightingConfig::EDGE_WARNING_W, b.y);
        }
    }
}
