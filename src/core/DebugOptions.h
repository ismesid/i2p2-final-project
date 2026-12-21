#pragma once

#include <string>
#include <utility>
#include <vector>

// 命令列除錯參數（截圖模式）。用法見計畫 001 §3.6：
//   game.exe --screenshot <scene> <frames> <out.png> [--p1 x] [--p2 x] [--mode story|free] [--seed n]
//            [--input "幀:鍵:down|up|tap;..."] [--set key=value]... [--shot-at f1,f2] [--debug-draw]
class DebugOptions {
public:
    // 模擬輸入的一筆事件
    struct InputEvent {
        int frame;
        int keycode;
        bool down;      // true = 按下，false = 放開（tap 會拆成兩筆）
        std::string text{};
    };

    // 解析成功回傳 true；失敗時 error 會寫入原因
    bool parse(int argc, char** argv, std::string& error);
    static void printUsage();

    // out.png 在第 frame 幀的檔名：out_<frame>.png
    static std::string shotPath(const std::string& out, int frame);

    bool screenshot = false;
    std::string sceneName;
    int frames = 0;
    std::string outPath;
    std::string p1 = "student";
    std::string p2 = "roachy";
    std::string mode = "free";
    unsigned seed = 12345;
    std::vector<InputEvent> inputs;
    std::vector<std::pair<std::string, std::string>> sets;
    std::vector<int> shotAt;
    bool debugDraw = false;

private:
    bool parseInput(const std::string& text, std::string& error);
};
