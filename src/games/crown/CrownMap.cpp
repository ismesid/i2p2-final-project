#include "games/crown/CrownMap.h"

#include "core/ResourceManager.h"
#include "games/crown/CrownConfig.h"
#include "utils/Random.h"

#include <allegro5/allegro_primitives.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <functional>
#include <sstream>

namespace {

// ResourceManager 找不到圖片時回傳的替代圖大小
constexpr double MISSING_IMAGE_SIZE = 64;

bool atEnd(std::istringstream& input) {
    input >> std::ws;
    return input.eof();
}

bool readNumber(std::istringstream& input, double& value) {
    return (input >> value) && std::isfinite(value);
}

bool readRect(std::istringstream& input, Rect& value) {
    return readNumber(input, value.x) && readNumber(input, value.y) &&
           readNumber(input, value.w) && readNumber(input, value.h) && value.w > 0 && value.h > 0;
}

Rect bitmapRect(ALLEGRO_BITMAP* bitmap) {
    return Rect(0, 0, al_get_bitmap_width(bitmap), al_get_bitmap_height(bitmap));
}

void outline(const Rect& rect, ALLEGRO_COLOR color, float thickness = 5) {
    al_draw_rectangle(rect.x, rect.y, rect.right(), rect.bottom(), color, thickness);
}

// 逐行讀文字檔：去掉 # 之後的註解，把「關鍵字 + 其餘欄位」交給 handle 處理。
// handle 回傳 false 代表格式錯誤，印出檔名與行號方便修正。
using LineHandler = std::function<bool(const std::string& key, std::istringstream& input)>;

void readDataFile(const char* path, const LineHandler& handle) {
    std::ifstream file(path);
    if (!file) {
        std::fprintf(stderr, "[CrownMap] 找不到地圖資料：%s\n", path);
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
        if (!handle(key, input)) {
            std::fprintf(stderr, "[CrownMap] %s 第 %d 行格式錯誤（%s）\n", path, lineNumber, key.c_str());
        }
    }
}

}  // namespace

void CrownMap::MapImage::draw() const {
    al_draw_scaled_bitmap(bitmap, source.x, source.y, source.w, source.h, dest.x, dest.y, dest.w, dest.h, 0);
}

CrownMap::CrownMap(ResourceManager& resources) {
    loadCampus(resources);
    loadRoof();
    // 地標依接地線排序一次，之後每幀只要和兩名玩家交錯繪製
    std::stable_sort(propImages.begin(), propImages.end(),
                     [](const MapImage& a, const MapImage& b) { return a.groundY < b.groundY; });
}

void CrownMap::loadCampus(ResourceManager& resources) {
    readDataFile(CrownConfig::CAMPUS_FILE, [&](const std::string& key, std::istringstream& input) {
        return readCampusLine(key, input, resources);
    });
}

void CrownMap::loadRoof() {
    // 屋頂檔沿用屋頂原圖座標，必須先由校園檔的 roof 行知道屋頂放在世界哪裡
    if (roofSource.w <= 0 || roofSource.h <= 0) {
        std::fprintf(stderr, "[CrownMap] %s 缺少 roof 行，略過屋頂碰撞\n", CrownConfig::CAMPUS_FILE);
        return;
    }
    readDataFile(CrownConfig::ROOF_FILE, [this](const std::string& key, std::istringstream& input) {
        return readRoofLine(key, input);
    });
}

bool CrownMap::readCampusLine(const std::string& key, std::istringstream& input, ResourceManager& resources) {
    if (key == "world") {
        double w, h;
        if (!readNumber(input, w) || !readNumber(input, h) || w <= 0 || h <= 0 || !atEnd(input)) return false;
        world = Rect(0, 0, w, h);
        return true;
    }
    if (key == "spawn_p1" || key == "spawn_p2" || key == "spawn_shell") {
        Vec2 point;
        if (!readNumber(input, point.x) || !readNumber(input, point.y) || !atEnd(input)) return false;
        if (key == "spawn_shell") shellSpawn = point;
        else playerSpawns[key == "spawn_p1" ? 0 : 1] = point;
        return true;
    }
    if (key == "block") {
        Rect rect;
        if (!readRect(input, rect) || !atEnd(input)) return false;
        walls.push_back(rect);
        return true;
    }

    // 其餘都是圖片。先確認關鍵字正確再載圖，打錯字時不會多印一條「找不到圖片」
    if (key != "background" && key != "roof" && key != "ground" && key != "prop") return false;
    std::string path;
    if (!(input >> path)) return false;
    MapImage image;
    image.bitmap = resources.bitmap("assets/" + path);
    image.source = bitmapRect(image.bitmap);

    if (key == "background") {
        // 底圖等比縮放到世界寬度，上下多出來的部分平均裁掉
        if (!atEnd(input) || world.w <= 0) return false;
        // 底圖缺檔時 ResourceManager 給 64×64 洋紅替代圖；不畫它，畫面就是 CrownGame 清的純色草地
        if (image.source.w == MISSING_IMAGE_SIZE && image.source.h == MISSING_IMAGE_SIZE) return true;
        const double usedHeight = image.source.w * world.h / world.w;
        image.source.y = (image.source.h - usedHeight) / 2;
        image.source.h = usedHeight;
        image.dest = world;
        groundImages.push_back(image);
        return true;
    }
    if (key == "roof") {
        if (!readRect(input, image.source) || !readRect(input, image.dest) || !atEnd(input)) return false;
        roofSource = image.source;
        roofDest = image.dest;
        groundImages.push_back(image);
        return true;
    }
    if (key == "ground") {
        if (!readRect(input, image.dest) || !atEnd(input)) return false;
        groundImages.push_back(image);
        return true;
    }
    if (key == "prop") {
        if (!readRect(input, image.dest) || !readNumber(input, image.groundY) || !atEnd(input)) return false;
        propImages.push_back(image);
        return true;
    }
    return false;
}

