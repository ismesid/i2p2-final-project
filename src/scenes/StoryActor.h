#pragma once

#include "entities/CharacterInfo.h"

#include <allegro5/allegro.h>

#include <string>

class ResourceManager;

// 舞台上的姿勢
enum class ActorPose { Idle, Win, Lose, Shell, Back, Front };
// 立繪表情（對應立繪圖的列）
enum class Expression { Normal = 0, Happy = 1, Upset = 2 };
// 頭上的情緒符號
enum class Emote { None, Exclaim, Question, Sweat, Anger, Note, Dots };

// 劇情舞台上的一個角色（計畫 012）——抽象父類別
//
// 父類別負責「所有角色都一樣」的部分：站位、走進走出、說話彈跳、跳一下、抖動、
// 呼吸、情緒符號、立繪的對嘴與眨眼計時。
// 子類別只回答「我要畫哪一張圖」（多型）：
//   PlayerActor：玩家角色，用對打的 fight_* 影格與 walk_* 影格
//   KaoActor：校長高維園，只有 walk_* 影格，另外支援背對畫面
class StoryActor {
public:
    static constexpr float FEET_Y = 505;     // 腳底的 y（對話框從 530 開始，不能被擋住）
    static constexpr float STAGE_SCALE = 1.8f;

    StoryActor(std::string characterKey, std::string displayName, float homeX);
    virtual ~StoryActor() = default;

    // ── 舞台動作 ──
    void enter(int fromSide, bool edge, bool instant);   // fromSide：-1 從左、+1 從右
    void exitTo(int side, bool fast);                     // side：-1 往左、+1 往右
    void moveTo(float targetX);
    void hide();
    void setPose(ActorPose newPose);
    void setSilhouette(bool on);
    void shake();
    void hop();
    void showEmote(Emote kind);
    void finishMovement();             // 快轉：走路直接到終點

    // ── 說話 ──
    void setSpeaking(bool speaking);
    void setExpression(Expression expr);   // 表情改變時立繪彈一下
    void onCharsTyped(int count);          // 每出現一個字：舞台上彈一下
    void setMouthMoving(bool moving);      // 打字中且不是標點 → 嘴巴開合

    void update(double dt);

    // ── 繪製 ──
    void draw(ResourceManager& res, bool dimmed) const;   // 畫在舞台上（受鏡頭影響）
    // 畫立繪：左上角 (x, y)、邊長 size；faceLeft = 立繪朝左（右邊的對話框用）
    void drawPortrait(ResourceManager& res, float x, float y, float size, bool faceLeft) const;

    // ── 查詢 ──
    bool isVisible() const;
    bool isMoving() const;
    float x() const;
    const std::string& key() const;
    const std::string& name() const;
    void setName(const std::string& newName);

    // 子類別提供：打字音效檔、每秒幾個字、對嘴切換間隔
    virtual std::string blipSound() const = 0;
    virtual double textSpeed() const = 0;
    virtual double mouthInterval() const = 0;

protected:
    // 子類別提供：目前在舞台上要畫哪一張圖；flip = 是否水平翻轉
    virtual ALLEGRO_BITMAP* stageFrame(ResourceManager& res, bool& flip) const = 0;
    // 抱殼姿勢時，stageFrame() 給的圖裡是不是已經畫好殼（抱殼圖）；false = 要用程式在胸前補畫殼
    virtual bool frameShowsShell() const { return false; }
    // 子類別提供：沒有新立繪圖（M2）時的暫代立繪；用 src* 指定取圖的範圍
    virtual ALLEGRO_BITMAP* fallbackPortrait(ResourceManager& res, float& sx, float& sy, float& sw,
                                             float& sh) const = 0;

    // 給子類別讀的狀態
    bool isWalking() const;
    int walkDirection() const;     // -1 往左、+1 往右
    int walkFrame() const;         // 走路第幾格（0~3）
    int idleFrame() const;         // 待機第幾格（說話時 0/1 輪播）
    bool facingRight() const;      // 站在畫面左半邊的人面向右
    ActorPose currentPose() const;

private:
    void drawEmote(float cx, float top) const;

    std::string characterKey;
    std::string displayName;
    float homeX;

    // 位置與走路
    bool visible = false;
    float posX;
    float startX = 0;
    float targetX = 0;
    double walkTime = 0;       // 這段走路總秒數
    double walkTimer = 0;      // 已走秒數
    bool hideWhenArrived = false;

    ActorPose pose = ActorPose::Idle;
    bool silhouette = false;

    // 動畫計時
    double clock = 0;          // 一直累加（呼吸、待機輪播）
    double bounceTimer = 0;    // 說話彈跳
    double hopTimer = 0;       // 跳一下
    int hopsLeft = 0;          // 勝利姿勢連跳兩下
    double shakeTimer = 0;
    Emote emote = Emote::None;
    double emoteTimer = 0;

    // 說話與立繪
    bool speaking = false;
    Expression expression = Expression::Normal;
    double popTimer = 0;       // 換表情彈一下
    bool mouthMoving = false;
    bool mouthOpen = false;
    double mouthTimer = 0;
    double blinkTimer = 0;     // 距離下次眨眼
    double blinkLeft = 0;      // 閉眼剩下的秒數
    unsigned randomState;      // 眨眼間隔用的簡單亂數
    bool hasPortraitSheet;     // 有沒有 M2 新立繪（建構時查一次）
};

// 玩家選的角色（Student、Roachy、Bob、Mystery）
class PlayerActor : public StoryActor {
public:
    PlayerActor(CharacterId id, float homeX);

    std::string blipSound() const override;
    double textSpeed() const override;
    double mouthInterval() const override;

protected:
    ALLEGRO_BITMAP* stageFrame(ResourceManager& res, bool& flip) const override;
    bool frameShowsShell() const override;
    ALLEGRO_BITMAP* fallbackPortrait(ResourceManager& res, float& sx, float& sy, float& sw,
                                     float& sh) const override;

private:
    CharacterId characterId;
    bool hasCarryFrames = false;   // 這個角色 16 張 carry_* 抱殼圖是否全部存在（計畫 013 M3）
};

// 校長高維園（素材資料夾 dorm_supervisor，只有四方向走路圖）
class KaoActor : public StoryActor {
public:
    explicit KaoActor(float homeX);

    std::string blipSound() const override;
    double textSpeed() const override;
    double mouthInterval() const override;

protected:
    ALLEGRO_BITMAP* stageFrame(ResourceManager& res, bool& flip) const override;
    ALLEGRO_BITMAP* fallbackPortrait(ResourceManager& res, float& sx, float& sy, float& sw,
                                     float& sh) const override;
};
