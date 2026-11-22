#include "core/ResourceManager.h"

#include "core/AssetPaths.h"

#include <allegro5/allegro_ttf.h>

#include <cstdio>

ResourceManager::~ResourceManager() { clear(); }

ALLEGRO_BITMAP* ResourceManager::bitmap(const std::string& path) {
    auto it = bitmaps.find(path);
    if (it != bitmaps.end()) return it->second;

    ALLEGRO_BITMAP* bmp = al_load_bitmap(path.c_str());
    if (!bmp) {
        std::fprintf(stderr, "[ResourceManager] 找不到圖片：%s\n", path.c_str());
        // 建立 64x64 洋紅色替代圖，方便一眼看出缺了哪張
        bmp = al_create_bitmap(64, 64);
        ALLEGRO_BITMAP* oldTarget = al_get_target_bitmap();
        al_set_target_bitmap(bmp);
        al_clear_to_color(al_map_rgb(255, 0, 255));
        al_set_target_bitmap(oldTarget);
    }
    bitmaps[path] = bmp;
    return bmp;
}

ALLEGRO_FONT* ResourceManager::font(const std::string& path, int size) {
    std::string key = path + "#" + std::to_string(size);
    auto it = fonts.find(key);
    if (it != fonts.end()) return it->second;

    ALLEGRO_FONT* f = al_load_ttf_font(path.c_str(), size, 0);
    if (!f) {
        std::fprintf(stderr, "[ResourceManager] 找不到字型：%s，改用內建字型\n", path.c_str());
        f = al_create_builtin_font();
    } else if (path == AssetPaths::FONT_CHINESE) {
        // Cubic 11 缺少的字，由相同大小的備用字型補上。
        al_set_fallback_font(f, font(AssetPaths::FONT_CHINESE_FALLBACK, size));
    }
    fonts[key] = f;
    return f;
}

ALLEGRO_SAMPLE* ResourceManager::sample(const std::string& path) {
    auto it = samples.find(path);
    if (it != samples.end()) return it->second;

    ALLEGRO_SAMPLE* s = al_load_sample(path.c_str());
    if (!s) std::fprintf(stderr, "[ResourceManager] 找不到音效：%s\n", path.c_str());
    samples[path] = s;   // 失敗也記下 nullptr，避免每次都重試
    return s;
}

void ResourceManager::clear() {
    for (auto& pair : bitmaps) al_destroy_bitmap(pair.second);
    for (auto& pair : fonts) al_destroy_font(pair.second);
    for (auto& pair : samples) {
        if (pair.second) al_destroy_sample(pair.second);
    }
    bitmaps.clear();
    fonts.clear();
    samples.clear();
}