bool CrownMap::readRoofLine(const std::string& key, std::istringstream& input) {
    if (key == "ledge") {
        Ledge ledge;
        double landY;
        if (!readRect(input, ledge.area) || !readNumber(input, landY) || !atEnd(input)) return false;
        ledge.area = roofRectToWorld(ledge.area);
        ledge.landY = roofToWorld(0, landY).y;
        ledges.push_back(ledge);
        return true;
    }

    Rect rect;
    if (!readRect(input, rect) || !atEnd(input)) return false;
    rect = roofRectToWorld(rect);
    if (key == "wall") walls.push_back(rect);
    else if (key == "upper") upper = rect;
    else if (key == "npc_area") npcArea = rect;
    else return false;
    return true;
}

Vec2 CrownMap::roofToWorld(double sourceX, double sourceY) const {
    return Vec2(roofDest.x + (sourceX - roofSource.x) * roofDest.w / roofSource.w,
                roofDest.y + (sourceY - roofSource.y) * roofDest.h / roofSource.h);
}

Rect CrownMap::roofRectToWorld(const Rect& source) const {
    const Vec2 topLeft = roofToWorld(source.x, source.y);
    return Rect(topLeft.x, topLeft.y,
                source.w * roofDest.w / roofSource.w, source.h * roofDest.h / roofSource.h);
}

bool CrownMap::wallBlocks(const Rect& feet) const {
    // 整個腳底框必須留在世界裡
    if (feet.x < world.x || feet.y < world.y || feet.right() > world.right() || feet.bottom() > world.bottom()) {
        return true;
    }
    return std::any_of(walls.begin(), walls.end(), [&feet](const Rect& wall) { return wall.overlaps(feet); });
}

const Rect& CrownMap::worldBounds() const { return world; }
Vec2 CrownMap::playerSpawn(int playerIndex) const { return playerSpawns[playerIndex - 1]; }
Vec2 CrownMap::shellSpawnPoint() const { return shellSpawn; }
const Rect& CrownMap::supervisorArea() const { return npcArea; }

const CrownMap::Ledge* CrownMap::ledgeAt(const Vec2& feet) const {
    for (const Ledge& ledge : ledges) {
        if (ledge.area.contains(feet.x, feet.y)) return &ledge;
    }
    return nullptr;
}

Vec2 CrownMap::randomEdgePoint(Random& random) const {
    // 先選上、下、左、右哪一條邊，再在那條邊上隨機取位置
    const Rect inner = world.inflated(-CrownConfig::EDGE_INSET);
    switch (random.range(0, 3)) {
    case 0: return Vec2(random.real(inner.x, inner.right()), inner.y);
    case 1: return Vec2(random.real(inner.x, inner.right()), inner.bottom());
    case 2: return Vec2(inner.x, random.real(inner.y, inner.bottom()));
    default: return Vec2(inner.right(), random.real(inner.y, inner.bottom()));
    }
}
const std::vector<CrownMap::MapImage>& CrownMap::props() const { return propImages; }

void CrownMap::drawGround() const {
    for (const MapImage& image : groundImages) image.draw();
}

void CrownMap::drawDebug() const {
    outline(roofDest, al_map_rgb(255, 255, 255), 3);
    for (const Rect& wall : walls) outline(wall, al_map_rgb(35, 245, 95));
    if (upper.w > 0) outline(upper, al_map_rgb(50, 230, 255));
    for (const Ledge& ledge : ledges) outline(ledge.area, al_map_rgb(255, 220, 65));
    if (npcArea.w > 0) outline(npcArea, al_map_rgb(255, 140, 40), 3);   // 舍監範圍（橘框）
    // 地標接地線（洋紅）：玩家腳底低於這條線才會畫在地標前面
    for (const MapImage& prop : propImages) {
        al_draw_line(prop.dest.x, prop.groundY, prop.dest.right(), prop.groundY, al_map_rgb(255, 60, 220), 2);
    }
}
