#pragma once

#include "DialogueNode.h"

#include <cstddef>
#include <string>
#include <unordered_map>
#include <vector>

class DialogueManager
{
public:

    // Resultado de la validación del guion.
    struct ValidationReport
    {
        std::vector<std::string> errors;
        std::vector<std::string> warnings;

        bool ok() const
        {
            return errors.empty();
        }
    };

    bool loadFromFile(const std::string& filePath);

    const DialogueNode* getCurrentNode() const;

    bool advance();

    bool selectChoice(std::size_t choiceIndex);

    bool isFinished() const;

    // NUEVO: valida la estructura del grafo narrativo.
    ValidationReport validateGraph() const;

private:

    // Todos los nodos cargados.
    std::unordered_map<std::string, DialogueNode> nodes;

    // Identificador del primer nodo del guion.
    std::string startNodeId;

    // Identificador del nodo que se está mostrando.
    std::string currentNodeId;
};