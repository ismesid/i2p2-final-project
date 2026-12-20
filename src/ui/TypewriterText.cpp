#include "ui/TypewriterText.h"

#include <algorithm>
#include <cmath>

namespace {

// 不可以出現在「行首」的字：標點與結尾括號。
// 斷行時如果下一行的第一個字是這種字，就讓它留在上一行（多擠出一點寬度）。
bool isNoLineStart(int32_t cp) {
    switch (cp) {
        case ',': case '.': case '!': case '?': case ';': case ':': case ')': case ']':
        case 0xFF0C:  // ，
        case 0x3002:  // 。
        case 0xFF01:  // ！
        case 0xFF1F:  // ？
        case 0x3001:  // 、
        case 0xFF1B:  // ；
        case 0xFF1A:  // ：
        case 0x2026:  // …
        case 0x300D:  // 」
        case 0x300F:  // 』
        case 0xFF09:  // ）
        case 0x300B:  // 》
        case 0x3009:  // 〉
        case 0x201D:  // ”
        case 0x2019:  // ’
            return true;
        default:
            return false;
    }
}

// 不可以留在「行尾」的字：開頭的括號或引號（「只剩一個在行尾很怪，要跟著後面的字一起換行）
bool isOpeningBracket(int32_t cp) {
    switch (cp) {
        case '(': case '[':
        case 0x300C:  // 「
        case 0x300E:  // 『
        case 0xFF08:  // （
        case 0x300A:  // 《
        case 0x3008:  // 〈
        case 0x201C:  // “
        case 0x2018:  // ‘
            return true;
        default:
            return false;
    }
}

}  // namespace

void TypewriterText::start(ALLEGRO_FONT* textFont, const std::string& utf8Text, float maxWidth,
                           double charsPerSecond) {
    font = textFont;
    lines.clear();
    chars.clear();
    total = 0;
    widest = 0;
    shown = 0;
    pauseTimer = 0;
    speed = std::max(1.0, charsPerSecond);
    if (font == nullptr) return;

    // 第一步：把字串拆成一個一個字（code point），並記下每個字從第幾個 byte 開始。
    // 中文字在 UTF-8 佔 3 個 byte，所以要靠 al_ustr_next 一個一個往後走，不能直接用 std::string 的位置。
    ALLEGRO_USTR* ustr = al_ustr_new(utf8Text.c_str());
    const int byteSize = static_cast<int>(al_ustr_size(ustr));
    std::vector<int32_t> codes;  // 每個字的 Unicode 編號（包含 '\n'）
    std::vector<int> starts;     // codes[i] 從第幾個 byte 開始
    int pos = 0;
    while (pos < byteSize) {
        int next = pos;
        if (!al_ustr_next(ustr, &next)) break;
        codes.push_back(al_ustr_get(ustr, pos));
        starts.push_back(pos);
        pos = next;
    }
    starts.push_back(byteSize);  // 最後多放一個，方便取「第 i 個字結束的位置」
    const int count = static_cast<int>(codes.size());

    // 第二步：決定每一行放哪些字。addLine(from, to) = 第 from 到 to-1 個字組成一行
    auto addLine = [&](int from, int to) {
        Line line;
        line.text = utf8Text.substr(starts[from], starts[to] - starts[from]);
        line.charCount = to - from;
        widest = std::max(widest, static_cast<float>(al_get_text_width(font, line.text.c_str())));
        lines.push_back(line);
    };

    int lineBegin = 0;     // 目前這一行從第幾個字開始
    bool hanging = false;  // 這一行最後一個字是不是「掛」在寬度外面的標點
    for (int i = 0; i < count; ++i) {
        if (codes[i] == '\n') {  // 強制換行
            addLine(lineBegin, i);
            lineBegin = i + 1;
            hanging = false;
            continue;
        }
        chars.push_back(codes[i]);

        // 量「這一行開頭 ~ 第 i 個字」的累積寬度，超過就要換行
        ALLEGRO_USTR_INFO info;
        const ALLEGRO_USTR* part = al_ref_ustr(&info, ustr, starts[lineBegin], starts[i + 1]);
        float width = static_cast<float>(al_get_ustr_width(font, part));
        if (i == lineBegin || width <= maxWidth) continue;  // 放得下（或這一行才第一個字）

        int breakAt = i;  // 預設：在第 i 個字前面換行
        if (isNoLineStart(codes[i])) {
            // 第 i 個字是標點，不能放行首。
            if (!hanging) {
                hanging = true;  // 第一個標點：掛在這一行尾端（多超出一個字的寬度，DialogBox 有預留）
                continue;
            }
            // 已經有標點掛著了（連續標點，例如「……」」）：再掛會超出太多，
            // 所以把整串標點連同它前面的一個字，一起移到下一行
            int chainStart = i;
            while (chainStart - 1 > lineBegin && isNoLineStart(codes[chainStart - 1])) --chainStart;
            if (chainStart - 1 <= lineBegin) continue;  // 整行都是標點，沒辦法，只好繼續掛
            breakAt = chainStart - 1;
        }
        // 換行處前面如果是「、『、（ 這種開頭括號，就帶著它一起換到下一行
        if (breakAt - 1 > lineBegin && isOpeningBracket(codes[breakAt - 1])) --breakAt;
        addLine(lineBegin, breakAt);
        lineBegin = breakAt;
        hanging = false;
    }
    if (lineBegin < count) addLine(lineBegin, count);

    total = static_cast<int>(chars.size());
    al_ustr_free(ustr);  // ALLEGRO_USTR 要自己釋放；每行都已經複製成 std::string，之後不再需要它
}

