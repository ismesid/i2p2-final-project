#pragma once

#include "games/crown/CrownConfig.h"
#include "utils/Rect.h"

#include <array>
#include <iosfwd>
#include <string>
#include <vector>

struct ALLEGRO_BITMAP;
class Random;
class ResourceManager;

// 校園地圖：一張草地底圖，上面疊屋頂、湖、禮堂、樹、圍欄等地標。
// 所有圖片、碰撞框與出生點都用同一個世界座標（左上原點、y 向下）。
class CrownMap {
public:
    // 一張畫在世界裡的圖片：source 是圖片內要取的範圍，dest 是畫到世界的位置。
    // groundY 是「接地線」，玩家腳底 y 比它大時就畫在這張圖前面。
    struct MapImage {
        ALLEGRO_BITMAP* bitmap = nullptr;
        Rect source;
        Rect dest;
        double groundY = 0;

        void draw() const;
    };

    explicit CrownMap(ResourceManager& resources);

    bool wallBlocks(const Rect& feet) const;
    // 這個框有沒有碰到任何水坑（玩家用腳底附近的小框判斷，計畫 008）
    bool inPuddle(const Rect& box) const;
    const Rect& worldBounds() const;
    Vec2 playerSpawn(int playerIndex) const;
    Vec2 shellSpawnPoint() const;
    // 舍監的活動範圍（左上農地，計畫 008）與開局位置
    const Rect& supervisorArea() const;
    Vec2 supervisorSpawn() const;
    // 世界外框往內 80 px 的四條邊上隨機取一點（狗出現、重生用；有沒有被擋由呼叫者檢查）
    Vec2 randomEdgePoint(Random& random) const;
    // 依接地線由上到下排好的地標，讓遊戲和玩家交錯繪製
    const std::vector<MapImage>& props() const;

    void drawGround() const;   // 底層：草地、湖、橋、水坑、屋頂
    void drawDebug() const;

private:
    void loadCampus(ResourceManager& resources);
    void loadRoof();
    bool readCampusLine(const std::string& key, std::istringstream& input, ResourceManager& resources);
    bool readRoofLine(const std::string& key, std::istringstream& input);

    // 屋頂原圖座標 → 世界座標（x、y 倍率不同，還原舊版的非等比顯示）
    Vec2 roofToWorld(double sourceX, double sourceY) const;
    Rect roofRectToWorld(const Rect& source) const;

    // 預設值和資料檔相同：資料檔讀不到時仍有世界外框與出生點，角色不會卡在 (0,0)
    Rect world{0, 0, CrownConfig::DEFAULT_WORLD_W, CrownConfig::DEFAULT_WORLD_H};
    Rect roofSource;   // 屋頂原圖中被使用的範圍
    Rect roofDest;     // 畫到世界的位置
    std::vector<Rect> walls;
    std::vector<Rect> puddles;   // 水坑範圍（同時也是畫水坑圖的位置）
    std::array<Vec2, 2> playerSpawns{Vec2(CrownConfig::DEFAULT_P1_X, CrownConfig::DEFAULT_SPAWN_Y),
                                     Vec2(CrownConfig::DEFAULT_P2_X, CrownConfig::DEFAULT_SPAWN_Y)};
    Vec2 shellSpawn{CrownConfig::DEFAULT_SHELL_X, CrownConfig::DEFAULT_SHELL_Y};
    Rect npcArea{CrownConfig::DEFAULT_NPC_AREA_X, CrownConfig::DEFAULT_NPC_AREA_Y,
                 CrownConfig::DEFAULT_NPC_AREA_W, CrownConfig::DEFAULT_NPC_AREA_H};
    Vec2 npcSpawn{CrownConfig::DEFAULT_NPC_SPAWN_X, CrownConfig::DEFAULT_NPC_SPAWN_Y};
    std::vector<MapImage> groundImages;
    std::vector<MapImage> propImages;
};
