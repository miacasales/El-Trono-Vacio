
#pragma once

#include <string>
#include <vector>
#include <optional>

// Representa una opción que puede elegir el jugador.
struct Choice
{
    std::string text;
    std::string nextNodeId;

    // Afinidades (las utilizaremos en la Fase 2)
    int affinityIndex = -1;
    int affinityDelta = 0;

    int lightDelta = 0;
    int furyDelta = 0;

    std::string flagToSet;
};

// Representa un nodo de diálogo.
struct DialogueNode
{
    // Identificación del nodo
    std::string id;

    // Personaje que habla
    std::string speaker;

    // Texto que se muestra en pantalla
    std::string text;

    // Recursos visuales
    std::string background;
    std::string sprite;
    std::string expression;

    // Navegación
    std::string nextNodeId;

    // Opciones disponibles
    std::vector<Choice> choices;

    // Condiciones opcionales
    std::optional<std::string> requiredFlag;
    std::optional<int> minAffinityIndex;
    std::optional<int> minAffinityValue;
    std::optional<int> act;

    // Recursos de audio
    std::string bgm;
    std::string sfx;

    // Indica si es un sueño profético
    bool isPropheticDream = false;
};
