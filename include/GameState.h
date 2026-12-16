#pragma once
#include <string>

struct GameState {
    std::string playerName = "Viajera";
    std::string pronoun = "ella";      // ella / él / elle
    std::string article = "la";        // la / el / le
    std::string genderEnding = "a";    // a / o / e

    // Reemplaza las etiquetas {nombre}, {pronombre}, {art} y {a} en un texto
    std::string formatText(const std::string& rawText) const {
        std::string result = rawText;

        auto replaceAll = [](std::string& str, const std::string& from, const std::string& to) {
            size_t startPos = 0;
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