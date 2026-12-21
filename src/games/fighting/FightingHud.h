#pragma once

#include "entities/CharacterInfo.h"
#include "ui/CooldownIcon.h"

#include <allegro5/allegro.h>

#include <string>

class PlatformCharacter;
class ResourceManager;

// 對打的畫面資訊：HP 條（含延遲紅條）、能量條、技能格、名牌、勝場蝸牛殼、計時、中央大字幕
// HUD 只負責「畫」，不改任何遊戲狀態；資料由 FightingGame 每幀傳進來
// 計畫 013 M4：改用像素風素材（assets/images/ui/fighting/），P2 的面板是 P1 的水平鏡像
class FightingHud {
public:
    FightingHud();

    // 進入對打時呼叫一次：載入素材。像素風素材缺任何一張就整組不用，退回程式畫的長條
    void loadArt(ResourceManager& res, CharacterId p1, CharacterId p2);
    // 每回合開始呼叫：殘影回到滿血、技能格閃光歸零
    void resetRound();
    // 每幀呼叫：延遲紅條慢慢追上真正的 HP；判斷技能格「冷卻剛好」的那一刻
    void update(double dt, const PlatformCharacter& p1, const PlatformCharacter& p2);

    void draw(ResourceManager& res, const PlatformCharacter& p1, const PlatformCharacter& p2, const int wins[2],
              double timeLeft, bool overtime) const;
    // 中央大字幕（Round 1、Fight!、P1 Wins…）；text 為空就不畫
    void drawBanner(ResourceManager& res, const std::string& text, const std::string& subText) const;

private:
    static constexpr int HEAVY_SLOT = 0;   // 技能格：0 = 重攻擊（大招），1 = 技能
    static constexpr int SKILL_SLOT = 1;

    // 一個玩家的面板。index 0 = P1（左上）；index 1 = P2，整個面板以畫面中線左右鏡像
    // 重攻擊（大招）現在能不能放：冷卻好了而且能量集滿
    static bool isHeavyReady(const PlatformCharacter& p);
    void drawPlayerPanel(ResourceManager& res, const PlatformCharacter& p, int wins, int index) const;
    void drawHpBar(const PlatformCharacter& p, int index) const;
    void drawPortrait(ResourceManager& res, const PlatformCharacter& p, int index) const;
    void drawEnergyBar(const PlatformCharacter& p, int index) const;
    void drawSkillSlots(ResourceManager& res, const PlatformCharacter& p, int index) const;
    void drawNameAndWins(ResourceManager& res, int wins, int index) const;
    void drawTimer(ResourceManager& res, double timeLeft, bool overtime) const;
    void drawOffscreenArrow(const PlatformCharacter& p) const;   // 角色在畫面外時，邊緣的指示箭頭

    // 像素風素材（nullptr = 沒有，改用程式畫法）
    ALLEGRO_BITMAP* hpFrame = nullptr;
    ALLEGRO_BITMAP* hpFill = nullptr;
    ALLEGRO_BITMAP* hpLag = nullptr;
    ALLEGRO_BITMAP* energyFrame = nullptr;
    ALLEGRO_BITMAP* energyFill = nullptr;
    ALLEGRO_BITMAP* energyFull = nullptr;
    ALLEGRO_BITMAP* timerFrame = nullptr;
    ALLEGRO_BITMAP* nameplate = nullptr;
    ALLEGRO_BITMAP* roundShell = nullptr;
    ALLEGRO_BITMAP* slotIcons[2][2] = {{nullptr, nullptr}, {nullptr, nullptr}};   // [玩家][技能格]
    bool pixelArt = false;   // 血條、能量條、計時框、名牌是不是全部都有

    CooldownIcon slotIcon;               // 和搶蝸牛殼共用的技能格元件
    double ghostHp[2] = {0, 0};          // 延遲紅條目前的 HP 值
    double ghostDelay[2] = {0, 0};       // 被打後先停一下才開始減少
    int lastHp[2] = {-1, -1};
    bool lastReady[2][2] = {{true, true}, {true, true}};   // 上一幀能不能用（判斷「剛好可以用」）
    double flashTimer[2][2] = {{0, 0}, {0, 0}};   // 冷卻剛好的閃白剩下幾秒
    double blinkTime = 0;                // 能量集滿時閃爍用
};
