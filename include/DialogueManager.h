#pragma once
#include "DialogueNode.h"
#include <string>
#include <unordered_map>

class DialogueManager {
public:
    bool loadFromFile(const std::string& filePath);
    const DialogueNode* getCurrentNode() const;
    bool advance();
    bool isFinished() const;

private:
    std::unordered_map<std::string, DialogueNode> nodes;
    std::string currentNodeId;
};