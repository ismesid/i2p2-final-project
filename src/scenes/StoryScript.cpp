#include "scenes/StoryScript.h"

#include <allegro5/allegro.h>

#include <cctype>
#include <cstdio>
#include <fstream>
#include <set>

// ───────────── 小工具（只有這個檔案用得到，所以放在匿名 namespace）─────────────
namespace {

// 空白字元：空格、Tab、\r、\n（\r 是 Windows 換行留下來的）
bool isBlank(char c) {
    return c == ' ' || c == '\t' || c == '\r' || c == '\n';
}

// 去掉字串前後的空白
std::string trim(const std::string& s) {
    size_t first = 0;
    while (first < s.size() && isBlank(s[first])) {
        first++;
    }
    size_t last = s.size();
    while (last > first && isBlank(s[last - 1])) {
        last--;
    }
    return s.substr(first, last - first);
}

std::string toUpper(std::string s) {
    for (size_t i = 0; i < s.size(); i++) {
        // 只轉 ASCII 英文字母（中文的 byte 不能丟給 toupper）
        unsigned char c = static_cast<unsigned char>(s[i]);
        if (c < 128) {
            s[i] = static_cast<char>(std::toupper(c));
        }
    }
    return s;
}

// 從 s 的 pos 位置取下一個「用空白隔開的字」，pos 會往後移。沒有字了就回傳空字串。
// 連續多個空白視為一個分隔。
std::string nextToken(const std::string& s, size_t& pos) {
    while (pos < s.size() && isBlank(s[pos])) {
        pos++;
    }
    size_t start = pos;
    while (pos < s.size() && !isBlank(s[pos])) {
        pos++;
    }
    return s.substr(start, pos - start);
}

// 這個指令名稱後面有沒有「文字」？有 → 回傳文字之前有幾個參數；沒有 → 回傳 -1
int textArgCount(const std::string& op) {
    if (op == "SAY") return 2;       // SAY <誰> <表情> <文字>
    if (op == "NAME") return 1;      // NAME <誰> <顯示名>
    if (op == "NARRATE") return 0;   // NARRATE <文字>
    if (op == "TITLE") return 0;     // TITLE <文字>
    return -1;
}

// 把整個檔案讀成「一行一個字串」。去掉第一行開頭的 UTF-8 BOM；行尾的 \r 留給 trim 處理。
// 檔案打不開 → 回傳 false。
bool readAllLines(const std::string& path, std::vector<std::string>& out) {
    std::ifstream file(path);
    if (!file.is_open()) {
        return false;
    }
    std::string line;
    bool firstLine = true;
    while (std::getline(file, line)) {
        if (firstLine) {
            firstLine = false;
            // BOM 是 3 個 byte：EF BB BF（Windows 記事本存 UTF-8 時可能會加）
            if (line.size() >= 3 && static_cast<unsigned char>(line[0]) == 0xEF &&
                static_cast<unsigned char>(line[1]) == 0xBB &&
                static_cast<unsigned char>(line[2]) == 0xBF) {
                line.erase(0, 3);
            }
        }
        out.push_back(line);
    }
    return true;
}

// 「字型缺字時會畫出來的那個預設方框」（.notdef）的尺寸，拿來當比對基準。
//
// 為什麼要這樣比：Allegro 5.2.11 的 TTF 字型遇到沒有的字，al_get_glyph_dimensions 不會回傳 false，
// 而是照樣回傳 true，並給出預設方框的尺寸（實測 cubic_11 在 24px 是 10,10,4,4、寬度 26）。
// 所以先量一個一定不存在的字（U+10FFFF 是 Unicode 保證不配字的位置），
// 之後某個字量出來和它「方框位置、大小、寬度」都一樣，就是缺字。
// （已用 fontTools 讀 cubic_11 的字表，對 U+0020～U+2FFFF 全部比對過，字型大小 16/20/24/32 都零誤判。）
struct NotdefGlyph {
    bool valid = false;
    int bbx = 0, bby = 0, bbw = 0, bbh = 0;
    int advance = 0;
};

NotdefGlyph measureNotdef(ALLEGRO_FONT* font) {
    NotdefGlyph notdef;
    notdef.valid = al_get_glyph_dimensions(font, 0x10FFFF, &notdef.bbx, &notdef.bby, &notdef.bbw,
                                           &notdef.bbh);
    notdef.advance = al_get_glyph_advance(font, 0x10FFFF, ALLEGRO_NO_KERNING);
    return notdef;
}

bool isMissingGlyph(ALLEGRO_FONT* font, int codepoint, const NotdefGlyph& notdef) {
    int bbx, bby, bbw, bbh;
    if (!al_get_glyph_dimensions(font, codepoint, &bbx, &bby, &bbw, &bbh)) {
        return true;   // 有些字型（或舊版 Allegro）缺字時會直接回傳 false
    }
    if (!notdef.valid) {
        return false;   // 量不出預設方框，就只能相信上面的回傳值
    }
    int advance = al_get_glyph_advance(font, codepoint, ALLEGRO_NO_KERNING);
    return bbx == notdef.bbx && bby == notdef.bby && bbw == notdef.bbw && bbh == notdef.bbh &&
           advance == notdef.advance;
}

// 把 text 裡每個 code point 都拿去問字型有沒有這個字，缺的放進 missing（set 會自動去重）。
// 「一個字」不是一個 byte：UTF-8 的中文字佔 3 個 byte，所以要用 ALLEGRO_USTR 一個一個走。
void collectMissingGlyphs(ALLEGRO_FONT* font, const NotdefGlyph& notdef, const std::string& text,
                          std::set<int>& missing) {
    ALLEGRO_USTR* ustr = al_ustr_new(text.c_str());
    int pos = 0;
    while (true) {
        int cp = al_ustr_get(ustr, pos);   // 取得 pos 位置的那個字（code point）
        if (cp < 0) {
            break;   // 到結尾，或遇到不合法的 UTF-8
        }
        bool isSpace = (cp == ' ' || cp == '\t' || cp == '\r' || cp == '\n');
        if (!isSpace && isMissingGlyph(font, cp, notdef)) {
            missing.insert(cp);   // 字型裡沒有這個字
        }
        if (!al_ustr_next(ustr, &pos)) {
            break;   // 已經是最後一個字
        }
    }
    al_ustr_free(ustr);
}

}  // namespace

