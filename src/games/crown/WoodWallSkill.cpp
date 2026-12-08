#include "games/crown/WoodWallSkill.h"

#include "games/crown/CrownConfig.h"
#include "games/crown/CrownGame.h"
#include "games/crown/WoodWall.h"

WoodWallSkill::WoodWallSkill(CrownPlayer& owner, CrownGame& game)
    : Skill(owner, CrownConfig::ULT_COOLDOWN, CrownConfig::WALL_ICON), player(owner), game(game) {}

void WoodWallSkill::update(double dt) {
    Skill::update(dt);
    if (!wall) return;
    wallTimer -= dt;
    if (wallTimer <= 0) removeWall();
}

bool WoodWallSkill::isActive() const { return wall != nullptr; }

bool WoodWallSkill::activate() {
    // 牆還在 → 這次按鍵是「提早收回」
    if (wall) {
        removeWall();
        return true;
    }

    // 牆中心：腳底往面向方向 150 px。牆一律橫放（同舊作，木牆不旋轉）
    const Vec2 center = player.position() + player.facing() * CrownConfig::WALL_DISTANCE;
    const Rect box(center.x - CrownConfig::WALL_W / 2, center.y - CrownConfig::WALL_H / 2, CrownConfig::WALL_W,
                   CrownConfig::WALL_H);
    // 只檢查地圖牆（同舊作 placeWall()）：重疊就放不出來、也不冷卻
    if (game.map().wallBlocks(box)) return false;

    wall = &game.addWoodWall(center, player);
    wallTimer = CrownConfig::WALL_SECONDS;
    // 放置者自己若和牆重疊，會在這一幀最後被 resolveStuck() 推到旁邊（不會卡住）
    // 對手若被牆壓到：推出去並暈眩（CrownGame 處理，順便把這面牆標記為「已暈過」）
    game.onWoodWallPlaced(*wall);
    return true;
}

void WoodWallSkill::removeWall() {
    wall->kill();          // CrownGame 會在這一幀結束時把它移除
    wall = nullptr;
    wallTimer = 0;
    startCooldown();       // 木牆：牆消失時才開始冷卻
}
