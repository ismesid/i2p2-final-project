#pragma once

struct DandoriConfig {
    static constexpr double WORLD_W = 2400;
    static constexpr double WORLD_H = 1800;
    static constexpr double CAPTAIN_SPEED = 240;
    static constexpr double CAPTAIN_RADIUS = 24;

    static constexpr double P1_SPAWN_X = 400;
    static constexpr double P1_SPAWN_Y = 400;
    static constexpr double P2_SPAWN_X = 2000;
    static constexpr double P2_SPAWN_Y = 1400;

    static constexpr double P1_BASE_X = 220;
    static constexpr double P1_BASE_Y = 220;
    static constexpr double P2_BASE_X = 2180;
    static constexpr double P2_BASE_Y = 1580;
    static constexpr double BASE_RADIUS = 80;

    static constexpr double CAMERA_ZOOM = 1.0;

    static constexpr double WORKER_BACK_DISTANCE = 82;
    static constexpr int WORKER_MIN_COLUMNS = 3;
    static constexpr double WORKER_RADIUS = 9;
    static constexpr double WORKER_SPACING_X = 30;
    static constexpr double WORKER_SPACING_Y = 28;
    static constexpr int DEFAULT_WORKERS_PER_TEAM = 80;

    static constexpr double ITEM_LOCK_RADIUS = 180;
    static constexpr double APPROACH_SPEED = 360;
    static constexpr double RETURN_SPEED = 432;

    static constexpr double TEMP_ERASER_X = 900;
    static constexpr double TEMP_ERASER_Y = 900;
    static constexpr double TEMP_NOODLES_X = 720;
    static constexpr double TEMP_NOODLES_Y = 1200;
    static constexpr double TEMP_TEXTBOOK_X = 1680;
    static constexpr double TEMP_TEXTBOOK_Y = 600;
};
