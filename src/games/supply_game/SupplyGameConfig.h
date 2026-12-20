#pragma once

#include <array>
#include <cstddef>

struct SupplyGameConfig {
    static constexpr double WORLD_W = 2880;
    static constexpr double WORLD_H = 2160;
    static constexpr double CAPTAIN_SPEED = 216.0;
    static constexpr double CAPTAIN_RADIUS = 24;

    static constexpr double P1_SPAWN_X = 400;
    static constexpr double P1_SPAWN_Y = 400;
    static constexpr double P2_SPAWN_X = WORLD_W - P1_SPAWN_X;
    static constexpr double P2_SPAWN_Y = WORLD_H - P1_SPAWN_Y;

    static constexpr double P1_BASE_X = 220;
    static constexpr double P1_BASE_Y = 220;
    static constexpr double P2_BASE_X = WORLD_W - P1_BASE_X;
    static constexpr double P2_BASE_Y = WORLD_H - P1_BASE_Y;
    static constexpr double BASE_SCORE_RADIUS = 80;
    static constexpr double SCORE_RADIUS_ROUNDING_TOLERANCE = 1e-9;
    static constexpr double BASE_PICKUP_RADIUS = 100;

    static constexpr double FIRST_REFRESH_TIME = 60;
    static constexpr double SECOND_REFRESH_TIME = 120;
    static constexpr double MATCH_END_TIME = 180;
    static constexpr int COUNTDOWN_WARNING_SECONDS = 10;

    static constexpr double BASE_CARRY_SPEED = 88.0;
    static constexpr double BASE_MAX_CARRY_SPEED = 176.0;
    static constexpr double CARRY_CONTEST_EXPONENT = 0.9;

    static constexpr double CAMERA_ZOOM = 1.0;
    static constexpr float CAPTAIN_ART_HEIGHT = 169.0f;
    static constexpr float ITEM_ART_SCALE = 1.2f;

    static constexpr double ITEM_LOCK_RADIUS = 180;
    static constexpr int STARTING_WORKERS = 10;
    static constexpr double SPAWN_TARGET_SPACING = 550;
    static constexpr double SPAWN_MIN_SPACING = 400;
    static constexpr double GIANT_ITEM_MIN_SPACING = 500;
    static constexpr double SPAWN_EDGE_MARGIN = 140;
    static constexpr double SPAWN_BASE_CLEARANCE = 600;
    static constexpr double SMALL_SEED_TARGET_MIN_DISTANCE = 650;
    static constexpr double SMALL_SEED_TARGET_MAX_DISTANCE = 800;
    static constexpr double ITEM_HALF_SIZE = 18;
    static constexpr double SMALL_SEED_RADIUS = 12;
    static constexpr double ITEM_OUTLINE_WIDTH = 3;
    // This clears the diagonal of two outlined item squares.
    static constexpr double SPAWN_CLEARANCE = 56;
    static constexpr double SPAWN_OFFSET = 60;
    static constexpr double SPAWN_WORLD_MARGIN = 26;

    struct CarryRules {
        int requiredWorkers;
        int maxWorkersPerPlayer;
        double speedMultiplier;
    };

    static constexpr CarryRules SMALL{1, 2, 1.10};
    static constexpr CarryRules MEDIUM{5, 15, 1.00};
    static constexpr CarryRules LARGE{10, 25, 0.85};
    static constexpr CarryRules GIANT{20, 30, 0.70};

    struct Supply {
        const char* name;
        CarryRules carry;
        int points;
        int workerReward;
    };

    static constexpr bool isSmallScoring(const Supply& supply) {
        return supply.points > 0 && supply.carry.requiredWorkers == SMALL.requiredWorkers;
    }

    static constexpr Supply ERASER{"Eraser", SMALL, 10, 0};
    static constexpr Supply KEY{"Key", SMALL, 10, 0};
    static constexpr Supply HANGER{"Hanger", SMALL, 10, 0};
    static constexpr Supply NOODLES{"Instant Noodles", MEDIUM, 30, 0};
    static constexpr Supply MUG{"Mug", MEDIUM, 30, 0};
    static constexpr Supply HAIR_DRYER{"Hair Dryer", MUG.carry, MUG.points, MUG.workerReward};
    static constexpr Supply TEXTBOOK{"Textbook", LARGE, 60, 0};
    static constexpr Supply BACKPACK{"Backpack", TEXTBOOK.carry, TEXTBOOK.points, TEXTBOOK.workerReward};
    static constexpr Supply MATTRESS{"Mattress", GIANT, 150, 0};
    static constexpr Supply SUITCASE{"Suitcase", MATTRESS.carry, MATTRESS.points, MATTRESS.workerReward};
    static constexpr Supply SMALL_SEED{"Small Seed", SMALL, 0, 2};
    static constexpr Supply MEDIUM_SEED{"Medium Seed", MEDIUM, 0, 5};

    struct SpawnPair {
        Supply supply;
        double x;
        double y;
        const Supply* alternate;
    };

    // These sites lie above the top-right to bottom-left diagonal.
    // Their counterparts are at (WORLD_W - x, WORLD_H - y).
    static constexpr SpawnPair HOME_SMALL_SEED{SMALL_SEED, 769, 568, nullptr};
    static constexpr std::array<SpawnPair, 8> SPAWN_PAIRS{{
        {KEY, 260, 1030, nullptr}, {HANGER, 1430, 210, nullptr},
        {NOODLES, 920, 1050, nullptr}, {MUG, 340, 1450, &HAIR_DRYER},
        {TEXTBOOK, 2320, 320, &BACKPACK},
        HOME_SMALL_SEED, {MEDIUM_SEED, 1950, 150, nullptr},
        {SMALL_SEED, 1760, 620, nullptr}
    }};
    static constexpr std::size_t SPAWN_COUNT = SPAWN_PAIRS.size() * 2 + 1;
};
