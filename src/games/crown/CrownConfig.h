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
    // 舍監活動範圍＝左上農地（圍欄內沙地）、開局位置（舊作 NPC 節點換算，計畫 008）
    static constexpr double DEFAULT_NPC_AREA_X = 60;
    static constexpr double DEFAULT_NPC_AREA_Y = 185;
    static constexpr double DEFAULT_NPC_AREA_W = 1390;
    static constexpr double DEFAULT_NPC_AREA_H = 715;
    static constexpr double DEFAULT_NPC_SPAWN_X = 1083.3;
    static constexpr double DEFAULT_NPC_SPAWN_Y = 657.7;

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
    // 沒有抱殼圖（carry_*）或放大招時，殼改畫在胸前（計畫 013 M3）
    static constexpr double SHELL_HELD_W = 48;         // 胸前的殼畫多大（原圖 62×50 等比縮小）
    static constexpr double SHELL_HELD_H = 39;
    static constexpr double SHELL_HELD_Y = 0.42;       // 殼中心在身高的哪裡（從腳底往上算的比例，約腰部）
    static constexpr float SHELL_BACK_SCALE = 1.7f;   // 背對鏡頭時畫在身體後面的殼放大倍率（殼邊才露得出來）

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

    // ---- 流浪狗（M5，舊作 Dog.ts）----
    static constexpr const char* DOG1_FRAME_FORMAT = "assets/images/characters/dog_1/run_%d.png";
    static constexpr const char* DOG2_FRAME_FORMAT = "assets/images/characters/dog_2/run_%d.png";
    static constexpr int DOG_FRAME_COUNT = 5;
    static constexpr double DOG_ANIMATION_FPS = 10;
    static constexpr double DOG_FIRST_DELAY = 10;        // 開局幾秒後狗出現（--set dogdelay= 可改）
    static constexpr double DOG_SPEED = 150;
    static constexpr double DOG_TURN_SECONDS = 10;       // 每 10 秒隨機換方向
    static constexpr double DOG_RESPAWN_SECONDS = 5;     // 被碰到後消失多久再重生
    static constexpr double DOG_FEET_W = 70;             // 狗的腳底框 70×30
    static constexpr double DOG_FEET_H = 30;
    static constexpr int DOG_STUCK_LIMIT = 4;            // 連續卡住 4 次 → 在邊緣重生
    // 計畫 013 搶蝸牛殼素材與參數（神秘人問號、暈眩漩渦、狗腳印、依距離狗叫）
    static constexpr const char* MYSTERY_MARK_IMAGE = "assets/images/effects/mystery_mark.png";
    static constexpr const char* STUN_STAR_IMAGE = "assets/images/effects/stunned_particle.png";
    static constexpr const char* DOG_FOOTPRINT_IMAGE = "assets/images/effects/dog_footprint.png";
    static constexpr double FOOTPRINT_SPACING = 28;      // 每走幾 px 留一個腳印
    static constexpr double FOOTPRINT_SIDE = 7;          // 左右腳交錯偏移
    static constexpr int FOOTPRINT_MAX = 24;             // 同時最多幾個，超過就丟掉最舊的
    static constexpr double BARK_MIN_SECONDS = 1.6;      // 每 1.6～2.4 秒叫一聲
    static constexpr double BARK_MAX_SECONDS = 2.4;
    static constexpr double BARK_MAX_DIST = 700;         // 超過這個距離就聽不到
    static constexpr double BARK_MIN_VOLUME = 0.05;      // 太小聲就不播
    static constexpr double CHARACTER_DRAW_HEIGHT = 169; // 四個角色畫成一樣高（原圖 Bob 137、Mystery 155，等比例放大）
    static constexpr double HUD_SEE_HALF_WIDTH = 40;    // 角色身體約 80 px 寬：碰到 HUD 面板就讓面板變半透明
    static constexpr double TOP_HEAD_ROOM = 0;           // 玩家頭頂可以走到地圖上緣（原 60 px 留給 P1／P2 標記，試玩覺得離上緣太遠）
    static constexpr double EDGE_INSET = 80;             // 邊緣隨機點：世界外框向內 80 px
    static constexpr int EDGE_TRIES = 20;                // 邊緣點被擋就重試，最多 20 次

    // NPC 撞牆換方向（狗與舍監共用，WanderingNpc）
    static constexpr int NPC_TURN_TRIES = 12;            // 試 12 個隨機方向
    static constexpr double NPC_CHECK_NEAR = 24;         // 前方 24 px 與 90 px 都能站才算可走
    static constexpr double NPC_CHECK_FAR = 90;

    // ---- 道具箱與六種道具（M5，舊作 Item.ts）----
    static constexpr const char* ITEM_BOX_IMAGE = "assets/images/objects/item_box.png";
    static constexpr double ITEM_BOX_DRAW_SCALE = 1.2;   // 原圖 40×36，畫大一點比較好認
    static constexpr double ITEM_SPAWN_RADIUS = 100;     // 掉在狗周圍 100 px 內
    static constexpr double ITEM_ARM_SECONDS = 0.5;      // 出現 0.5 秒後才能撿
    static constexpr double ITEM_PICKUP_RANGE = 40;      // 玩家腳底距離 < 40 px 就撿起
    static constexpr int ITEM_TYPE_COUNT = 6;

    static constexpr double BLIND_SECONDS = 3;           // 對手視野縮小
    static constexpr double BLIND_ZOOM = 2;              // 中招那一側的鏡頭倍率 ×2
    static constexpr double ITEM_SPEED_SECONDS = 5;
    static constexpr double ITEM_SPEED_MULTIPLIER = 1.5;
    static constexpr double ITEM_SLOW_SECONDS = 5;
    static constexpr double ITEM_SLOW_DIVISOR = 1.5;     // 速度 ÷1.5
    static constexpr double ITEM_STUN_SECONDS = 1.5;
    static constexpr double ITEM_TIME_BONUS = 5;         // 持有秒數 +5

    // ---- 頭上漂浮文字與 HUD 狀態列 ----
    static constexpr double FLOAT_TEXT_SECONDS = 1.2;
    static constexpr double FLOAT_TEXT_RISE = 40;        // 1.2 秒內往上飄 40 px
    static constexpr double FLOAT_TEXT_LIFT = 75;        // 從頭頂往上多高開始顯示（P1／P2 標記上方）
    static constexpr double HUD_FLASH_SECONDS = 1.5;     // +5 秒／瞬移的短暫圖示

    static constexpr const char* ICON_BLIND = "assets/images/ui/icons/effect_blind.png";
    static constexpr const char* ICON_SLOW = "assets/images/ui/icons/effect_slow.png";
    static constexpr const char* ICON_TIME = "assets/images/ui/icons/effect_time_plus.png";
    static constexpr const char* ICON_TELEPORT = "assets/images/ui/icons/effect_teleport.png";
    // 加速與暈眩沿用 BOOST_ICON、AssetPaths::ICON_DIZZY；隱形沿用 Bob 的大招圖 BOB_ICON

    // ---- 舍監高維園（M6，舊作 NpcController.ts）----
    static constexpr const char* SUPERVISOR_FRAME_FORMAT = "assets/images/characters/dorm_supervisor/walk_%s_%d.png";
    static constexpr int SUPERVISOR_FRAME_COUNT = 4;
    static constexpr double SUPERVISOR_ANIMATION_FPS = 8;
    static constexpr double SUPERVISOR_SPEED = 150;
    static constexpr double SUPERVISOR_FEET_W = 50;          // 腳底框和玩家一樣 50×28
    static constexpr double SUPERVISOR_FEET_H = 28;
    static constexpr double SUPERVISOR_WANDER_SECONDS = 3;   // 遊走時每 3 ×（0.5～1.5）秒換方向
    static constexpr double SUPERVISOR_WALL_PAUSE = 1;       // 撞牆後 1 秒內不追人
    static constexpr double SUPERVISOR_STUN_SECONDS = 2;     // 碰到的玩家暈眩 2 秒（不掉殼）
    static constexpr double SUPERVISOR_TOUCH_COOLDOWN = 3;   // 舍監自己 3 秒內不再觸發
    static constexpr double SUPERVISOR_IGNORE_SECONDS = 7;   // 被碰過的玩家 7 秒內不追、不碰

    // ---- 音樂與音效（M6）----
    static constexpr const char* BGM_CROWN = "assets/audio/bgm/crown_game.ogg";
    static constexpr const char* SFX_HIT = "assets/audio/sfx/punch.wav";          // 搶奪、木牆、舍監打擊
    static constexpr const char* SFX_BOOST = "assets/audio/sfx/skill_boost.wav";
    static constexpr const char* SFX_DOG = "assets/audio/sfx/dog_bark.wav";
    static constexpr const char* SFX_ITEM = "assets/audio/sfx/select.wav";        // 撿道具（Mixkit modern technology select）
    static constexpr const char* SFX_TELEPORT = "assets/audio/sfx/click_scifi.wav";  // 瞬移（Mixkit sci-fi click）
    static constexpr const char* SFX_LAUGH = "assets/audio/sfx/taunt.wav";        // 勝利、嘲諷（Mixkit cartoon voice laugh）
    static constexpr const char* SFX_FOOTSTEP = "assets/audio/sfx/footstep.wav";
    static constexpr double FOOTSTEP_INTERVAL = 0.35;        // 走路時每 0.35 秒一聲
    static constexpr double FOOTSTEP_GAIN = 0.4;             // 腳步聲小聲一點（同舊作 0.5 左右）

    // ---- 特效（M6）----
    static constexpr double EFFECT_FLASH_SECONDS = 0.4;      // 瞬移光：擴大並淡出
    static constexpr double EFFECT_FLASH_RADIUS = 45;
    static constexpr double GHOST_INTERVAL = 0.05;           // 加速殘影：每 0.05 秒留一個
    static constexpr double GHOST_SECONDS = 0.3;             // 每個殘影 0.3 秒淡出（同舊作）
    static constexpr double GHOST_ALPHA = 0.4;

    // ---- 水坑與水花（計畫 008 M2）----
    static constexpr double PUDDLE_SLOW = 0.5;               // 沒持殼踩在水坑裡速度 ×0.5（持殼不減，同舊作）
    static constexpr double SPLASH_INTERVAL = 0.15;          // 在水坑裡移動時每 0.15 秒濺一次
    static constexpr int SPLASH_COUNT = 5;                   // 每次濺出幾顆水滴
    static constexpr double SPLASH_LIFE = 0.35;              // 每顆水滴壽命（再乘 0.7～1.3 的隨機倍率）
    static constexpr double SPLASH_SPEED = 90;               // 初速（再乘 0.6～1.4）
    static constexpr double SPLASH_GRAVITY = 120;            // 往下掉的加速度（px/s²）
    static constexpr const char* SPLASH_IMAGE = "assets/images/effects/splash_particle.png";

    // ---- 轉角修正（計畫 008 M2）：只按一個方向撞到轉角時，自動往旁邊滑進開口 ----
    static constexpr int CORNER_NUDGE = 12;                  // 最多往旁邊找 12 px
    static constexpr double CORNER_STEP = 4;                 // 每幀最多側移 4 px

    // 嘲諷表情（H／/，可刪減項）
    static constexpr const char* TAUNT_IMAGE = "assets/images/effects/taunt_emotes.png";
    static constexpr double TAUNT_SECONDS = 1.2;
    static constexpr double TAUNT_COOLDOWN = 2;
    static constexpr double TAUNT_SIZE = 48;
};
