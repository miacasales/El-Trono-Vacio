#include "DialogueManager.h"
#include <fstream>
#include <iostream>
#include <nlohmann/json.hpp>
#include <queue>
#include <unordered_set>

using namespace std;
using json = nlohmann::json;

namespace {

DialogueManager::ValidationReport validateNodeMap(
    const unordered_map<string, DialogueNode>& candidateNodes,
    const string& candidateStartId
) {
    DialogueManager::ValidationReport report;

    if (candidateNodes.empty()) {
        report.errors.push_back("El guion no contiene ningun nodo.");
        return report;
    }

    if (candidateStartId.empty()) {
        report.errors.push_back("No se ha definido el nodo inicial.");
        return report;
    }

    if (candidateNodes.find(candidateStartId) == candidateNodes.end()) {
        report.errors.push_back("El nodo inicial '" + candidateStartId + "' no existe.");
        return report;
    }

    for (const auto& entry : candidateNodes) {
        const string& mapId = entry.first;
        const DialogueNode& node = entry.second;

        if (node.id.empty() || node.id != mapId) {
            report.errors.push_back("Identificador inconsistente en el nodo '" + mapId + "'.");
        }

        if (node.speaker.empty()) {
            report.warnings.push_back("El nodo '" + node.id + "' no tiene un hablante definido.");
        }

        if (node.text.empty()) {
            report.warnings.push_back("El nodo '" + node.id + "' tiene texto vacio.");
        }

        if (!node.choices.empty()) {
            if (!node.nextNodeId.empty()) {
                report.errors.push_back(
                    "El nodo '" + node.id + "' no puede tener next y choices simultaneamente."
                );
            }

            for (size_t i = 0; i < node.choices.size(); ++i) {
                const Choice& choice = node.choices[i];

                if (choice.nextNodeId.empty()) {
                    report.errors.push_back(
                        "La opcion " + to_string(i + 1) + " del nodo '" + node.id + "' no tiene destino."
                    );
                    continue;
                }

                if (candidateNodes.find(choice.nextNodeId) == candidateNodes.end()) {
                    report.errors.push_back(
                        "La opcion " + to_string(i + 1) + " del nodo '" + node.id +
                        "' apunta al destino inexistente '" + choice.nextNodeId + "'."
                    );
                }
            }
        } else if (!node.nextNodeId.empty()) {
            if (candidateNodes.find(node.nextNodeId) == candidateNodes.end()) {
                report.errors.push_back(
                    "El nodo '" + node.id + "' apunta al destino inexistente '" + node.nextNodeId + "'."
                );
            }
        }
    }

    queue<string> pending;
    unordered_set<string> visited;

    pending.push(candidateStartId);
    visited.insert(candidateStartId);

    while (!pending.empty()) {
        string currentId = pending.front();
        pending.pop();

        auto currentIt = candidateNodes.find(currentId);
        if (currentIt == candidateNodes.end()) {
            continue;
        }

        const DialogueNode& node = currentIt->second;

        auto visitDestination = [&](const string& destination) {
            if (candidateNodes.find(destination) != candidateNodes.end()) {
                if (visited.insert(destination).second) {
                    pending.push(destination);
                }
            }
        };

        if (!node.choices.empty()) {
            for (const Choice& choice : node.choices) {
                visitDestination(choice.nextNodeId);
            }
        } else if (!node.nextNodeId.empty()) {
            visitDestination(node.nextNodeId);
        }
    }

    for (const auto& entry : candidateNodes) {
        if (visited.find(entry.first) == visited.end()) {
            report.warnings.push_back("El nodo '" + entry.first + "' no es alcanzable desde el inicio.");
        }
    }

    return report;
}

} // namespace

bool DialogueManager::loadFromFile(const string& filePath) {
    ifstream file(filePath);
    if (!file.is_open()) {
        cerr << "[Error] No se pudo abrir el archivo: " << filePath << "\n";
        return false;
    }

    try {
        json data;
        file >> data;

        if (!data.is_object()) {
            cerr << "[Error] La raiz del JSON debe ser un objeto.\n";
            return false;
        }

        string tempStartId = data.value("start_node", "");
        if (tempStartId.empty()) {
            cerr << "[Error] Falta 'start_node' en " << filePath << "\n";
            return false;
        }

        if (!data.contains("nodes") || !data["nodes"].is_array()) {
            cerr << "[Error] Falta el arreglo 'nodes' en " << filePath << "\n";
            return false;
        }

        unordered_map<string, DialogueNode> tempNodes;

        for (const auto& item : data["nodes"]) {
            if (!item.is_object()) {
                cerr << "[Error] Cada elemento de 'nodes' debe ser un objeto.\n";
                return false;
            }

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

            if (item.contains("choices")) {
                if (!item["choices"].is_array()) {
                    cerr << "[Error] 'choices' en el nodo '" << node.id << "' debe ser un arreglo.\n";
                    return false;
                }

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

            // Copiar el identificador antes de mover el nodo.
            const string nodeId = node.id;
            auto [it, inserted] = tempNodes.emplace(nodeId, std::move(node));
            if (!inserted) {
                cerr << "[ERROR] Identificador de nodo duplicado: '" << nodeId << "'.\n";
                return false;
            }
        }

        ValidationReport report = validateNodeMap(tempNodes, tempStartId);

        for (const auto& error : report.errors) {
            cerr << "[ERROR] " << error << "\n";
        }

        for (const auto& warning : report.warnings) {
            cerr << "[WARNING] " << warning << "\n";
        }

        if (!report.ok()) {
            cerr << "[Error] El guion contiene errores estructurales. Se conserva el estado anterior.\n";
            return false;
        }

        nodes = std::move(tempNodes);
        startNodeId = std::move(tempStartId);
        currentNodeId = startNodeId;

        cout << "[OK] Grafo narrativo validado correctamente (" << nodes.size() << " nodos).\n";
        return true;

    } catch (const json::parse_error& e) {
        cerr << "[Error] Error de sintaxis JSON en " << filePath << ": " << e.what() << "\n";
        return false;
    } catch (const json::exception& e) {
        cerr << "[Error] Error de estructura o tipo JSON en " << filePath << ": " << e.what() << "\n";
        return false;
    }
}

DialogueManager::ValidationReport DialogueManager::validateGraph() const {
    return validateNodeMap(nodes, startNodeId);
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
        cerr << "[Error] La opcion elegida en '" << current->id << "' no tiene destino.\n";
        return false;
    }

    if (nodes.find(targetId) == nodes.end()) {
        cerr << "[Error] La opcion elegida apunta a un nodo inexistente: '" << targetId << "'.\n";
        return false;
    }

    currentNodeId = targetId;
    return true;
}

bool DialogueManager::selectChoice(size_t choiceIndex, GameState& state) {
    const DialogueNode* current = getCurrentNode();
    if (!current || choiceIndex >= current->choices.size()) {
        return false;
    }

    const Choice& chosen = current->choices[choiceIndex];
    const string& targetId = chosen.nextNodeId;

    if (targetId.empty()) {
        cerr << "[Error] La opcion elegida en '" << current->id << "' no tiene destino.\n";
        return false;
    }

    if (nodes.find(targetId) == nodes.end()) {
        cerr << "[Error] La opcion elegida apunta a un nodo inexistente: '" << targetId << "'.\n";
        return false;
    }

    // 1. Actualizar GameState solo cuando la transición es válida
    state.applyChoice(chosen);

    // 2. Cambiar de nodo
    currentNodeId = targetId;
    return true;
}

bool DialogueManager::isFinished() const {
    return currentNodeId.empty() || getCurrentNode() == nullptr;
}