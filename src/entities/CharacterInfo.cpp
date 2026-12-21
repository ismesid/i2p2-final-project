#include "entities/CharacterInfo.h"

#include <allegro5/allegro.h>

#include <utility>

CharacterInfo::CharacterInfo(CharacterId id, std::string key, std::string displayName, std::string role,
                             std::string crownSkill, std::string fightSkill)
    : characterId(id),
      keyName(std::move(key)),
      name(std::move(displayName)),
      roleText(std::move(role)),
      crownSkillText(std::move(crownSkill)),
      fightSkillText(std::move(fightSkill)) {}

const CharacterInfo& CharacterInfo::get(CharacterId id) {
    // 資料表（proposal §4）：函式內的 static 陣列，第一次呼叫時建立
    static const CharacterInfo infos[] = {
        CharacterInfo(CharacterId::Student, "student", "Student 學生", "平衡型",
                      "放木牆擋路，撞到者暈眩 1.5 秒", "丟原文書（飛行道具）"),
        CharacterInfo(CharacterId::Roachy, "roachy", "Roachy 蟑螂", "控場型",
                      "蓄力 1 秒後範圍吸人並暈眩", "範圍吸引對手到身邊"),
        CharacterInfo(CharacterId::Bob, "bob", "Bob", "射手型",
                      "5 秒內隱形並可瞬移 2 次", "瞬移到對手背後"),
        CharacterInfo(CharacterId::Mystery, "mystery", "Mystery 神秘人", "突進型",
                      "衝刺 300px，5 秒內可再按回到原位", "高速衝刺攻擊"),
    };
    return infos[toIndex(id)];
}

int CharacterInfo::count() { return 4; }

CharacterId CharacterInfo::fromIndex(int index) {
    switch (index) {
    case 1: return CharacterId::Roachy;
    case 2: return CharacterId::Bob;
    case 3: return CharacterId::Mystery;
    default: return CharacterId::Student;
    }
}

int CharacterInfo::toIndex(CharacterId id) {
    switch (id) {
    case CharacterId::Student: return 0;
    case CharacterId::Roachy: return 1;
    case CharacterId::Bob: return 2;
    case CharacterId::Mystery: return 3;
    }
    return 0;
}

bool CharacterInfo::fromKey(const std::string& key, CharacterId& out) {
    for (int i = 0; i < count(); i++) {
        if (get(fromIndex(i)).key() == key) {
            out = fromIndex(i);
            return true;
        }
    }
    return false;
}

CharacterId CharacterInfo::id() const { return characterId; }
const std::string& CharacterInfo::key() const { return keyName; }
const std::string& CharacterInfo::displayName() const { return name; }
const std::string& CharacterInfo::role() const { return roleText; }
const std::string& CharacterInfo::crownSkill() const { return crownSkillText; }
const std::string& CharacterInfo::fightSkill() const { return fightSkillText; }

std::string CharacterInfo::framePath(const std::string& kind, const std::string& dir, int frame) const {
    return "assets/images/characters/" + keyName + "/" + kind + "_" + dir + "_" + std::to_string(frame) + ".png";
}

bool CharacterInfo::hasAllFrames(const std::string& kind) const {
    const char* dirs[4] = {"up", "down", "left", "right"};
    for (const char* dir : dirs) {
        for (int frame = 0; frame < 4; frame++) {
            if (!al_filename_exists(framePath(kind, dir, frame).c_str())) return false;
        }
    }
    return true;
}

std::string CharacterInfo::portraitPath(bool selected) const {
    return "assets/images/ui/portraits/" + keyName + (selected ? "_selected" : "") + ".png";
}
