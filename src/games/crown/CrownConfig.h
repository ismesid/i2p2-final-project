#pragma once

struct CrownConfig {
    static constexpr const char* MAP_FILE = "assets/data/crown_rooftop.txt";
    static constexpr const char* ROOF_IMAGE = "images/maps/rooftop/rooftop_full.png";
    static constexpr const char* GRASS_IMAGE = "images/maps/campus/background.png";

    static constexpr int MAP_IMAGE_WIDTH = 2048;
    static constexpr int MAP_IMAGE_HEIGHT = 1152;
    static constexpr double MAP_SCALE = 2.0;
    static constexpr double CAMERA_ZOOM = 1.0;
    static constexpr double MIN_DEBUG_ZOOM = 0.1;
    static constexpr double MAX_DEBUG_ZOOM = 4.0;

    static constexpr int UNSTUCK_STEP = 8;
    static constexpr int UNSTUCK_DISTANCE = 400;
};
