#pragma once

#include "core/GameSession.h"

#include <string>
#include <vector>

// 一筆排行榜紀錄（一場有勝方的小遊戲）
struct LeaderboardEntry {
    GameId game = GameId::Crown;
    CharacterId winner = CharacterId::Student;
    double seconds = 0;   // 搶蝸牛殼、對打：獲勝用時（越短越好）
    int score = 0;        // 物資爭奪戰：分數（越高越好）
    std::string name;     // 空白時顯示角色名
    static LeaderboardEntry fromResult(const GameResult& result);
    std::string date;     // 例：2026-12-21
};

// 存檔：音量設定（save/settings.txt）與本地排行榜（save/leaderboard.txt）
// 格式是純文字：設定用 key=value，排行榜一行一筆、欄位用 | 分隔（不用第三方 JSON，課程規定）
// 讀不到或格式壞掉 → 用預設值，不當機
class SaveManager {
public:
    static constexpr int TOP_N = 5;   // 排行榜每個分頁顯示幾名

    // readOnly = true（截圖模式）：照常讀檔與計算名次，但永遠不寫入檔案，避免測試污染真實紀錄
    explicit SaveManager(bool readOnly);

    void load();

    // 設定
    double bgmVolume() const;
    double sfxVolume() const;
    void saveSettings(double bgm, double sfx);

    // 排行榜：加入一筆紀錄並存檔；回傳名次（0 = 第 1 名），沒進前 TOP_N 回傳 -1
    int previewRank(const LeaderboardEntry& entry) const;
    int addRecord(LeaderboardEntry entry);
    // 某款遊戲的前 n 名（已排序）
    std::vector<LeaderboardEntry> top(GameId game, int n = TOP_N) const;

    // 「越高越好」還是「越短越好」（物資爭奪戰比分數，其他比時間）
    static bool usesScore(GameId game);
    static std::string todayString();

private:
    void loadSettings();
    void loadLeaderboard();
    void writeLeaderboard() const;
    bool ensureFolder() const;
    // a 排在 b 前面嗎？
    static bool better(const LeaderboardEntry& a, const LeaderboardEntry& b);

    bool readOnly;
    double bgm = 0.6;
    double sfx = 0.8;
    std::vector<LeaderboardEntry> records;
};
