#pragma once

#include "utils/Rect.h"

#include <array>
#include <iosfwd>
#include <string>
#include <vector>

struct ALLEGRO_BITMAP;
class ResourceManager;

// 屋頂素材與碰撞資料共用同一個世界座標系。
class CrownMap {
public:
    explicit CrownMap(ResourceManager& resources);

    bool wallBlocks(const Rect& feet) const;
    const Rect& worldBounds() const;
    Vec2 playerSpawn(int playerIndex) const;
    void draw() const;
    void drawDebug() const;

private:
    struct Ledge {
        Rect area;
        double landY = 0;
    };

    void load(double& scale, std::string& roofPath, std::string& outsidePath);
    bool readGeometry(const std::string& key, std::istringstream& input);

    Rect world;
    Rect walkBounds{313, 305, 1610, 657};
    std::vector<Rect> walls;
    Rect upper;
    std::vector<Ledge> ledges;
    std::array<Vec2, 2> playerSpawns{Vec2(420, 820), Vec2(1780, 820)};
    Vec2 shellSpawn;
    Rect npcArea;
    ALLEGRO_BITMAP* roof = nullptr;
    ALLEGRO_BITMAP* grass = nullptr;
};
