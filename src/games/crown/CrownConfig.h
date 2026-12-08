#pragma once

// 搶蝸牛殼的所有數值集中在這裡，調平衡只要改這個檔案。
// 蝸牛殼與勝負的數值來源見計畫 002 §3.6（舊作 Crown.ts、GameManager.ts、PlayerController.ts）。
struct CrownConfig {
    // 校園配置（底圖、地標、出生點）與屋頂碰撞（屋頂原圖座標）分成兩個檔案
    static constexpr const char* CAMPUS_FILE = "assets/data/crown_campus.txt";
    static constexpr const char* ROOF_FILE = "assets/data/crown_rooftop.txt";
    static constexpr const char* SHELL_IMAGE = "assets/images/objects/snail_shell.png";

    // 資料檔讀不到時的預設值（與 crown_campus.txt 相同），至少讓角色能走動
    static constexpr double DEFAULT_WORLD_W = 4096;
    static constexpr double DEFAULT_WORLD_H = 2297;
    static constexpr double DEFAULT_P1_X = 1728;
    static constexpr double DEFAULT_P2_X = 2368;
    static constexpr double DEFAULT_SPAWN_Y = 1192;
    static constexpr double DEFAULT_SHELL_X = 2048;
    static constexpr double DEFAULT_SHELL_Y = 1148.5;

    static constexpr double CAMERA_ZOOM = 1.0;
    // 舊版鏡頭對準角色圖片中心，約在腳底上方 43.5 px
    static constexpr double CAMERA_TARGET_LIFT = 43.5;
    static constexpr double MIN_DEBUG_ZOOM = 0.1;
    static constexpr double MAX_DEBUG_ZOOM = 4.0;

    static constexpr int UNSTUCK_STEP = 8;
    static constexpr int UNSTUCK_DISTANCE = 400;

    // ---- 蝸牛殼與勝負（M3）----
    static constexpr double WIN_HOLD_SECONDS = 30;     // 持有累積 30 秒獲勝
    static constexpr double PICKUP_RANGE = 60;         // 玩家腳底到地上殼中心的距離
    static constexpr double STEAL_RANGE = 80;          // 兩名玩家腳底中心的距離
    static constexpr double STEAL_STUN_SECONDS = 3;    // 被搶的人暈眩秒數
    static constexpr double STEAL_COOLDOWN = 3.5;      // 搶奪後多久內不能再被搶
    static constexpr double HOLDER_SPEED = 0.85;       // 持殼時速度倍率
    static constexpr double SHELL_HEAD_W = 48;         // 頭上的殼畫多大（原圖 62×50 等比縮小）
    static constexpr double SHELL_HEAD_H = 39;
    static constexpr double SHELL_HEAD_GAP = 2;        // 殼和頭頂的間隔

    // ---- 開場倒數與勝利橫幅 ----
    static constexpr double COUNTDOWN_SECONDS = 3;     // 「3、2、1」
    static constexpr double GO_TEXT_SECONDS = 0.7;     // 「開始！」顯示多久（此時已經可以移動）
    static constexpr double WIN_BANNER_SECONDS = 2;    // 勝利橫幅停留多久才進結算

    // ---- 技能（M4，舊作 SkillConfig.ts；細節見計畫 002 §3.7）----
    static constexpr double ULT_COOLDOWN = 10;         // 四個大招共用的冷卻秒數
    static constexpr double ULT_POSE_SECONDS = 1;      // 發動大招後顯示大招姿勢多久

    // 共通加速（F／,）
    static constexpr const char* BOOST_ICON = "assets/images/ui/icons/effect_speed_up.png";
    static constexpr double BOOST_MULTIPLIER = 1.5;
    static constexpr double BOOST_SECONDS = 1;
    static constexpr double BOOST_COOLDOWN = 6;

    // Student 木牆
    static constexpr const char* WALL_ICON = "assets/images/ui/icons/skill_student_wall.png";
    static constexpr const char* WOOD_WALL_IMAGE = "assets/images/objects/wooden_wall.png";
    static constexpr double WALL_DISTANCE = 150;       // 牆中心放在腳底往面向方向 150 px
    static constexpr double WALL_W = 300;              // 碰撞框 300×60（圖片 300×85 的下面 60 px）
    static constexpr double WALL_H = 60;
    static constexpr double WALL_SECONDS = 5;          // 牆存在多久
    static constexpr double WALL_STUN_SECONDS = 1.5;   // 對手撞到（或牆放在他身上）暈眩多久
    static constexpr double WALL_TOUCH_MARGIN = 2;     // 對手腳底框往外擴 2 px 碰到牆就算「撞到」

    // Roachy 範圍吸人
    static constexpr const char* ROACH_ICON = "assets/images/ui/icons/skill_roachy_pull.png";
    static constexpr double ROACH_RADIUS = 250;
    static constexpr double ROACH_CHARGE_SECONDS = 1;
    static constexpr double ROACH_CHARGE_SPEEDUP = 1.5;      // 蓄力時自己加速
    static constexpr double ROACH_STUN_SECONDS = 2;          // 對手沒持殼：只被暈眩
    static constexpr double ROACH_PULL_SPEED = 1200;         // 對手持殼：以 1200 px/s 吸過來
    static constexpr double ROACH_GRAB_RANGE = 80;           // 吸到 80 px 內就直接搶殼
    static constexpr double ROACH_PULL_STUCK_SECONDS = 0.3;  // 被牆擋住這麼久仍沒吸到 → 放棄

    // Bob 隱形瞬移
    static constexpr const char* BOB_ICON = "assets/images/ui/icons/skill_bob_invisible.png";
    static constexpr double BOB_SKILL_SECONDS = 5;
    static constexpr double BOB_BLINK_SECONDS = 0.5;     // 隱形／現形每 0.5 秒交替
    static constexpr double BOB_SELF_ALPHA = 0.5;        // 隱形時自己這側看到的不透明度
    static constexpr double BOB_TELEPORT_DISTANCE = 120;
    static constexpr double BOB_TELEPORT_SHRINK = 10;    // 目標點被擋就每次縮短 10 px
    static constexpr int BOB_MAX_TELEPORTS = 2;

    // Mystery 衝刺回溯
    static constexpr const char* DASH_ICON = "assets/images/ui/icons/skill_mystery_dash.png";
    static constexpr double DASH_DISTANCE = 300;
    static constexpr double DASH_SECONDS = 0.5;
    static constexpr double DASH_CHECK_STEP = 8;         // 衝刺每 8 px 檢查一次牆
    static constexpr double DASH_MARK_SECONDS = 5;       // 原點標記保留多久
    static constexpr double DASH_RETURN_SPEED = 1500;
    static constexpr double DASH_RETURN_SLOW_ZONE = 50;  // 最後 50 px 減速
    static constexpr double DASH_ARRIVE_DISTANCE = 10;   // 距離原點 10 px 內就算到達
};