int TypewriterText::update(double dt) {
    int before = visibleCount();
    while (dt > 0 && visibleCount() < total) {
        if (pauseTimer > 0) {  // 標點後面的停頓：只消耗時間，不出新字
            double used = std::min(pauseTimer, dt);
            pauseTimer -= used;
            dt -= used;
            continue;
        }
        // 再多久會出現下一個字？
        double needed = (std::floor(shown) + 1 - shown) / speed;
        if (dt < needed) {
            shown += dt * speed;
            dt = 0;
        } else {
            dt -= needed;
            shown = std::floor(shown) + 1;  // 剛好出現一個字
            int justShown = static_cast<int>(shown) - 1;
            if (justShown < total && isPauseChar(chars[justShown])) pauseTimer = PUNCTUATION_PAUSE;
        }
    }
    return visibleCount() - before;
}

void TypewriterText::showAll() {
    shown = total;
    pauseTimer = 0;
}

bool TypewriterText::isDone() const { return visibleCount() >= total; }

bool TypewriterText::isEmpty() const { return total == 0; }

int TypewriterText::visibleCount() const { return std::min(static_cast<int>(shown), total); }

int TypewriterText::totalCount() const { return total; }

bool TypewriterText::lastShownIsPause() const {
    int n = visibleCount();
    if (n <= 0) return false;  // 還一個字都沒出現
    return isPauseChar(chars[n - 1]);
}

void TypewriterText::draw(float x, float y, ALLEGRO_COLOR color, float lineHeight) const {
    if (font == nullptr) return;
    int remaining = visibleCount();  // 還有幾個字要畫
    for (size_t i = 0; i < lines.size() && remaining > 0; ++i) {
        const Line& line = lines[i];
        float lineY = y + static_cast<float>(i) * lineHeight;
        if (remaining >= line.charCount) {
            al_draw_text(font, color, x, lineY, 0, line.text.c_str());  // 這一行已經全部出現
        } else {
            // 這一行只出現一半：取前 remaining 個字（用 al_ustr_offset 換算成 byte 位置）
            ALLEGRO_USTR_INFO whole;
            const ALLEGRO_USTR* wholeStr = al_ref_cstr(&whole, line.text.c_str());
            int endByte = al_ustr_offset(wholeStr, remaining);
            ALLEGRO_USTR_INFO part;
            al_draw_ustr(font, color, x, lineY, 0, al_ref_ustr(&part, wholeStr, 0, endByte));
        }
        remaining -= line.charCount;
    }
}

int TypewriterText::lineCount() const { return static_cast<int>(lines.size()); }

float TypewriterText::widestLineWidth() const { return widest; }

bool TypewriterText::isPauseChar(int32_t cp) {
    switch (cp) {
        case ' ': case '\t': case 0x3000:  // 空白（半形、Tab、全形）
        case ',': case '.': case '!': case '?': case ';': case ':':
        case '"': case '\'': case '(': case ')':  // 英文標點
        case 0xFF0C:  // ，
        case 0x3002:  // 。
        case 0xFF01:  // ！
        case 0xFF1F:  // ？
        case 0x3001:  // 、
        case 0xFF1B:  // ；
        case 0xFF1A:  // ：
        case 0x2026:  // …
        case 0x22EF:  // ⋯
        case 0x2014:  // —（破折號）
        case 0x2015:  // ―
        case 0x2013:  // –
        case 0xFF5E:  // ～
        case 0x300C: case 0x300D:  // 「」
        case 0x300E: case 0x300F:  // 『』
        case 0x201C: case 0x201D:  // “”
        case 0x2018: case 0x2019:  // ‘’
        case 0xFF08: case 0xFF09:  // （）
        case 0x300A: case 0x300B:  // 《》
            return true;
        default:
            return false;
    }
}
