#include "scenes/StoryScript.h"

#include <iterator>

namespace {
using Speaker = StorySpeaker;

constexpr StoryLine PROLOGUE[] = {
    {Speaker::Narrator, "又到了清大一年一度的宿舍抽籤季。"},
    {Speaker::Narrator, "有人能順利入住，有人卻只能在校外尋找昂貴的租屋。"},
    {Speaker::P1, "拜託！今年一定要抽到宿舍啊！"},
    {Speaker::P2, "再抽不到，我就要睡在圖書館了。"},
    {Speaker::P1, "聽說校園裡有一個神奇的蝸牛殼，只要得到它，就能保證抽中宿舍！"},
    {Speaker::P2, "等等……你說的該不會就是那個吧？"},
    {Speaker::Narrator, "不遠處，一個散發神祕光芒的蝸牛殼出現在兩人面前。"},
    {Speaker::P1, "宿舍是我的！"},
    {Speaker::P2, "想得美！"},
};

constexpr StoryLine AFTER_CROWN[] = {
    {Speaker::Winner, "太好了！今年終於不用煩惱住宿了！"},
    {Speaker::Loser, "等一下！剛剛那場根本不算！"},
    {Speaker::Winner, "輸了就是輸了，你還想怎樣？"},
    {Speaker::Loser, "敢不敢跟我堂堂正正打一場？"},
    {Speaker::Loser, "贏的人才能真正擁有蝸牛殼！"},
    {Speaker::Winner, "好啊！反正宿舍我拿定了！"},
    {Speaker::Narrator, "為了決定蝸牛殼最終的歸屬，兩人展開了決鬥。"},
};

constexpr StoryLine FIGHTING_DECISIVE_START[] = {
    {Speaker::Winner, "哈哈！這下宿舍終於是我的了！"},
    {Speaker::Loser, "完了……難道我真的要去睡成功湖旁邊了嗎？"},
    {Speaker::Narrator, "就在此時，敗者的手機突然響了起來。"},
    {Speaker::Loser, "等等……我收到住宿組的通知了！"},
    {Speaker::Loser, "我居然候補上了！！！"},
    {Speaker::Winner, "什麼！？那我們剛剛到底在打什麼？"},
};

constexpr StoryLine FIGHTING_DRAW_START[] = {
    {Speaker::P1, "打了這麼久，居然還是分不出勝負！"},
    {Speaker::P2, "所以蝸牛殼到底要歸誰？"},
    {Speaker::Narrator, "就在此時，兩人的手機同時響了起來。"},
    {Speaker::P1, "等等……住宿組公布候補結果了！"},
    {Speaker::P2, "我候補上了！你呢？"},
    {Speaker::P1, "我也抽到了！所以我們剛剛到底在打什麼？"},
};

constexpr StoryLine FIGHTING_COMMON[] = {
    {Speaker::Narrator, "就這樣，兩人都順利取得了宿舍入住資格。"},
    {Speaker::Narrator, "然而，由於高維園的預算不足，宿舍的家具與生活物資嚴重短缺。"},
    {Speaker::P1, "等等，為什麼宿舍裡連床墊都沒有？"},
    {Speaker::P2, "聽說剩下的物資都堆在中庭，先搶先贏！"},
    {Speaker::Shell, "看來你們還得再比一場。我就借給你們各十隻搬運精靈吧！"},
    {Speaker::Shell, "三分鐘內，盡可能將物資搬回自己的宿舍！"},
    {Speaker::P1, "至少床墊一定要搶到！"},
    {Speaker::P2, "這次我可不會讓你！"},
};

constexpr StoryLine ENDING[] = {
    {Speaker::Shell, "時間到！宿舍物資爭奪戰正式結束！"},
    {Speaker::Shell, "恭喜勝利者獲得設備完善的宿舍！"},
    {Speaker::Winner, "有床墊、有冷氣，還有自己的書桌！這就是天堂嗎？"},
    {Speaker::Loser, "等等……我的床墊呢？"},
    {Speaker::Loser, "為什麼我的房間連電風扇都沒有！？"},
    {Speaker::Shell, "至少你有抽到宿舍呀！"},
    {Speaker::Loser, "……我明年一定要贏。"},
    {Speaker::Narrator, "就這樣，兩人展開了截然不同的宿舍生活。"},
};

constexpr StoryLine COMEBACK[] = {
    {Speaker::Winner, "前面贏兩場有什麼用？最後住好宿舍的還不是我！"},
    {Speaker::Loser, "早知道就不花那麼多力氣搶蝸牛殼了……"},
};

constexpr StoryLine ENDING_DRAW[] = {
    {Speaker::Shell, "居然是平手！？"},
    {Speaker::P1, "所以……誰可以住比較好的宿舍？"},
    {Speaker::Shell, "既然你們搬到的物資價值一樣，就平均分配吧。"},
    {Speaker::P2, "至少我們都有床墊了。"},
    {Speaker::P1, "也好，明年再戰！"},
    {Speaker::Narrator, "經過一番激烈的爭奪，兩人終於平安入住清大宿舍。"},
};

}  // namespace

std::vector<StoryLine> storyLines(StoryChapter chapter, Outcome outcome) {
    const bool decisive = outcome == Outcome::P1Win || outcome == Outcome::P2Win;
    std::vector<StoryLine> lines;
    switch (chapter) {
    case StoryChapter::Prologue:
        lines.assign(std::begin(PROLOGUE), std::end(PROLOGUE));
        break;
    case StoryChapter::AfterCrown:
        if (decisive) lines.assign(std::begin(AFTER_CROWN), std::end(AFTER_CROWN));
        break;
    case StoryChapter::AfterFighting:
        if (outcome == Outcome::Draw) {
            lines.assign(std::begin(FIGHTING_DRAW_START), std::end(FIGHTING_DRAW_START));
        } else if (decisive) {
            lines.assign(std::begin(FIGHTING_DECISIVE_START), std::end(FIGHTING_DECISIVE_START));
        }
        if (!lines.empty()) lines.insert(lines.end(), std::begin(FIGHTING_COMMON), std::end(FIGHTING_COMMON));
        break;
    case StoryChapter::Ending:
    case StoryChapter::EndingComeback:
        if (outcome == Outcome::Draw) {
            lines.assign(std::begin(ENDING_DRAW), std::end(ENDING_DRAW));
        } else if (decisive) {
            lines.assign(std::begin(ENDING), std::end(ENDING));
            if (chapter == StoryChapter::EndingComeback) {
                lines.insert(lines.end() - 1, std::begin(COMEBACK), std::end(COMEBACK));
            }
        }
        break;
    }

    for (auto& line : lines) {
        if (line.speaker == Speaker::Winner) line.speaker = outcome == Outcome::P1Win ? Speaker::P1 : Speaker::P2;
        if (line.speaker == Speaker::Loser) line.speaker = outcome == Outcome::P1Win ? Speaker::P2 : Speaker::P1;
    }
    return lines;
}
