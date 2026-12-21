#pragma once

#include <allegro5/allegro_font.h>

#include <map>
#include <string>
#include <vector>

// 劇本中的一個指令，例如：
//   SAY W happy @s1_win      → op = "SAY", args = {"W", "happy"}, text = "@s1_win"
//   BG images/x.png dim      → op = "BG",  args = {"images/x.png", "dim"}, text = ""
struct StoryCommand {
    std::string op;
    std::vector<std::string> args;
    std::string text;
    int lineNumber = 0;   // 在 scenes.txt 的第幾行（出錯時印出來）
};

// 讀劇本資料檔（計畫 012）。C++ 只負責「播放」，台詞都在資料檔裡，改台詞不用重新編譯。
//
// scenes.txt：一行一個指令，# 開頭是註解，空行略過。
//   SCENE <id>                    開始一個新場景，之後的指令都屬於它
//   其他指令：第一個字是指令名稱，後面用空白分開的是參數；
//   有「文字」的指令，參數個數固定，剩下的整段（可以含空白）都是文字：
//     SAY <誰> <表情> <文字>       → 2 個參數 + 文字
//     NAME <誰> <顯示名>           → 1 個參數 + 文字
//     NARRATE <文字>、TITLE <文字> → 0 個參數 + 文字
//   其他指令沒有文字，所有字都是參數。
//
// lines.txt：角色專屬台詞，一行一句：
//   student.s1_win = 證明從略——殼是我的。
//
// 檔案是 UTF-8（可以有 BOM），換行可以是 \n 或 \r\n。
class StoryScript {
public:
    // 讀兩個檔案；檔案打不開回傳 false 並在 stderr 印出路徑（不會當機）
    bool load(const std::string& scenesPath, const std::string& linesPath);

    bool hasScene(const std::string& sceneId) const;
    // 找不到場景 → 回傳空的清單，並在 stderr 印出場景 id
    const std::vector<StoryCommand>& commands(const std::string& sceneId) const;

    // 角色專屬台詞；找不到 → "[缺台詞:student.s1_win]"（畫面上看得出來，但不會當機）
    std::string characterLine(const std::string& characterKey, const std::string& lineKey) const;
    // 文字以 '@' 開頭 → 換成說話者的專屬台詞；否則原樣回傳
    std::string resolveText(const std::string& text, const std::string& speakerKey) const;

    // 檢查字型有沒有缺字：所有場景的文字、所有台詞、加上 extraTexts（名牌、提示等）
    // 每個缺的字在 stderr 印一行「缺字 U+XXXX」，回傳缺字的種類數
    int checkGlyphs(ALLEGRO_FONT* font, const std::vector<std::string>& extraTexts) const;

private:
    std::map<std::string, std::vector<StoryCommand>> scenes;
    std::map<std::string, std::string> lines;   // "student.s1_win" → 台詞
};
