#include "core/SaveManager.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <sstream>

namespace {
const char* SAVE_DIR = "save";
const char* SETTINGS_FILE = "save/settings.txt";
const char* LEADERBOARD_FILE = "save/leaderboard.txt";
const int KEEP_PER_GAME = 20;   // 檔案裡每款遊戲最多留幾筆（畫面只顯示前 5）

std::string gameKey(GameId game) {
    switch (game) {
    case GameId::Crown: return "crown";
    case GameId::Fighting: return "fighting";
    case GameId::Dandori: return "supply";
    }
    return "crown";
}

bool gameFromKey(const std::string& key, GameId& out) {
    if (key == "crown") out = GameId::Crown;
    else if (key == "fighting") out = GameId::Fighting;
    else if (key == "supply") out = GameId::Dandori;
    else return false;
    return true;
}

// 把一行用 | 切開
std::vector<std::string> split(const std::string& line) {
    std::vector<std::string> parts;
    std::stringstream ss(line);
    std::string part;
    while (std::getline(ss, part, '|')) parts.push_back(part);
    return parts;
}

double clamp01(double v) { return std::clamp(v, 0.0, 1.0); }

// 把文字轉成數字；整段都是合法的有限數字才回傳 true（"abc"、空字串、"1.2x"、"nan" 都算失敗）
bool parseNumber(const std::string& text, double& out) {
    if (text.empty()) return false;
    char* end = nullptr;
    out = std::strtod(text.c_str(), &end);
    return end != text.c_str() && *end == '\0' && std::isfinite(out);   // nan、inf 也算壞資料
}
}  // namespace

SaveManager::SaveManager(bool readOnly) : readOnly(readOnly) {}

void SaveManager::load() {
    loadSettings();
    loadLeaderboard();
}

void SaveManager::loadSettings() {
    std::ifstream in(SETTINGS_FILE);
    std::string line;
    while (std::getline(in, line)) {
        size_t eq = line.find('=');
        if (eq == std::string::npos) continue;
        std::string key = line.substr(0, eq);
        // 數字壞掉就跳過這行，保留預設值（不會變成 0% 靜音）；超出範圍就夾在 0~1 之間
        double value = 0;
        if (!parseNumber(line.substr(eq + 1), value)) continue;
        if (key == "bgm") bgm = clamp01(value);
        if (key == "sfx") sfx = clamp01(value);
    }
}

void SaveManager::loadLeaderboard() {
    records.clear();
    std::ifstream in(LEADERBOARD_FILE);
    std::string line;
    while (std::getline(in, line)) {
        // 一行：遊戲|勝方角色|用時|分數|日期，欄位不對就跳過這行
        std::vector<std::string> parts = split(line);
        if (parts.size() != 5 && parts.size() != 6) continue;
        LeaderboardEntry e;
        if (!gameFromKey(parts[0], e.game)) continue;
        if (!CharacterInfo::fromKey(parts[1], e.winner)) continue;
        double score = 0;
        if (!parseNumber(parts[2], e.seconds) || !parseNumber(parts[3], score)) continue;
        e.score = static_cast<int>(score);
        e.date = parts[4];
        if (parts.size() == 6) e.name = parts[5];
        // 不合理的紀錄（用時 ≤ 0 會永遠排第 1）也跳過
        if (usesScore(e.game) ? e.score < 0 : e.seconds <= 0) continue;
        records.push_back(e);
    }
}

double SaveManager::bgmVolume() const { return bgm; }
double SaveManager::sfxVolume() const { return sfx; }

bool SaveManager::ensureFolder() const {
    std::error_code ec;   // 用 error_code 版本：失敗時不丟例外
    std::filesystem::create_directories(SAVE_DIR, ec);
    return !ec;
}

void SaveManager::saveSettings(double newBgm, double newSfx) {
    bgm = clamp01(newBgm);
    sfx = clamp01(newSfx);
    if (readOnly || !ensureFolder()) return;
    std::ofstream out(SETTINGS_FILE);
    out << "bgm=" << bgm << "\n" << "sfx=" << sfx << "\n";
}

bool SaveManager::usesScore(GameId game) { return game == GameId::Dandori; }

bool SaveManager::better(const LeaderboardEntry& a, const LeaderboardEntry& b) {
    if (usesScore(a.game)) return a.score > b.score;
    return a.seconds < b.seconds;
}

LeaderboardEntry LeaderboardEntry::fromResult(const GameResult& result) {
    LeaderboardEntry entry;
    entry.game = result.game;
    entry.winner = result.outcome == Outcome::P2Win ? result.p2Char : result.p1Char;
    entry.seconds = result.elapsedSeconds;
    entry.score = result.score;
    return entry;
}

int SaveManager::previewRank(const LeaderboardEntry& entry) const {
    // 名次 = 同款遊戲中「不比新紀錄差」的筆數（同分時舊紀錄排前面）
    int rank = 0;
    for (const LeaderboardEntry& e : records) {
        if (e.game == entry.game && !better(entry, e)) rank++;
    }
    return rank < TOP_N ? rank : -1;
}

int SaveManager::addRecord(LeaderboardEntry entry) {
    const int rank = previewRank(entry);
    if (entry.date.empty()) entry.date = todayString();
    entry.name.erase(std::remove_if(entry.name.begin(), entry.name.end(), [](char c) {
        return c == '|' || c == '\r' || c == '\n';
    }), entry.name.end());
    records.push_back(entry);
    writeLeaderboard();
    return rank;
}

std::vector<LeaderboardEntry> SaveManager::top(GameId game, int n) const {
    std::vector<LeaderboardEntry> list;
    for (const LeaderboardEntry& e : records) {
        if (e.game == game) list.push_back(e);
    }
    // stable_sort：同分時保留加入順序（先達成的排前面）
    std::stable_sort(list.begin(), list.end(), better);
    if (static_cast<int>(list.size()) > n) list.resize(n);
    return list;
}

void SaveManager::writeLeaderboard() const {
    if (readOnly || !ensureFolder()) return;
    std::ofstream out(LEADERBOARD_FILE);
    for (GameId game : {GameId::Crown, GameId::Fighting, GameId::Dandori}) {
        for (const LeaderboardEntry& e : top(game, KEEP_PER_GAME)) {
            out << gameKey(e.game) << '|' << CharacterInfo::get(e.winner).key() << '|' << e.seconds << '|'
                << e.score << '|' << e.date;
            // getline 會略過尾端空欄，未署名時維持舊版五欄。
            if (!e.name.empty()) out << '|' << e.name;
            out << '\n';
        }
    }
}

std::string SaveManager::todayString() {
    std::time_t now = std::time(nullptr);
    std::tm* local = std::localtime(&now);
    char buf[16] = "";
    if (local) std::strftime(buf, sizeof(buf), "%Y-%m-%d", local);
    return buf;
}
