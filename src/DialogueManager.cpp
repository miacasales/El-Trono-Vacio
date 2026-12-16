#include "DialogueManager.h"
#include <fstream>
#include <iostream>
#include <nlohmann/json.hpp>

using json = nlohmann::json;

bool DialogueManager::loadFromFile(const std::string& filePath) {
    std::ifstream file(filePath);
    if (!file.is_open()) {
        std::cerr << "[Error] No se pudo abrir el archivo: " << filePath << "\n";
        return false;
    }

    json data;
    try {
        file >> data;
    } catch (const json::parse_error& e) {
        std::cerr << "[Error] JSON invalido en " << filePath << ": " << e.what() << "\n";
        return false;
    }

    nodes.clear();
    currentNodeId = data.value("start_node", "");

    if (currentNodeId.empty()) {
        std::cerr << "[Error] Falta 'start_node' en " << filePath << "\n";
        return false;
    }

    if (!data.contains("nodes") || !data["nodes"].is_array()) {
        std::cerr << "[Error] Falta el arreglo 'nodes' en " << filePath << "\n";
        return false;
    }

    for (const auto& item : data["nodes"]) {
        DialogueNode node;
        node.id = item.value("id", "");

        if (node.id.empty()) {
            std::cerr << "[Error] Se encontro un nodo sin 'id' valido.\n";
            return false;
        }

        node.speaker = item.value("speaker", "");
        node.text = item.value("text", "");
        node.background = item.value("background", "");
        node.sprite = item.value("sprite", "");
        node.expression = item.value("expression", "");
        node.nextNodeId = item.value("next", ""); // Mapeo "next" -> nextNodeId
        node.bgm = item.value("bgm", "");
        node.sfx = item.value("sfx", "");
        node.isPropheticDream = item.value("isPropheticDream", false);

        nodes[node.id] = node;
    }

    if (nodes.find(currentNodeId) == nodes.end()) {
        std::cerr << "[Error] El nodo inicial '" << currentNodeId << "' no existe en 'nodes'.\n";
        return false;
    }

    return true;
}

const DialogueNode* DialogueManager::getCurrentNode() const {
    auto it = nodes.find(currentNodeId);
    if (it == nodes.end()) {
        return nullptr;
    }
    return &it->second;
}

bool DialogueManager::advance() {
    const DialogueNode* current = getCurrentNode();
    if (!current) {
        return false;
    }

    if (current->nextNodeId.empty()) {
        currentNodeId.clear();
        return false;
    }

    if (nodes.find(current->nextNodeId) == nodes.end()) {
        std::cerr << "[Error] El nodo '" << current->id
                  << "' apunta a un 'next' inexistente: '" << current->nextNodeId << "'.\n";
        currentNodeId.clear();
        return false;
    }

    currentNodeId = current->nextNodeId;
    return true;
}

bool DialogueManager::isFinished() const {
    return currentNodeId.empty() || getCurrentNode() == nullptr;
}