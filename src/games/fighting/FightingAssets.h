#pragma once

// 對打專用的素材路徑（只有對打用到，所以不放進共用的 core/AssetPaths.h）
// 來源與授權登記在 assets/CREDITS.md
namespace FightingAssets {

// ── 音樂與音效 ──
inline constexpr const char* BGM = "assets/audio/bgm/fighting.ogg";
inline constexpr const char* SFX_HIT_LIGHT = "assets/audio/sfx/fight_hit_light.wav";
inline constexpr const char* SFX_HIT_HEAVY = "assets/audio/sfx/fight_hit_heavy.wav";
inline constexpr const char* SFX_ULTIMATE_OH = "assets/audio/sfx/fight_ultimate_oh.wav";   // 大招發動的「哦～」（CC0）
inline constexpr const char* SFX_GUARD = "assets/audio/sfx/fight_guard.wav";
inline constexpr const char* SFX_KO = "assets/audio/sfx/fight_ko.wav";
inline constexpr const char* SFX_WHOOSH = "assets/audio/sfx/fight_whoosh.wav";   // 出拳揮動（打中時和命中聲疊在一起）、丟書、射筆
inline constexpr const char* SFX_JUMP = "assets/audio/sfx/fight_jump.wav";
inline constexpr const char* SFX_ROUND = "assets/audio/sfx/fight_round.wav";     // 「Round N」
inline constexpr const char* SFX_GO = "assets/audio/sfx/fight_go.wav";           // 「Fight!」

// ── 地圖（背景：GPT 生成，風格參考封面圖；圖塊：本組自製）──
inline constexpr const char* BG_LAKESIDE = "assets/images/maps/fighting/lakeside_bg.png";
inline constexpr const char* BG_ROOFTOP = "assets/images/maps/fighting/rooftop_bg.png";
inline constexpr const char* TILE_GROUND = "assets/images/maps/fighting/tile_ground.png";
inline constexpr const char* TILE_GROUND_EDGE = "assets/images/maps/fighting/tile_ground_edge.png";
inline constexpr const char* TILE_PLANK = "assets/images/maps/fighting/tile_plank.png";
inline constexpr const char* TILE_ROOF = "assets/images/maps/fighting/tile_roof.png";
inline constexpr const char* TILE_ROOF_TOP = "assets/images/maps/fighting/tile_roof_top.png";   // 女兒牆（只畫在最上面）
inline constexpr const char* TILE_GONDOLA = "assets/images/maps/fighting/tile_gondola.png";

// ── 地圖平台與裝飾（GPT 生成後處理成像素格；計畫 013 M6）：缺檔時該平台退回上面的舊圖塊畫法 ──
// 1 個美術像素 = FightingConfig::MAP_ART_SCALE 個世界像素
// 宿舍頂樓
inline constexpr const char* ROOF_LEFT = "assets/images/maps/fighting/roof_left.png";     // 左棟樓頂＋樓身
inline constexpr const char* ROOF_RIGHT = "assets/images/maps/fighting/roof_right.png";   // 右棟（左棟的鏡像）
inline constexpr const char* GONDOLA = "assets/images/maps/fighting/gondola.png";
inline constexpr const char* ROOF_WATER_TANK = "assets/images/maps/fighting/roof_water_tank.png";
inline constexpr const char* ROOF_LAUNDRY = "assets/images/maps/fighting/roof_laundry.png";
inline constexpr const char* ROOF_AC_RACK = "assets/images/maps/fighting/roof_ac_rack.png";
inline constexpr const char* ROOF_ANTENNA_DECK = "assets/images/maps/fighting/roof_antenna_deck.png";
inline constexpr const char* DECO_AC_UNIT = "assets/images/maps/fighting/deco_ac_unit.png";
inline constexpr const char* DECO_RAILING = "assets/images/maps/fighting/deco_railing.png";
// 成功湖畔
inline constexpr const char* LAKE_GROUND = "assets/images/maps/fighting/lake_ground.png";
inline constexpr const char* LAKE_PAVILION = "assets/images/maps/fighting/lake_pavilion.png";
inline constexpr const char* LAKE_DOCK = "assets/images/maps/fighting/lake_dock.png";
inline constexpr const char* LAKE_BOAT = "assets/images/maps/fighting/lake_boat.png";
inline constexpr const char* LAKE_WILLOW = "assets/images/maps/fighting/lake_willow.png";
inline constexpr const char* DECO_REED = "assets/images/maps/fighting/deco_reed.png";
inline constexpr const char* DECO_LAMP = "assets/images/maps/fighting/deco_lamp.png";
inline constexpr const char* DECO_ROCK = "assets/images/maps/fighting/deco_rock.png";

// ── 特效（本組自製）：檔名＝前綴＋編號＋.png ──
inline constexpr const char* SPARK_HIT = "assets/images/effects/fighting/hit_spark_";

// ── 大招插畫（GPT 生成，以原作者角色圖為身分參考、對打背景為品質參考；計畫 011）──
// 角色專屬攻擊範圍特效（計畫 011）：fx_<角色>_light_0/1、_heavy_0/1、_warn；Bob 瞄準線 fx_bob_aim_0/1/2
inline constexpr const char* FX_PREFIX = "assets/images/effects/fighting/fx_";
inline constexpr const char* FX_BOB_AIM = "assets/images/effects/fighting/fx_bob_aim_";
inline constexpr const char* ULT_STUDENT = "assets/images/effects/fighting/ultimate_student.png";
inline constexpr const char* ULT_ROACHY = "assets/images/effects/fighting/ultimate_roachy.png";
inline constexpr const char* ULT_BOB = "assets/images/effects/fighting/ultimate_bob.png";
inline constexpr const char* ULT_MYSTERY = "assets/images/effects/fighting/ultimate_mystery.png";

// ── 像素風 HUD（GPT 生成；計畫 013 M4）：任何一張缺檔就整組退回程式畫法 ──
inline constexpr const char* HUD_HP_FRAME = "assets/images/ui/fighting/hp_frame.png";       // 左端含頭像圓框
inline constexpr const char* HUD_HP_FILL = "assets/images/ui/fighting/hp_fill.png";
inline constexpr const char* HUD_HP_LAG = "assets/images/ui/fighting/hp_lag.png";           // 延遲紅條
inline constexpr const char* HUD_ENERGY_FRAME = "assets/images/ui/fighting/energy_frame.png";
inline constexpr const char* HUD_ENERGY_FILL = "assets/images/ui/fighting/energy_fill.png";
inline constexpr const char* HUD_ENERGY_FULL = "assets/images/ui/fighting/energy_full.png";  // 集滿時的閃光版
inline constexpr const char* HUD_TIMER_FRAME = "assets/images/ui/fighting/timer_frame.png";
inline constexpr const char* HUD_NAMEPLATE = "assets/images/ui/fighting/nameplate.png";
// 技能格圖示：前綴＋角色＋_heavy.png／_skill.png
inline constexpr const char* HUD_ICON_PREFIX = "assets/images/ui/icons/fight_";
// 回合點：直接用搶蝸牛殼的殼縮小
inline constexpr const char* HUD_ROUND_SHELL = "assets/images/objects/snail_shell.png";

}  // namespace FightingAssets
