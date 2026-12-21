#pragma once

#include "entities/CharacterInfo.h"

// 蝸牛殼保衛戰（對打）的所有數值，對應 docs/design/fighting.md。
// 試玩後要調手感，只需要改這個檔案（走 tune/ 輕量流程）。

// 一個招式的資料：時間單位是秒、速度是 px/s
struct AttackData {
    double startup;     // 前搖：按下到判定出現
    double active;      // 判定持續時間（這段時間碰到對手才算打中）
    double recovery;    // 後搖：判定消失後還不能動的時間
    int damage;
    double knockback;   // 擊退初速（px/s），方向＝攻擊者面向＋往上 30°
    double hitstun;     // 對手的受擊硬直
    double hitstop;     // 命中停頓（兩個角色都凍結）
    double reachW;      // 判定框：從身體前緣往前延伸的寬度
    double reachH;      // 判定框高度（以胸口為中心）
    int energyOnHit;    // 打中（沒被格擋）時攻擊者得到的能量
    double guardStun;   // 被格擋時，防守方的格擋硬直
    bool shakeOnHit = false;   // 命中時畫面震動（重攻擊、衝刺）
};

// 招式型態：近戰（判定框在身前）、射擊（判定階段生成飛行道具）、拉人（命中後把對手拉到身前）
enum class AttackKind { Melee, Shoot, Pull };

// 飛行道具長什麼樣子（只影響畫法；計畫 007 換成圖片）
enum class ProjectileType { Pen, HeavyArrow, Book };

// 一個招式＝數值＋型態；射擊型才會用到 projectileSpeed / projectileType
// 射擊型的 reachW / reachH ＝ 飛行道具的大小
struct Move {
    const AttackData* data;
    AttackKind kind;
    double projectileSpeed;
    ProjectileType projectileType;
};

// 一個角色的招式表：輕攻擊、重攻擊、技能冷卻
struct MoveSet {
    Move light;
    Move heavy;
    double skillCooldown;
};

