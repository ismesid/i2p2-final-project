#pragma once

#include "core/GameSession.h"

#include <vector>

enum class StoryChapter { Prologue, AfterCrown, AfterFighting, Ending, EndingComeback };
enum class StorySpeaker { Narrator, P1, P2, Shell, Winner, Loser };

struct StoryLine {
    StorySpeaker speaker;
    const char* text;
};

std::vector<StoryLine> storyLines(StoryChapter chapter, Outcome outcome);
