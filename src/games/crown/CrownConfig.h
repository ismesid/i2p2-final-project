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
};
