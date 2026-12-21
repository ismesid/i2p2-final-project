#pragma once

#include <string>

// 4 位可操作角色
enum class CharacterId { Student, Roachy, Bob, Mystery };

// 角色資料表：名稱、素材資料夾、技能說明（三款小遊戲共用）
class CharacterInfo {
public:
    static const CharacterInfo& get(CharacterId id);
    static int count();
    static CharacterId fromIndex(int index);
    static int toIndex(CharacterId id);
    // "student" → CharacterId::Student；找不到回傳 false
    static bool fromKey(const std::string& key, CharacterId& out);

    CharacterId id() const;
    const std::string& key() const;           // 素材資料夾名稱，例 "student"
    const std::string& displayName() const;   // 顯示名稱
    const std::string& role() const;          // 定位（平衡型…）
    const std::string& crownSkill() const;    // 搶蝸牛殼大招說明
    const std::string& fightSkill() const;    // 對打技能說明

    // 行走／大招／抱殼影格路徑：kind = "walk"、"ult" 或 "carry"，dir = "up"/"down"/"left"/"right"，frame = 0~3
    std::string framePath(const std::string& kind, const std::string& dir, int frame) const;
    // 4 方向 × 4 格（共 16 張）的 kind 影格是不是全部都有檔案（計畫 013：抱殼圖 "carry"）
    // ResourceManager 缺檔會回傳洋紅方塊，所以選用新素材之前先用這個確認，缺一張就整組不用
    bool hasAllFrames(const std::string& kind) const;
    std::string portraitPath(bool selected) const;

private:
    CharacterInfo(CharacterId id, std::string key, std::string displayName, std::string role,
                  std::string crownSkill, std::string fightSkill);

    CharacterId characterId;
    std::string keyName;
    std::string name;
    std::string roleText;
    std::string crownSkillText;
    std::string fightSkillText;
};
