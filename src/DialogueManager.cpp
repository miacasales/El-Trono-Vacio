#include "DialogueManager.h"
#include <fstream>
#include <iostream>
#include <nlohmann/json.hpp>

using namespace std;
using json = nlohmann::json;

bool DialogueManager::loadFromFile(const string& filePath) {
    ifstream file(filePath);
    if (!file.is_open()) {
        cerr << "[Error] No se pudo abrir el archivo: " << filePath << "\n";
        return false;
    }

    json data;
    try {
        file >> data;
    } catch (const json::parse_error& e) {
        cerr << "[Error] JSON invalido en " << filePath << ": " << e.what() << "\n";
        return false;
    }

    nodes.clear();
    currentNodeId = data.value("start_node", "");

    if (currentNodeId.empty()) {
        cerr << "[Error] Falta 'start_node' en " << filePath << "\n";
        return false;
    }

    if (!data.contains("nodes") || !data["nodes"].is_array()) {
        cerr << "[Error] Falta el arreglo 'nodes' en " << filePath << "\n";
        return false;
    }

    for (const auto& item : data["nodes"]) {
        DialogueNode node;
        node.id = item.value("id", "");

        if (node.id.empty()) {
            cerr << "[Error] Se encontro un nodo sin 'id' valido.\n";
            return false;
        }

        node.speaker = item.value("speaker", "");
        node.text = item.value("text", "");
        node.background = item.value("background", "");
        node.sprite = item.value("sprite", "");
        node.expression = item.value("expression", "");
        node.nextNodeId = item.value("next", "");
        node.bgm = item.value("bgm", "");
        node.sfx = item.value("sfx", "");
        node.isPropheticDream = item.value("isPropheticDream", false);

        // Leer opciones ramificadas si existen
        if (item.contains("choices") && item["choices"].is_array()) {
            for (const auto& choiceItem : item["choices"]) {
                Choice choice;
                choice.text = choiceItem.value("text", "");
                choice.nextNodeId = choiceItem.value("next", "");
                choice.affinityIndex = choiceItem.value("affinityIndex", -1);
                choice.affinityDelta = choiceItem.value("affinityDelta", 0);
                choice.lightDelta = choiceItem.value("lightDelta", 0);
                choice.furyDelta = choiceItem.value("furyDelta", 0);
                choice.flagToSet = choiceItem.value("flagToSet", "");
                node.choices.push_back(choice);
            }
        }

        nodes[node.id] = node;
    }

    if (nodes.find(currentNodeId) == nodes.end()) {
        cerr << "[Error] El nodo inicial '" << currentNodeId << "' no existe en 'nodes'.\n";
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

    // Si el nodo tiene opciones, no se avanza linealmente; debe elegirse una opción
    if (!current->choices.empty()) {
        return false;
    }

    if (current->nextNodeId.empty()) {
        currentNodeId.clear();
        return false;
    }

    if (nodes.find(current->nextNodeId) == nodes.end()) {
        cerr << "[Error] El nodo '" << current->id
             << "' apunta a un 'next' inexistente: '" << current->nextNodeId << "'.\n";
        currentNodeId.clear();
        return false;
    }

    currentNodeId = current->nextNodeId;
    return true;
}

bool DialogueManager::selectChoice(size_t choiceIndex) {
    const DialogueNode* current = getCurrentNode();
    if (!current || choiceIndex >= current->choices.size()) {
        return false;
    }

    const string& targetId = current->choices[choiceIndex].nextNodeId;
    if (targetId.empty()) {
        currentNodeId.clear();
        return false;
    }

    if (nodes.find(targetId) == nodes.end()) {
        cerr << "[Error] La opcion elegida apunta a un nodo inexistente: '" << targetId << "'.\n";
        currentNodeId.clear();
        return false;
    }

    currentNodeId = targetId;
    return true;
}

bool DialogueManager::isFinished() const {
    return currentNodeId.empty() || getCurrentNode() == nullptr;
}