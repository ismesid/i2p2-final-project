#include "games/crown/CrownMap.h"

#include "core/ResourceManager.h"
#include "games/crown/CrownConfig.h"

#include <allegro5/allegro_primitives.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <sstream>

namespace {

bool atEnd(std::istringstream& input) {
    input >> std::ws;
    return input.eof();
}

bool readRect(std::istringstream& input, Rect& value) {
    return (input >> value.x >> value.y >> value.w >> value.h) &&
           std::isfinite(value.x) && std::isfinite(value.y) &&
           std::isfinite(value.w) && std::isfinite(value.h) && value.w > 0 && value.h > 0;
}

Rect scaled(const Rect& rect, double scale) {
    return Rect(rect.x * scale, rect.y * scale, rect.w * scale, rect.h * scale);
}

void outline(const Rect& rect, ALLEGRO_COLOR color) {
    al_draw_rectangle(rect.x, rect.y, rect.right(), rect.bottom(), color, 5);
}

}  // namespace

CrownMap::CrownMap(ResourceManager& resources) {
    double scale = CrownConfig::MAP_SCALE;
    std::string roofPath = CrownConfig::ROOF_IMAGE;
    std::string outsidePath = CrownConfig::GRASS_IMAGE;
    load(scale, roofPath, outsidePath);

    world = Rect(0, 0, CrownConfig::MAP_IMAGE_WIDTH * scale, CrownConfig::MAP_IMAGE_HEIGHT * scale);
    walkBounds = scaled(walkBounds, scale);
    upper = scaled(upper, scale);
    npcArea = scaled(npcArea, scale);
    shellSpawn = shellSpawn * scale;
    for (Vec2& spawn : playerSpawns) spawn = spawn * scale;
    for (Rect& wall : walls) wall = scaled(wall, scale);
    for (Ledge& ledge : ledges) {
        ledge.area = scaled(ledge.area, scale);
        ledge.landY *= scale;
    }

    roof = resources.bitmap("assets/" + roofPath);
    grass = resources.bitmap("assets/" + outsidePath);
    // 素材讀不到時 ResourceManager 給的是 64×64 佔位圖，外圍改用場景的草地底色。
    if (grass && al_get_bitmap_width(grass) == 64 && al_get_bitmap_height(grass) == 64) grass = nullptr;
}

void CrownMap::load(double& scale, std::string& roofPath, std::string& outsidePath) {
    std::ifstream file(CrownConfig::MAP_FILE);
    if (!file) {
        std::fprintf(stderr, "[CrownMap] 找不到地圖資料：%s\n", CrownConfig::MAP_FILE);
        return;
    }

    std::string line;
    int lineNumber = 0;
    while (std::getline(file, line)) {
        ++lineNumber;
        const auto comment = line.find('#');
        if (comment != std::string::npos) line.erase(comment);
        std::istringstream input(line);
        std::string key;
        if (!(input >> key)) continue;

        bool valid;
        if (key == "scale") {
            double value;
            valid = (input >> value) && std::isfinite(value) && value > 0 && atEnd(input);
            if (valid) scale = value;
        } else if (key == "background" || key == "outside") {
            std::string value;
            valid = (input >> value) && atEnd(input);
            if (valid) (key == "background" ? roofPath : outsidePath) = value;
        } else {
            valid = readGeometry(key, input);
        }
        if (!valid) {
            std::fprintf(stderr, "[CrownMap] %s 第 %d 行格式錯誤（%s）\n",
                         CrownConfig::MAP_FILE, lineNumber, key.c_str());
        }
    }
}

bool CrownMap::readGeometry(const std::string& key, std::istringstream& input) {
    if (key == "spawn_p1" || key == "spawn_p2" || key == "spawn_shell") {
        Vec2 point;
        if (!(input >> point.x >> point.y) || !std::isfinite(point.x) ||
            !std::isfinite(point.y) || !atEnd(input)) return false;
        if (key == "spawn_shell") shellSpawn = point;
        else playerSpawns[key == "spawn_p1" ? 0 : 1] = point;
        return true;
    }
    if (key == "ledge") {
        Ledge ledge;
        if (!readRect(input, ledge.area) || !(input >> ledge.landY) ||
            !std::isfinite(ledge.landY) || !atEnd(input)) return false;
        ledges.push_back(ledge);
        return true;
    }

    Rect rect;
    if (!readRect(input, rect) || !atEnd(input)) return false;
    if (key == "bounds") walkBounds = rect;
    else if (key == "wall") walls.push_back(rect);
    else if (key == "upper") upper = rect;
    else if (key == "npc_area") npcArea = rect;
    else return false;
    return true;
}

bool CrownMap::wallBlocks(const Rect& feet) const {
    if (feet.x < walkBounds.x || feet.y < walkBounds.y ||
        feet.right() > walkBounds.right() || feet.bottom() > walkBounds.bottom()) return true;

    return std::any_of(walls.begin(), walls.end(), [&feet](const Rect& wall) { return wall.overlaps(feet); });
}

const Rect& CrownMap::worldBounds() const { return world; }
Vec2 CrownMap::playerSpawn(int playerIndex) const { return playerSpawns[playerIndex - 1]; }

void CrownMap::draw() const {
    if (grass) {
        al_draw_scaled_bitmap(grass, 0, 0, al_get_bitmap_width(grass), al_get_bitmap_height(grass),
                              world.x, world.y, world.w, world.h, 0);
    }
    al_draw_scaled_bitmap(roof, 0, 0, al_get_bitmap_width(roof), al_get_bitmap_height(roof),
                          world.x, world.y, world.w, world.h, 0);
}

void CrownMap::drawDebug() const {
    outline(walkBounds, al_map_rgb(150, 235, 105));
    for (const Rect& wall : walls) outline(wall, al_map_rgb(35, 245, 95));
    if (upper.w > 0) outline(upper, al_map_rgb(50, 230, 255));
    for (const Ledge& ledge : ledges) outline(ledge.area, al_map_rgb(255, 220, 65));
}
