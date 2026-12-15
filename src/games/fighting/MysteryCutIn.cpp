#include "games/fighting/MysteryCutIn.h"

#include "core/Game.h"
#include "games/fighting/FightingAssets.h"
#include "games/fighting/FightingConfig.h"

#include <allegro5/allegro_font.h>
#include <allegro5/allegro_primitives.h>

#include <cmath>

namespace {
// 問號 → 彎度較小的問號 → 驚嘆號：三個 5×7 像素圖形，刻意一格一格切換（像素遊戲的變形）
const char* const QUESTION[7] = {" ### ", "#   #", "    #", "  ## ", "  #  ", "     ", "  #  "};
const char* const HALF_WAY[7] = {" ##  ", "   # ", "   # ", "  #  ", "  #  ", "     ", "  #  "};
const char* const EXCLAIM[7] = {"  #  ", "  #  ", "  #  ", "  #  ", "  #  ", "     ", "  #  "};

ALLEGRO_COLOR yellow() { return al_map_rgb(250, 215, 60); }
ALLEGRO_COLOR inkBlack() { return al_map_rgb(20, 14, 24); }
}  // namespace

MysteryCutIn::MysteryCutIn(ResourceManager& res, bool flip) : UltimateCutIn(res, FightingAssets::ULT_MYSTERY, flip) {}

double MysteryCutIn::windupTime() const { return FightingConfig::ULT_WINDUP_MYSTERY; }
double MysteryCutIn::sceneTime() const { return FightingConfig::ULT_SCENE_MYSTERY; }

void MysteryCutIn::drawWindupFx(double t, const Vec2& feet, int facing) {
    const float x = static_cast<float>(feet.x);
    const float y = static_cast<float>(feet.y);
    if (t > 0.167 && t < 0.22) {
        // 領帶拉正的瞬間：領口一道白光
        float r = static_cast<float>(4 + 10 * progress(t, 0.167, 0.22));
        float gx = x + facing * 3;
        float gy = y - 72;
        al_draw_line(gx - r, gy, gx + r, gy, al_map_rgb(255, 255, 255), 2);
        al_draw_line(gx, gy - r, gx, gy + r, al_map_rgb(255, 255, 255), 2);
    } else if (t >= 0.30) {
        // 歪頭安靜看著對手：頭頂的黃色「？」越來越大
        float cell = static_cast<float>(2 + 3 * progress(t, 0.30, windupTime()));
        drawPixelShape(QUESTION, x - cell * 2.5f, y - 118 - cell * 7, cell, yellow(), inkBlack());
    }
}

void MysteryCutIn::drawScene(double t) {
    // 最後一下黃黑反相：先整片黃、再整片黑，然後直接切回戰場
    if (t >= 0.62) {
        fillScreen(t < 0.66 ? yellow() : inkBlack());
        return;
    }

    // 1. 壓成深紫黑（Allegro 沒有 shader 不能真的去色，改成疊一層半透明）
    fillScreen(fade(al_map_rgb(18, 10, 28), static_cast<float>(0.85 * progress(t, 0, 0.06))));

    // 2. 巨大的問號浮現在右半邊（畫在插畫後面：特寫滑進來時，拳頭剛好蓋住問號的點）
    const float cell = 44;
    const float shapeLeft = flip ? Game::SCREEN_W - 930 - cell * 5 : 930;
    if (t > 0.06 && t < 0.40) {
        float a = static_cast<float>(progress(t, 0.06, 0.15));
        drawPixelShape(QUESTION, shapeLeft, 140, cell, fade(yellow(), a), fade(inkBlack(), a));
    }

    // 3. 特寫從左邊滑入，拳頭往前推近
    if (t > 0.18) {
        double dx = -320 * (1 - easeOut(progress(t, 0.18, 0.32)));
        drawArt(1.0 + 0.10 * progress(t, 0.32, 0.5), dx, 0, static_cast<float>(progress(t, 0.18, 0.22)));
    }

    // 4. 問號一格一格變成驚嘆號，改畫在插畫「上面」→ 和砸下來的「會」組成「會！」
    if (t >= 0.40) {
        const char* const* shape = (t < 0.45) ? HALF_WAY : EXCLAIM;
        drawPixelShape(shape, shapeLeft, 140, cell, yellow(), inkBlack());
    }
    // 5. 標題：畫在插畫「上面」，底下墊一條深色橫幅 → 不會被頭或拳頭擋住
    //    先在 0.08 秒淡入小字，0.47 秒整句放大砸下來
    if (t > 0.08) {
        float a = static_cast<float>(progress(t, 0.08, 0.12));
        bool slam = t > 0.47;
        float bandH = slam ? 110.0f : 70.0f;
        fillRect(0, 24, Game::SCREEN_W, 24 + bandH, fade(inkBlack(), 0.75f * a));
        if (!slam) {
            drawTitle("這題會考嗎……", 640, 36, 40, al_map_rgb(240, 230, 200), inkBlack(), a, ALLEGRO_ALIGN_CENTRE);
        } else {
            float s = static_cast<float>(1 + 0.8 * (1 - easeOut(progress(t, 0.47, 0.52))));
            drawTitle("這題會考嗎？", 640, 34, 76, yellow(), inkBlack(), static_cast<float>(progress(t, 0.47, 0.49)),
                      ALLEGRO_ALIGN_CENTRE, s);
        }
    }
}
