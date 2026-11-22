// 《清大宿舍抽籤季》King of the House — 程式進入點
#include "core/DebugOptions.h"
#include "core/Game.h"

#include <cstdio>
#include <string>

int main(int argc, char** argv) {
    // 解析除錯參數（一般遊玩不帶任何參數）
    DebugOptions options;
    std::string error;
    if (!options.parse(argc, argv, error)) {
        std::fprintf(stderr, "參數錯誤：%s\n", error.c_str());
        DebugOptions::printUsage();
        return 1;
    }

    Game game(options);
    if (!game.init()) return 1;
    return game.run();
}
