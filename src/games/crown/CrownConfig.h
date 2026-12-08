#pragma once

struct CrownConfig {
    // 校園配置（底圖、地標、出生點）與屋頂碰撞（屋頂原圖座標）分成兩個檔案
    static constexpr const char* CAMPUS_FILE = "assets/data/crown_campus.txt";
    static constexpr const char* ROOF_FILE = "assets/data/crown_rooftop.txt";
    static constexpr const char* SHELL_IMAGE = "assets/images/objects/snail_shell.png";

    static constexpr double CAMERA_ZOOM = 1.0;
    // 舊版鏡頭對準角色圖片中心，約在腳底上方 43.5 px
    static constexpr double CAMERA_TARGET_LIFT = 43.5;
    static constexpr double MIN_DEBUG_ZOOM = 0.1;
    static constexpr double MAX_DEBUG_ZOOM = 4.0;

    static constexpr int UNSTUCK_STEP = 8;
    static constexpr int UNSTUCK_DISTANCE = 400;
};