// ───────────── StoryScript ─────────────

bool StoryScript::load(const std::string& scenesPath, const std::string& linesPath) {
    scenes.clear();
    lines.clear();
    bool ok = true;

    // ---- scenes.txt ----
    std::vector<std::string> sceneLines;
    if (!readAllLines(scenesPath, sceneLines)) {
        fprintf(stderr, "[StoryScript] 打不開劇本檔：%s\n", scenesPath.c_str());
        ok = false;
    }
    std::string currentScene;   // 空字串 = 還沒遇到第一個 SCENE
    for (size_t i = 0; i < sceneLines.size(); i++) {
        int lineNumber = static_cast<int>(i) + 1;
        std::string line = trim(sceneLines[i]);
        if (line.empty() || line[0] == '#') {
            continue;   // 空行與註解
        }

        size_t pos = 0;
        std::string op = toUpper(nextToken(line, pos));

        if (op == "SCENE") {
            std::string id = nextToken(line, pos);
            if (id.empty()) {
                fprintf(stderr, "[StoryScript] %s 第 %d 行：SCENE 後面沒有場景 id，略過\n",
                        scenesPath.c_str(), lineNumber);
                continue;
            }
            if (scenes.count(id) > 0) {
                fprintf(stderr, "[StoryScript] %s 第 %d 行：場景 %s 重複，後者覆蓋前者\n",
                        scenesPath.c_str(), lineNumber, id.c_str());
            }
            scenes[id].clear();   // 建立（或清空重來）這個場景
            currentScene = id;
            continue;
        }

        if (currentScene.empty()) {
            fprintf(stderr, "[StoryScript] %s 第 %d 行：指令 %s 出現在第一個 SCENE 之前，略過\n",
                    scenesPath.c_str(), lineNumber, op.c_str());
            continue;
        }

        StoryCommand cmd;
        cmd.op = op;
        cmd.lineNumber = lineNumber;

        int argCount = textArgCount(op);
        if (argCount < 0) {
            // 沒有文字的指令：後面每個字都是參數
            while (true) {
                std::string token = nextToken(line, pos);
                if (token.empty()) {
                    break;
                }
                cmd.args.push_back(token);
            }
        } else {
            // 有文字的指令：先取固定個數的參數，剩下整段（含中間的空白）都是文字
            for (int k = 0; k < argCount; k++) {
                std::string token = nextToken(line, pos);
                if (token.empty()) {
                    break;
                }
                cmd.args.push_back(token);
            }
            if (static_cast<int>(cmd.args.size()) < argCount) {
                // 參數不夠：StoryScene 會直接用 args[0]、args[1]，所以這種壞指令不放進去
                fprintf(stderr, "[StoryScript] %s 第 %d 行：%s 需要 %d 個參數，略過\n",
                        scenesPath.c_str(), lineNumber, op.c_str(), argCount);
                continue;
            }
            cmd.text = trim(line.substr(pos));
        }
        scenes[currentScene].push_back(cmd);
    }

    // ---- lines.txt ----
    std::vector<std::string> textLines;
    if (!readAllLines(linesPath, textLines)) {
        fprintf(stderr, "[StoryScript] 打不開台詞檔：%s\n", linesPath.c_str());
        ok = false;
    }
    for (size_t i = 0; i < textLines.size(); i++) {
        int lineNumber = static_cast<int>(i) + 1;
        std::string line = trim(textLines[i]);
        if (line.empty() || line[0] == '#') {
            continue;
        }
        size_t eq = line.find('=');   // 台詞裡可以再出現 '='，所以只切第一個
        if (eq == std::string::npos) {
            fprintf(stderr, "[StoryScript] %s 第 %d 行：沒有 '='，略過\n", linesPath.c_str(),
                    lineNumber);
            continue;
        }
        std::string key = trim(line.substr(0, eq));
        std::string value = trim(line.substr(eq + 1));
        if (key.empty()) {
            fprintf(stderr, "[StoryScript] %s 第 %d 行：沒有鍵名，略過\n", linesPath.c_str(),
                    lineNumber);
            continue;
        }
        if (lines.count(key) > 0) {
            fprintf(stderr, "[StoryScript] %s 第 %d 行：台詞 %s 重複，後者覆蓋前者\n",
                    linesPath.c_str(), lineNumber, key.c_str());
        }
        lines[key] = value;
    }

    return ok;
}

