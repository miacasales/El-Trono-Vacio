#pragma once

#include <string>
#include <vector>

struct Choice {
    std::string text;
    std::string nextNodeId;
    int affinityIndex = -1;
    int affinityDelta = 0;
    int lightDelta = 0;
    int furyDelta = 0;
    std::string flagToSet;
};

struct DialogueNode {
    std::string id;
    std::string speaker;
    std::string text;
    std::string background;
    std::string sprite;
    std::string expression;
    std::string nextNodeId;
    std::string bgm;
    std::string sfx;
    bool isPropheticDream = false;
    std::vector<Choice> choices;
};