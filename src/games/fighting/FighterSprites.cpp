#include "games/fighting/FighterSprites.h"

#include "core/ResourceManager.h"
#include "games/fighting/FightingConfig.h"

#include <algorithm>
#include <cstdio>
#include <string>

namespace {
// 每個動作對應的檔名（不含編號）
const char* const ACTION_NAMES[] = {"fight_idle", "walk_right", "fight_jump", "fight_fall", "fight_light",
                                    "fight_heavy", "fight_hit", "fight_guard", "fight_skill", "fight_ko",
                                    "fight_ult"};
const int MAX_FRAMES = 8;
}  // namespace

FighterSprites::FighterSprites(ResourceManager& res, CharacterId id) {
    const std::string folder = "assets/images/characters/" + CharacterInfo::get(id).key() + "/";

    for (int a = 0; a < static_cast<int>(FighterAction::Count); ++a) {
        // 從 _0 開始一張一張找，找不到就停（先檢查檔案存在，避免載入失敗拿到洋紅色方塊）
        for (int n = 0; n < MAX_FRAMES; ++n) {
            std::string path = folder + ACTION_NAMES[a] + "_" + std::to_string(n) + ".png";
            if (!al_filename_exists(path.c_str())) break;
            frames[a].push_back(res.bitmap(path));
        }
    }

    // 重攻擊只接受 3 格或 6 格（播放對應見 PlatformCharacter::currentAction）：
    // 補圖時如果只放了 4、5 格，判定格會對錯 → 只用前 3 格，並提醒要一次放齊 6 格
    auto& heavyList = frames[static_cast<int>(FighterAction::Heavy)];
    if (heavyList.size() > 3 && heavyList.size() < 6) {
        std::fprintf(stderr, "[FighterSprites] %s 重攻擊只有 %d 格，改用前 3 格（6 格要一次放齊）\n",
                     CharacterInfo::get(id).key().c_str(), static_cast<int>(heavyList.size()));
        heavyList.resize(3);
    }

    // 缺圖的動作：退回走路第 0 格
    ALLEGRO_BITMAP* fallback = frames[static_cast<int>(FighterAction::Walk)].empty()
                                   ? nullptr
                                   : frames[static_cast<int>(FighterAction::Walk)][0];
    // 大招起手缺圖：退回重攻擊第 0 格（比走路圖像「準備出招」）；連重攻擊也缺圖時，交給下面的迴圈退回走路第 0 格
    auto& ult = frames[static_cast<int>(FighterAction::Ultimate)];
    const auto& heavy = frames[static_cast<int>(FighterAction::Heavy)];
    if (ult.empty() && !heavy.empty()) ult.push_back(heavy[0]);
    for (auto& list : frames) {
        if (list.empty() && fallback) list.push_back(fallback);
    }

    // 縮放：以走路圖的高度為準（原圖高度不同：Student／Roachy 169、Mystery 155、Bob 137）
    if (fallback) drawScale = FightingConfig::SPRITE_HEIGHT / al_get_bitmap_height(fallback);
}

ALLEGRO_BITMAP* FighterSprites::frame(FighterAction action, int index) const {
    const auto& list = frames[static_cast<int>(action)];
    if (list.empty()) return nullptr;
    index = std::clamp(index, 0, static_cast<int>(list.size()) - 1);
    return list[index];
}

int FighterSprites::frameCount(FighterAction action) const {
    return static_cast<int>(frames[static_cast<int>(action)].size());
}

double FighterSprites::scale() const { return drawScale; }
