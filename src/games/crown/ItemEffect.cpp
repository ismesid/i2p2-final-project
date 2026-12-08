#include "games/crown/ItemEffect.h"

#include "games/crown/BlindEffect.h"
#include "games/crown/CrownConfig.h"
#include "games/crown/SelfStunEffect.h"
#include "games/crown/SlowDownEffect.h"
#include "games/crown/SpeedUpEffect.h"
#include "games/crown/TeleportEffect.h"
#include "games/crown/TimeBonusEffect.h"
#include "utils/Random.h"

std::unique_ptr<ItemEffect> ItemEffect::createRandom(Random& random) {
    return create(random.range(0, CrownConfig::ITEM_TYPE_COUNT - 1));
}

std::unique_ptr<ItemEffect> ItemEffect::create(int type) {
    // 整個遊戲裡唯一依道具種類分支的地方；之後只透過 ItemEffect* 呼叫 apply()
    switch (type) {
    case BLIND: return std::make_unique<BlindEffect>();
    case SPEED_UP: return std::make_unique<SpeedUpEffect>();
    case SLOW_DOWN: return std::make_unique<SlowDownEffect>();
    case SELF_STUN: return std::make_unique<SelfStunEffect>();
    case TIME_BONUS: return std::make_unique<TimeBonusEffect>();
    case TELEPORT: return std::make_unique<TeleportEffect>();
    default: return nullptr;
    }
}
