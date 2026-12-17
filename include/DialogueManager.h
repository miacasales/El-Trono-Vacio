#pragma once

#include "DialogueNode.h"
#include "GameState.h"
#include <cstddef>
#include <string>
#include <unordered_map>
#include <vector>

class DialogueManager {
public:
    struct ValidationReport {
        std::vector<std::string> errors;
        std::vector<std::string> warnings;

        bool ok() const {
            return errors.empty();
        }
    };

    bool loadFromFile(const std::string& filePath);
    const DialogueNode* getCurrentNode() const;
    bool advance();
    bool selectChoice(std::size_t choiceIndex);
    bool selectChoice(std::size_t choiceIndex, GameState& state);
    bool isFinished() const;

    ValidationReport validateGraph() const;

private:
    std::unordered_map<std::string, DialogueNode> nodes;
    std::string startNodeId;
    std::string currentNodeId;
};