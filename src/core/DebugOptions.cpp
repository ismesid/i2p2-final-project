#include "core/DebugOptions.h"

#include "core/InputManager.h"

#include <cstdio>
#include <cstdlib>
#include <sstream>

bool DebugOptions::parse(int argc, char** argv, std::string& error) {
    for (int i = 1; i < argc; i++) {
        std::string arg = argv[i];
        // 取下一個參數；沒有就報錯
        auto next = [&](std::string& out) -> bool {
            if (i + 1 >= argc) {
                error = arg + " 後面缺少參數";
                return false;
            }
            out = argv[++i];
            return true;
        };

        std::string value;
        if (arg == "--screenshot") {
            std::string framesText;
            if (!next(sceneName) || !next(framesText) || !next(outPath)) return false;
            frames = std::atoi(framesText.c_str());
            if (frames <= 0) {
                error = "幀數必須是正整數";
                return false;
            }
            screenshot = true;
        } else if (arg == "--p1") {
            if (!next(p1)) return false;
        } else if (arg == "--p2") {
            if (!next(p2)) return false;
        } else if (arg == "--mode") {
            if (!next(mode)) return false;
        } else if (arg == "--seed") {
            if (!next(value)) return false;
            seed = static_cast<unsigned>(std::strtoul(value.c_str(), nullptr, 10));
        } else if (arg == "--input") {
            if (!next(value) || !parseInput(value, error)) return false;
        } else if (arg == "--set") {
            if (!next(value)) return false;
            size_t eq = value.find('=');
            if (eq == std::string::npos) {
                error = "--set 格式應為 key=value：" + value;
                return false;
            }
            sets.push_back({value.substr(0, eq), value.substr(eq + 1)});
        } else if (arg == "--shot-at") {
            if (!next(value)) return false;
            std::stringstream ss(value);
            std::string item;
            while (std::getline(ss, item, ',')) {
                if (!item.empty()) shotAt.push_back(std::atoi(item.c_str()));
            }
        } else if (arg == "--debug-draw") {
            debugDraw = true;
        } else {
            error = "不認得的參數：" + arg;
            return false;
        }
    }
    return true;
}

// 格式："幀:鍵:down|up|tap;幀:鍵:動作;..."
bool DebugOptions::parseInput(const std::string& text, std::string& error) {
    std::stringstream ss(text);
    std::string item;
    while (std::getline(ss, item, ';')) {
        if (item.empty()) continue;
        size_t c1 = item.find(':');
        size_t c2 = item.find(':', c1 + 1);
        if (c1 == std::string::npos || c2 == std::string::npos) {
            error = "--input 格式錯誤：" + item;
            return false;
        }
        int frame = std::atoi(item.substr(0, c1).c_str());
        std::string keyName = item.substr(c1 + 1, c2 - c1 - 1);
        std::string type = item.substr(c2 + 1);
        if (keyName.rfind("TEXT=", 0) == 0 && type == "tap") {
            if (keyName.size() > 5) inputs.push_back({frame, 0, false, keyName.substr(5)});
            continue;
        }
        int keycode = InputManager::debugKeyCode(keyName);
        if (keycode < 0) {
            error = "--input 不認得的鍵：" + keyName;
            return false;
        }
        if (type == "down") {
            inputs.push_back({frame, keycode, true});
        } else if (type == "up") {
            inputs.push_back({frame, keycode, false});
        } else if (type == "tap") {
            // tap：第 f 幀開頭按下、第 f+1 幀開頭放開
            inputs.push_back({frame, keycode, true});
            inputs.push_back({frame + 1, keycode, false});
        } else {
            error = "--input 動作只能是 down/up/tap：" + type;
            return false;
        }
    }
    return true;
}

void DebugOptions::printUsage() {
    std::fprintf(stderr,
                 "用法：game.exe --screenshot <scene> <frames> <out.png> [選項]\n"
                 "  scene：title menu about settings leaderboard mode lobby charselect story crown fighting dandori result nameentry\n"
                 "         story-prologue story-after-crown story-after-fighting story-ending story-comeback（outcome=）\n"
                 "  story 可用 --set scene=<prologue|after1|after2|ending|場景id> outcome1..3=<p1win|p2win|draw> skipto=<第幾句>\n"
                 "  選項：--p1/--p2 <student|roachy|bob|mystery>  --mode <story|free>  --seed <n>\n"
                 "        文字：幀:TEXT=字串:tap（不可包含 : 或 ;），刪字用 BACKSPACE\n"
                 "        --input \"幀:鍵:down|up|tap;...\"（鍵：P1_UP..P1_A3、P2_UP..P2_A3、ESC、ENTER、SPACE、0-9）\n"
                 "        --set key=value（可重複）  --shot-at f1,f2  --debug-draw\n");
}

std::string DebugOptions::shotPath(const std::string& out, int frame) {
    size_t dot = out.rfind('.');
    size_t slash = out.find_last_of("/\\");
    if (dot == std::string::npos || (slash != std::string::npos && dot < slash)) {
        return out + "_" + std::to_string(frame);
    }
    return out.substr(0, dot) + "_" + std::to_string(frame) + out.substr(dot);
}
