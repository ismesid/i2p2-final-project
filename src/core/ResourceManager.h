#pragma once

#include <allegro5/allegro.h>
#include <allegro5/allegro_audio.h>
#include <allegro5/allegro_font.h>

#include <map>
#include <string>

// 素材快取：同一個檔案只載入一次，程式結束時統一釋放
// 找不到圖片時回傳洋紅色方塊（並在 stderr 印出路徑），遊戲不會當機
class ResourceManager {
public:
    ResourceManager() = default;
    ~ResourceManager();
    ResourceManager(const ResourceManager&) = delete;
    ResourceManager& operator=(const ResourceManager&) = delete;

    ALLEGRO_BITMAP* bitmap(const std::string& path);
    ALLEGRO_FONT* font(const std::string& path, int size);
    ALLEGRO_SAMPLE* sample(const std::string& path);   // 找不到回傳 nullptr

    void clear();

private:
    std::map<std::string, ALLEGRO_BITMAP*> bitmaps;
    std::map<std::string, ALLEGRO_FONT*> fonts;
    std::map<std::string, ALLEGRO_SAMPLE*> samples;
};