namespace FightingConfig {

// ── 回合（§1）──
constexpr int MAX_HP = 100;
constexpr int ROUNDS_TO_WIN = 2;          // 三戰兩勝
constexpr int MAX_ROUNDS = 5;             // 平手太多時的上限
constexpr double ROUND_TIME = 99.0;
constexpr double OVERTIME_TIME = 30.0;
constexpr double INTRO_TIME = 2.0;        // 「Round N → Fight!」期間不能操作
constexpr double ROUND_OVER_TIME = 1.5;   // 顯示勝者的時間

// ── 移動（§2）──
constexpr double BODY_W = 50;             // 受擊框（四角色共用，公平）
constexpr double BODY_H = 90;
constexpr double SPRITE_HEIGHT = 95;      // 角色圖片畫出來的高度（各角色依原圖高度縮放）
constexpr double SKILL_ANIM_TIME = 0.3;   // 技能動畫最短時間
constexpr double WALK_SPEED = 300;
constexpr double LIGHT_ATTACK_MOVE_FACTOR = 0.6;   // 輕攻擊時可邊走，速度 ×0.6（試玩回饋 2026-12-16）
constexpr double JUMP_SPEED = 850;        // 一段跳約 180 px（F1 試玩：原 750 太矮）
constexpr double GRAVITY_UP = 2000;       // 上升時的重力
constexpr double GRAVITY_FALL = 3000;     // 下落時的重力（×1.5，跳起來不飄）
constexpr double MAX_FALL_SPEED = 1200;
constexpr int AIR_JUMPS = 1;              // 二段跳次數
constexpr double JUMP_CUT = 0.5;          // 上升中放開跳躍鍵 → 速度 ×0.5（可變跳躍高度）
constexpr double COYOTE_TIME = 0.1;       // 走出平台後仍可地面跳的時間
constexpr double JUMP_BUFFER = 0.1;       // 落地前先按跳的緩衝
constexpr double DROP_THROUGH_TIME = 0.25; // 下穿平台時忽略該平台的時間

// 擊退後水平速度的減速度（受擊硬直期間）
constexpr double GROUND_FRICTION = 1200;   // F2 自測：2000 時重攻擊只退約 65 px，打擊感太弱
constexpr double AIR_FRICTION = 600;
constexpr double KNOCKBACK_ANGLE_DEG = 30;

// ── 招式（§3）──
constexpr double ATTACK_BUFFER = 0.1;     // 不能動時按的攻擊鍵保留時間
constexpr double HIT_FLASH_TIME = 0.1;    // 受擊閃白

// inline：每個 .cpp 共用同一份資料（角色與飛行道具存的是指向這些全域資料的指標／參考）
//                                            前搖  判定  後搖  傷害 擊退  硬直  停頓  寬   高  能量 格擋硬直
inline constexpr AttackData LIGHT_ATTACK = {0.08, 0.10, 0.15, 5, 150, 0.20, 0.05, 45, 30, 20, 0.10};

// ── 角色專屬招式（計畫 006，fighting.md §3）──
// Student 重攻擊：橫揮原文書，判定比較寬
inline constexpr AttackData STUDENT_HEAVY = {0.20, 0.15, 0.35, 12, 450, 0.40, 0.12, 220, 70, 0, 0.15, true};
// Roachy 輕攻擊：前腳快速連拍（前搖短、傷害低）
inline constexpr AttackData ROACHY_LIGHT = {0.06, 0.10, 0.15, 4, 150, 0.20, 0.05, 45, 30, 20, 0.10};
// Roachy 重攻擊：拉人，判定寬 220
inline constexpr AttackData ROACHY_PULL = {0.20, 0.15, 0.35, 12, 420, 0.40, 0.12, 220, 30, 0, 0.15, true};
// Bob 輕攻擊：射筆（判定階段只有一瞬間，用來生成筆；筆的大小 28×6）。飛行道具命中 +10 能量
inline constexpr AttackData BOB_PEN = {0.08, 0.05, 0.20, 3, 100, 0.20, 0.05, 28, 6, 10, 0.10};
// Bob 重攻擊：拉弓 0.20 s 後射重筆箭（大小 44×10）
inline constexpr AttackData BOB_ARROW = {0.20, 0.05, 0.35, 12, 480, 0.40, 0.12, 44, 10, 0, 0.15, true};
// Mystery 重攻擊：蓄力重拳（前搖較長、傷害較高）
inline constexpr AttackData MYSTERY_HEAVY = {0.28, 0.15, 0.35, 14, 500, 0.40, 0.12, 220, 70, 0, 0.15, true};

// ── 技能（§4）──
// Student 技能：丟原文書（大小 30×24）；技能命中 +10 能量
inline constexpr AttackData BOOK_THROW = {0, 0, 0, 15, 300, 0.30, 0.08, 30, 24, 10, 0.15};
// Mystery 技能：衝刺攻擊，判定框在身體前緣 30×60
inline constexpr AttackData DASH_STRIKE = {0, 0.25, 0, 15, 500, 0.40, 0.10, 30, 60, 10, 0.15, true};

constexpr double PEN_SPEED = 900;
constexpr double ARROW_SPEED = 1100;
constexpr double BOOK_SPEED = 700;
// 飛行道具射程上限（試玩回饋 2026-12-16：飛整個畫面太難躲）：飛超過這個距離就消失
constexpr double PEN_RANGE = 450;     // Bob 筆：約 3 個身位
constexpr double ARROW_RANGE = 650;   // Bob 重筆箭（大招）：遠一點，但不是全場
constexpr double BOOK_RANGE = 500;    // Student 丟書
constexpr int PEN_LIMIT = 1;              // Bob 的筆：場上同時最多 1 支

constexpr double FLUTTER_SPEED = 450;     // Roachy 拍翅：往上 450 px/s
constexpr double FLUTTER_TIME = 0.6;
constexpr double FLUTTER_STEER = 150;     // 拍翅中可以左右微調的速度
constexpr double BACKSTEP_DIST = 200;     // Bob 閃步
constexpr double BACKSTEP_TIME = 0.15;
constexpr double DASH_SPEED = 1200;       // Mystery 衝刺：1200 × 0.25 = 300 px
constexpr double DASH_TIME = 0.25;

// 每個角色的招式表（技能本身是 Skill 子類別，由 FightingGame 依角色建立）
inline MoveSet moveSetFor(CharacterId id) {
    const Move lightMelee = {&LIGHT_ATTACK, AttackKind::Melee, 0, ProjectileType::Pen};
    switch (id) {
    case CharacterId::Student:
        return {lightMelee, {&STUDENT_HEAVY, AttackKind::Melee, 0, ProjectileType::Pen}, 4.0};
    case CharacterId::Roachy:
        return {{&ROACHY_LIGHT, AttackKind::Melee, 0, ProjectileType::Pen},
                {&ROACHY_PULL, AttackKind::Pull, 0, ProjectileType::Pen}, 5.0};
    case CharacterId::Bob:
        return {{&BOB_PEN, AttackKind::Shoot, PEN_SPEED, ProjectileType::Pen},
                {&BOB_ARROW, AttackKind::Shoot, ARROW_SPEED, ProjectileType::HeavyArrow}, 3.0};
    case CharacterId::Mystery:
    default:
        return {lightMelee, {&MYSTERY_HEAVY, AttackKind::Melee, 0, ProjectileType::Pen}, 6.0};
    }
}

// ── 世界與鏡頭（計畫 013 M6，§5）──
// 遊戲世界（平台、角色、飛行道具、特效的座標）是 1506×847，畫到 1280×720 的螢幕上時整個縮小 0.85 倍，
// 所以角色看起來比較小、場地比較大；所有判定與跳躍數值都是世界單位，手感不變。
// 背景圖和 HUD 不屬於世界，照舊用螢幕座標（1280×720）。
// 世界大小用整數；縮放倍率由它算出來（要用 1280.0，否則兩個整數相除會變成 0）
constexpr int WORLD_W = 1506;
constexpr int WORLD_H = 847;
constexpr double WORLD_VIEW_SCALE = 1280.0 / WORLD_W;   // 1280 = Game::SCREEN_W；≈ 0.85，WORLD_H × 倍率 ≈ 720
constexpr double MAP_ART_SCALE = 2.0;   // 地圖平台／裝飾圖：1 個美術像素 = 2 個世界像素（整數倍放大，最近鄰）

// ── 宿舍頂樓（§5）──
constexpr double GONDOLA_SPEED = 100;     // 吊籃左右移動速度
// ── 成功湖畔（§5）──
constexpr double BOAT_SPEED = 25;         // 小船上下浮動速度（px/s）

// ── 能量與重攻擊（§3）──
constexpr int HEAVY_COST = 100;           // 能量集滿才能用，發動時歸零
constexpr double HEAVY_COOLDOWN = 6.0;
constexpr int ENERGY_WHEN_HIT = 10;       // 被打中（沒格擋）
constexpr int ENERGY_WHEN_BLOCK = 5;      // 格擋擋下

// ── 格擋（§3）──
constexpr double GUARD_DAMAGE_RATIO = 0.2;  // 正面格擋只受 20% 傷害（至少 1）
constexpr double GUARD_PUSHBACK = 25;       // 攻擊被擋下時，攻擊方被往後推開的距離（試玩：60 太遠，約半個身位）
constexpr double GUARD_PUSHBACK_TIME = 0.1; // 推開用 0.1 秒滑過去，不是瞬移
constexpr double GUARD_HITSTOP = 0.05;      // 格擋成功也有一點停頓

// 格擋錨點：防守部位（書、交叉前腳、筆、舉起的手）相對腳底中心的位置（朝右；朝左時 x 取負）
// 給格擋高光與擋下特效定位（計畫 011，由格擋影格的像素位置量出來）
struct GuardAnchor {
    double dx;
    double dy;
};
inline GuardAnchor guardAnchorFor(CharacterId id) {
    switch (id) {
    case CharacterId::Student: return {26, -36};
    case CharacterId::Roachy: return {13, -38};
    case CharacterId::Bob: return {19, -39};
    case CharacterId::Mystery:
    default: return {16, -70};
    }
}
constexpr double GUARD_GLINT_PERIOD = 0.4;   // 按住格擋時，高光每 0.4 秒閃一下
constexpr double BLOCK_RECOIL_TIME = 0.1;    // 擋下時防守方畫面往後縮（只是繪製偏移）
constexpr double BLOCK_RECOIL_PX = 3;

// ── 大招演出（計畫 011）：凍結全場 → ①戰場內起手 → ②滿版插畫 → 恢復；試玩後再調 ──
constexpr double ULT_WINDUP_STUDENT = 0.40;
constexpr double ULT_WINDUP_ROACHY = 0.35;
constexpr double ULT_WINDUP_BOB = 0.45;
constexpr double ULT_WINDUP_MYSTERY = 0.50;
constexpr double ULT_SCENE_STUDENT = 0.70;
constexpr double ULT_SCENE_ROACHY = 0.65;
constexpr double ULT_SCENE_BOB = 0.75;
constexpr double ULT_SCENE_MYSTERY = 0.70;
// 試玩回饋「太快看不清楚」（2026-12-16）：
// 起手段整段放慢 2 倍（鏡頭拉近看小人物表演）；滿版段在標題打完後定格 0.9 秒讓插畫看清楚
// 第二次回饋「還是太快」：起手 2→3 倍、滿版段整段放慢 1.5 倍、定格 0.9→1.2 秒
constexpr double ULT_WINDUP_SLOW = 3.0;
constexpr double ULT_SCENE_SLOW = 1.5;
constexpr double ULT_SCENE_HOLD = 1.2;
constexpr double ULT_WINDUP_ZOOM = 2.2;   // 起手時鏡頭放大倍率

// ── 打擊感（§9）──
constexpr double SHAKE_TIME = 0.15;       // 畫面震動（重攻擊命中、KO）
constexpr double SHAKE_AMOUNT = 6;
constexpr double KO_SLOWMO_TIME = 0.5;    // KO 後慢動作的真實秒數
constexpr double KO_SLOWMO_SCALE = 0.3;   // 慢動作倍速

// ── HUD（§6）──
constexpr double HP_GHOST_DELAY = 0.4;    // HP 延遲紅條開始減少前的等待
constexpr double HP_GHOST_SPEED = 60;     // 殘影每秒減少的 HP

}  // namespace FightingConfig
