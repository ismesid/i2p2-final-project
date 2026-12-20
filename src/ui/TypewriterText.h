#pragma once

#include <allegro5/allegro.h>
#include <allegro5/allegro_font.h>

#include <string>
#include <vector>

// 打字機文字：一句話一個字一個字出現（故事模式的對話字幕，計畫 012）
//
// 為什麼要自己斷行：Allegro 的 al_draw_multiline_text 只會在「空白」處換行，
// 中文句子沒有空白，所以這裡逐字量寬度自己斷行。
// 為什麼要先斷好行再顯示：如果邊打字邊斷行，打到一半時字會從上一行跳到下一行。
//
// 「一個字」指的是一個 Unicode 字元（code point）。UTF-8 的中文字佔 3 個 byte，
// 所以不能用 std::string 的長度來數字數，要用 ALLEGRO_USTR 的函式一個一個走。
class TypewriterText {
public:
    // 遇到這些標點時多停一下，唸起來比較自然
    static constexpr double PUNCTUATION_PAUSE = 0.12;

    // 設定新的一句：font 量寬度用、maxWidth 是一行最寬多少 px、charsPerSecond 打字速度
    // 文字裡的 '\n' 會強制換行（程式直接給的字串才有；劇本檔一行一句，不會出現）；標點（，。！？、…」）不放在行首（擠回上一行）
    void start(ALLEGRO_FONT* font, const std::string& utf8Text, float maxWidth, double charsPerSecond);

    // 推進時間；回傳這一幀新出現了幾個字（給打字音效、對嘴用）
    int update(double dt);

    void showAll();                  // 立刻顯示整句
    bool isDone() const;             // 整句都出現了
    bool isEmpty() const;            // 沒有文字
    int visibleCount() const;        // 目前出現幾個字
    int totalCount() const;          // 整句幾個字（不含換行）
    bool lastShownIsPause() const;   // 最後出現的字是標點或空白（對嘴：這時候閉嘴）

    // 從 (x, y) 開始畫出目前看得到的字；lineHeight = 每行的高度（px）
    void draw(float x, float y, ALLEGRO_COLOR color, float lineHeight) const;
    int lineCount() const;
    float widestLineWidth() const;   // 斷好的各行中最寬的那一行（px）；旁白置中用

    // 小工具：這個字元是不是標點／空白（對嘴與停頓都會用到）
    static bool isPauseChar(int32_t codepoint);

private:
    // 斷好的一行：文字本身（UTF-8）與它有幾個字
    struct Line {
        std::string text;
        int charCount = 0;
    };

    ALLEGRO_FONT* font = nullptr;
    std::vector<Line> lines;
    std::vector<int32_t> chars;    // 整句的每個字（不含換行），用來判斷停頓
    int total = 0;
    float widest = 0;              // 最寬一行的寬度（px）
    double shown = 0;             // 已出現的字數（小數：累積時間用）
    double pauseTimer = 0;         // 標點停頓剩下的秒數
    double speed = 30;
};
