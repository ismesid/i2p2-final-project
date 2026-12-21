#include "games/fighting/Projectile.h"

#include "games/fighting/FightingConfig.h"
#include "games/fighting/FightingMap.h"
#include "games/fighting/PlatformCharacter.h"

#include <allegro5/allegro_primitives.h>

#include <algorithm>

Projectile::Projectile(Character& owner, const AttackData& attack, const Vec2& center, int direction, double speed,
                       ProjectileType type, const FightingMap& map)
    : shooter(owner), data(attack), dir(direction), speed(speed), look(type), map(map) {
    pos = center;
}

void Projectile::update(double dt) {
    pos.x += dir * speed * dt;
    traveled += speed * dt;

    // 飛超過射程 → 消失（每種飛行道具射程不同，見 FightingConfig）
    if (traveled >= maxRange()) {
        kill();
        return;
    }

    // 飛出世界邊界 → 消失（座標是世界座標，不是螢幕）
    if (pos.x < -60 || pos.x > FightingConfig::WORLD_W + 60) {
        kill();
        return;
    }
    // 撞到實心地面（屋頂側邊）→ 消失；可下穿的平台不擋
    for (const Platform& p : map.platforms()) {
        if (!p.passThrough && hitbox().overlaps(p.box)) {
            kill();
            return;
        }
    }
}

double Projectile::maxRange() const {
    switch (look) {
    case ProjectileType::Pen: return FightingConfig::PEN_RANGE;
    case ProjectileType::HeavyArrow: return FightingConfig::ARROW_RANGE;
    case ProjectileType::Book:
    default: return FightingConfig::BOOK_RANGE;
    }
}

Rect Projectile::hitbox() const {
    return Rect(pos.x - data.reachW / 2, pos.y - data.reachH / 2, data.reachW, data.reachH);
}

const Character& Projectile::owner() const { return shooter; }
const AttackData& Projectile::attack() const { return data; }
int Projectile::direction() const { return dir; }
ProjectileType Projectile::type() const { return look; }

void Projectile::draw() {
    // F3 用簡單圖形；計畫 007 換成圖片
    Rect b = hitbox();
    ALLEGRO_COLOR outline = al_map_rgb(40, 40, 50);
    ALLEGRO_COLOR team = PlatformCharacter::playerColor(shooter.playerIndex());
    double tipX = (dir > 0) ? b.right() : b.x;   // 筆尖在飛行方向那一端

    // 重筆箭拖尾（計畫 011 U2）：箭身後面兩層漸淡的線（外層深藍、內層淡藍），長度不超過已飛的距離
    if (look == ProjectileType::HeavyArrow) {
        double tailX = (dir > 0) ? b.x : b.right();
        double cy = b.center().y;
        double len = std::min(traveled, 110.0);
        const int STEPS = 6;
        for (int i = 0; i < STEPS; ++i) {
            double x0 = tailX - dir * len * i / STEPS;
            double x1 = tailX - dir * len * (i + 1) / STEPS;
            float a = 0.7f * (1 - static_cast<float>(i) / STEPS);   // 越後面越淡
            al_draw_line(x0, cy, x1, cy, al_map_rgba_f(0.15f * a, 0.25f * a, 0.55f * a, a), 10);
            al_draw_line(x0, cy, x1, cy, al_map_rgba_f(0.6f * a, 0.85f * a, a, a), 4);
        }
    }

    switch (look) {
    case ProjectileType::Pen:
    case ProjectileType::HeavyArrow: {
        float thick = (look == ProjectileType::Pen) ? 4 : 8;
        double tailX = (dir > 0) ? b.x : b.right();
        double cy = b.center().y;
        al_draw_line(tailX, cy, tipX - dir * 6, cy, team, thick);
        al_draw_filled_triangle(tipX, cy, tipX - dir * 10, cy - thick, tipX - dir * 10, cy + thick,
                                al_map_rgb(240, 235, 220));
        if (look == ProjectileType::HeavyArrow) {
            // 重筆箭：尾巴加兩道速度線
            al_draw_line(tailX - dir * 18, cy - 6, tailX - dir * 4, cy - 6, al_map_rgba(255, 255, 255, 160), 2);
            al_draw_line(tailX - dir * 18, cy + 6, tailX - dir * 4, cy + 6, al_map_rgba(255, 255, 255, 160), 2);
        }
        break;
    }
    case ProjectileType::Book:
        al_draw_filled_rectangle(b.x, b.y, b.right(), b.bottom(), al_map_rgb(150, 60, 55));
        al_draw_filled_rectangle(b.x + 3, b.y + 3, b.right() - 3, b.y + 7, al_map_rgb(240, 230, 200));   // 書頁
        al_draw_rectangle(b.x, b.y, b.right(), b.bottom(), outline, 2);
        break;
    }
}

void Projectile::setPierceGuard(bool pierce) { pierceGuard = pierce; }
bool Projectile::piercesGuard() const { return pierceGuard; }
