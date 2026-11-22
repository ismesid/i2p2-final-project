#include "core/AudioManager.h"

#include "core/ResourceManager.h"

#include <algorithm>
#include <cstdio>

AudioManager::AudioManager(ResourceManager& resources) : resources(resources) {}

AudioManager::~AudioManager() { stopBgm(); }

void AudioManager::setAvailable(bool value) { available = value; }

void AudioManager::playBgm(const std::string& path) {
    if (!available) return;
    if (bgmStream && currentBgm == path) return;   // 同一首不重播
    stopBgm();

    bgmStream = al_load_audio_stream(path.c_str(), 4, 2048);
    // MSYS2 的 Allegro 不支援 mp3：找不到時改試同名的 .ogg
    if (!bgmStream && path.size() > 4 && path.substr(path.size() - 4) == ".mp3") {
        std::string ogg = path.substr(0, path.size() - 4) + ".ogg";
        bgmStream = al_load_audio_stream(ogg.c_str(), 4, 2048);
    }
    if (!bgmStream) {
        std::fprintf(stderr, "[AudioManager] 無法播放 BGM：%s\n", path.c_str());
        return;
    }
    currentBgm = path;
    al_set_audio_stream_playmode(bgmStream, ALLEGRO_PLAYMODE_LOOP);
    al_attach_audio_stream_to_mixer(bgmStream, al_get_default_mixer());
    applyBgmGain();
}

void AudioManager::stopBgm() {
    if (bgmStream) {
        al_destroy_audio_stream(bgmStream);
        bgmStream = nullptr;
    }
    currentBgm.clear();
}

void AudioManager::playSfx(const std::string& path, double gainScale) {
    if (!available || muted) return;
    ALLEGRO_SAMPLE* s = resources.sample(path);
    if (!s) return;
    al_play_sample(s, static_cast<float>(sfxVol * gainScale), 0.0f, 1.0f, ALLEGRO_PLAYMODE_ONCE, nullptr);
}

void AudioManager::setBgmVolume(double volume) {
    bgmVol = std::clamp(volume, 0.0, 1.0);
    applyBgmGain();
}

void AudioManager::setSfxVolume(double volume) { sfxVol = std::clamp(volume, 0.0, 1.0); }

double AudioManager::bgmVolume() const { return bgmVol; }
double AudioManager::sfxVolume() const { return sfxVol; }

void AudioManager::setMuted(bool value) {
    muted = value;
    applyBgmGain();
}

void AudioManager::applyBgmGain() {
    if (bgmStream) al_set_audio_stream_gain(bgmStream, muted ? 0.0f : static_cast<float>(bgmVol));
}