bool StoryScript::hasScene(const std::string& sceneId) const {
    return scenes.count(sceneId) > 0;
}

const std::vector<StoryCommand>& StoryScript::commands(const std::string& sceneId) const {
    std::map<std::string, std::vector<StoryCommand>>::const_iterator it = scenes.find(sceneId);
    if (it == scenes.end()) {
        fprintf(stderr, "[StoryScript] 找不到場景 %s\n", sceneId.c_str());
        static const std::vector<StoryCommand> EMPTY;   // 回傳參考，所以要一個長期存在的空清單
        return EMPTY;
    }
    return it->second;
}

std::string StoryScript::characterLine(const std::string& characterKey,
                                       const std::string& lineKey) const {
    std::string key = characterKey + "." + lineKey;
    std::map<std::string, std::string>::const_iterator it = lines.find(key);
    if (it == lines.end()) {
        return "[缺台詞:" + key + "]";   // 畫面上看得出來少了哪一句，但不會當機
    }
    return it->second;
}

std::string StoryScript::resolveText(const std::string& text, const std::string& speakerKey) const {
    if (!text.empty() && text[0] == '@') {
        return characterLine(speakerKey, text.substr(1));
    }
    return text;
}

int StoryScript::checkGlyphs(ALLEGRO_FONT* font, const std::vector<std::string>& extraTexts) const {
    if (font == nullptr) {
        fprintf(stderr, "[StoryScript] checkGlyphs：沒有字型\n");
        return 0;
    }

    std::set<int> missing;   // 缺的字（code point），set 自動去重
    NotdefGlyph notdef = measureNotdef(font);

    // 所有場景的文字（以 '@' 開頭的是鍵名，不是要顯示的字，跳過）
    for (std::map<std::string, std::vector<StoryCommand>>::const_iterator sceneIt = scenes.begin();
         sceneIt != scenes.end(); ++sceneIt) {
        const std::vector<StoryCommand>& cmds = sceneIt->second;
        for (size_t i = 0; i < cmds.size(); i++) {
            const std::string& text = cmds[i].text;
            if (text.empty() || text[0] == '@') {
                continue;
            }
            collectMissingGlyphs(font, notdef, text, missing);
        }
    }
    // 所有角色專屬台詞
    for (std::map<std::string, std::string>::const_iterator it = lines.begin(); it != lines.end();
         ++it) {
        collectMissingGlyphs(font, notdef, it->second, missing);
    }
    // 呼叫端額外給的文字（名牌、提示等）
    for (size_t i = 0; i < extraTexts.size(); i++) {
        collectMissingGlyphs(font, notdef, extraTexts[i], missing);
    }

    for (std::set<int>::const_iterator it = missing.begin(); it != missing.end(); ++it) {
        fprintf(stderr, "[StoryScript] 缺字 U+%04X\n", static_cast<unsigned int>(*it));
    }
    return static_cast<int>(missing.size());
}
