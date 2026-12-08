#pragma once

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
constexpr double BODY_W = 50;             // 色塊角色大小
constexpr double BODY_H = 80;
constexpr double WALK_SPEED = 300;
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
constexpr double GROUND_FRICTION = 2000;
constexpr double AIR_FRICTION = 600;
constexpr double KNOCKBACK_ANGLE_DEG = 30;

// ── 招式（§3）──
constexpr double ATTACK_BUFFER = 0.1;     // 不能動時按的攻擊鍵保留時間
constexpr double HIT_FLASH_TIME = 0.1;    // 受擊閃白

//                                     前搖  判定  後搖  傷害 擊退  硬直  停頓  寬   高
constexpr AttackData LIGHT_ATTACK = {0.08, 0.10, 0.15, 5, 150, 0.20, 0.05, 45, 30};

// ── HUD（§6）──
constexpr double HP_GHOST_DELAY = 0.4;    // HP 白色殘影開始減少前的等待
constexpr double HP_GHOST_SPEED = 60;     // 殘影每秒減少的 HP

}  // namespace FightingConfig
