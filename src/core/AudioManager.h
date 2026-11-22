#pragma once

#include <allegro5/allegro_audio.h>

#include <string>

class ResourceManager;

// 音樂與音效：BGM 用串流播放（不用整首解碼進記憶體），音效用 sample
class AudioManager {
public:
    explicit AudioManager(ResourceManager& resources);
    ~AudioManager();

    // 音效裝置是否可用（由 Game 初始化後告知；不可用時全部靜音，不當機）
    void setAvailable(bool available);

    void playBgm(const std::string& path);   // 同一首正在播就不重播
    void stopBgm();
    void playSfx(const std::string& path, double gainScale = 1.0);

    // 音量 0~1（給暫停選單與組員 B 的設定畫面讀寫）
    void setBgmVolume(double volume);
    void setSfxVolume(double volume);
    double bgmVolume() const;
    double sfxVolume() const;

    // 截圖模式用：完全靜音，但不改變音量設定值
    void setMuted(bool muted);

private:
    void applyBgmGain();

    ResourceManager& resources;
    ALLEGRO_AUDIO_STREAM* bgmStream = nullptr;
    std::string currentBgm;
    double bgmVol = 0.6;
    double sfxVol = 0.8;
    bool muted = false;
    bool available = false;
};
