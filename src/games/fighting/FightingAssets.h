#pragma once

// 對打專用的素材路徑（只有對打用到，所以不放進共用的 core/AssetPaths.h）
// 來源與授權登記在 assets/CREDITS.md
namespace FightingAssets {

// ── 音樂與音效 ──
inline constexpr const char* BGM = "assets/audio/bgm/fighting.ogg";
inline constexpr const char* SFX_HIT_LIGHT = "assets/audio/sfx/fight_hit_light.wav";
inline constexpr const char* SFX_HIT_HEAVY = "assets/audio/sfx/fight_hit_heavy.wav";
inline constexpr const char* SFX_GUARD = "assets/audio/sfx/fight_guard.wav";
inline constexpr const char* SFX_KO = "assets/audio/sfx/fight_ko.wav";
inline constexpr const char* SFX_WHOOSH = "assets/audio/sfx/fight_whoosh.wav";   // 出拳揮空、丟書、射筆
inline constexpr const char* SFX_JUMP = "assets/audio/sfx/fight_jump.wav";
inline constexpr const char* SFX_ROUND = "assets/audio/sfx/fight_round.wav";     // 「Round N」
inline constexpr const char* SFX_GO = "assets/audio/sfx/fight_go.wav";           // 「Fight!」

}  // namespace FightingAssets
