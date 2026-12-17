#pragma once

#include "DialogueNode.h"
#include <algorithm>
#include <array>
#include <cstddef>
#include <string>
#include <unordered_set>

struct GameState {
    // Índices para los 5 intereses románticos (en el mismo orden que el prólogo)
    enum RouteIndex : std::size_t {
        Death = 0,   // La Muerte
        Angel = 1,   // Ángel
        Wolf = 2,    // Lobo
        Dragon = 3,  // Dragón
        Vampire = 4  // Vampiro
    };

    static constexpr std::size_t kRouteCount = 5;
    static constexpr int kMinStat = 0;
    static constexpr int kMaxStat = 100;

    // Personalización de protagonista
    std::string playerName = "Alya";
    std::string pronoun = "ella";      // ella / él / elle
    std::string article = "la";        // la / el / le
    std::string genderEnding = "a";    // a / o / e

    // Estado narrativo: afinidades (0..100), facciones y banderas
    std::array<int, kRouteCount> affinities = {0, 0, 0, 0, 0};
    int lightAffinity = 0;
    int furyAffinity = 0;
    std::unordered_set<std::string> flags;

    // Modificadores seguros con límites [0, 100]
    void addAffinity(int index, int delta) {
        if (index < 0 || static_cast<std::size_t>(index) >= kRouteCount) {
            return;
        }
        affinities[static_cast<std::size_t>(index)] =
            std::clamp(affinities[static_cast<std::size_t>(index)] + delta, kMinStat, kMaxStat);
    }

    void addLight(int delta) {
        lightAffinity = std::clamp(lightAffinity + delta, kMinStat, kMaxStat);
    }

    void addFury(int delta) {
        furyAffinity = std::clamp(furyAffinity + delta, kMinStat, kMaxStat);
    }

    void setFlag(const std::string& flag) {
        if (!flag.empty()) {
            flags.insert(flag);
        }
    }

    bool hasFlag(const std::string& flag) const {
        return flags.find(flag) != flags.end();
    }

    // Aplica todos los efectos de una elección sobre el estado del juego
    void applyChoice(const Choice& choice) {
        if (choice.affinityIndex >= 0 && choice.affinityDelta != 0) {
            addAffinity(choice.affinityIndex, choice.affinityDelta);
        }
        if (choice.lightDelta != 0) {
            addLight(choice.lightDelta);
        }
        if (choice.furyDelta != 0) {
            addFury(choice.furyDelta);
        }
        if (!choice.flagToSet.empty()) {
            setFlag(choice.flagToSet);
        }
    }

    // Reemplaza las etiquetas {nombre}, {pronombre}, {art} y {a} en un texto
    std::string formatText(const std::string& rawText) const {
        std::string result = rawText;

        auto replaceAll = [](std::string& str, const std::string& from, const std::string& to) {
            std::size_t startPos = 0;
            while ((startPos = str.find(from, startPos)) != std::string::npos) {
                str.replace(startPos, from.length(), to);
                startPos += to.length();
            }
        };

        replaceAll(result, "{nombre}", playerName);
        replaceAll(result, "{pronombre}", pronoun);
        replaceAll(result, "{art}", article);
        replaceAll(result, "{a}", genderEnding);

        return result;
    }
};