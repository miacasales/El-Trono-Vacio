#include <SFML/Graphics.hpp>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>
#include "DialogueManager.h"
#include "GameState.h"

using namespace std;

enum class ScreenMode {
    CharacterCreation,
    Dialogue
};

sf::String toUtf8SfString(const string& utf8Text) {
    return sf::String::fromUtf8(utf8Text.begin(), utf8Text.end());
}

string sfStringToUtf8(const sf::String& sfText) {
    auto utf8 = sfText.toUtf8();
    return string(reinterpret_cast<const char*>(utf8.data()), utf8.size());
}

sf::String wrapText(const string& utf8Text, const sf::Font& font, unsigned int characterSize, float maxWidth) {
    istringstream words(utf8Text);
    string word;
    string currentLine;
    string wrappedResult;

    sf::Text measureText;
    measureText.setFont(font);
    measureText.setCharacterSize(characterSize);

    while (words >> word) {
        string testLine = currentLine.empty() ? word : currentLine + " " + word;
        measureText.setString(toUtf8SfString(testLine));

        if (measureText.getLocalBounds().width > maxWidth && !currentLine.empty()) {
            wrappedResult += currentLine + "\n";
            currentLine = word;
        } else {
            currentLine = testLine;
        }
    }
    wrappedResult += currentLine;

    return toUtf8SfString(wrappedResult);
}

int main() {
    GameState gameState;
    ScreenMode currentScreen = ScreenMode::CharacterCreation;

    DialogueManager dialogueManager;
    if (!dialogueManager.loadFromFile("data/dialogues.json")) {
        cerr << "[Error] No se pudo cargar data/dialogues.json\n";
        return 1;
    }

    sf::Font font;
    if (!font.loadFromFile("assets/fonts/georgia.ttf")) {
        cerr << "[Error] No se pudo cargar assets/fonts/georgia.ttf\n";
        return 1;
    }

    sf::RenderWindow window(sf::VideoMode(1280, 720), toUtf8SfString("El Trono Vacío"));
    window.setFramerateLimit(60);

    // =========================================================================
    // UI 1: PANTALLA DE CREACIÓN DE PERSONAJE (NOMBRE Y PRONOMBRES)
    // =========================================================================
    sf::String inputNameSf = toUtf8SfString(gameState.playerName);
    int selectedGenderIndex = 0;

    sf::RectangleShape creationPanel(sf::Vector2f(760.f, 470.f));
    creationPanel.setPosition(260.f, 125.f);
    creationPanel.setFillColor(sf::Color(15, 16, 26, 240));
    creationPanel.setOutlineThickness(2.f);
    creationPanel.setOutlineColor(sf::Color(180, 150, 95));

    sf::Text titleText(toUtf8SfString("Identidad de la Protagonista"), font, 30);
    titleText.setFillColor(sf::Color(235, 200, 125));
    titleText.setPosition(435.f, 155.f);

    sf::Text nameLabel(toUtf8SfString("Nombre (escribe con el teclado):"), font, 20);
    nameLabel.setFillColor(sf::Color(210, 210, 220));
    nameLabel.setPosition(330.f, 225.f);

    sf::RectangleShape nameBox(sf::Vector2f(620.f, 48.f));
    nameBox.setPosition(330.f, 260.f);
    nameBox.setFillColor(sf::Color(25, 27, 42));
    nameBox.setOutlineThickness(2.f);
    nameBox.setOutlineColor(sf::Color(180, 150, 95));

    sf::Text nameInputText(inputNameSf + "_", font, 24);
    nameInputText.setFillColor(sf::Color(245, 245, 250));
    nameInputText.setPosition(348.f, 268.f);

    sf::Text pronounLabel(toUtf8SfString("Pronombres (haz clic o usa teclas 1, 2, 3):"), font, 20);
    pronounLabel.setFillColor(sf::Color(210, 210, 220));
    pronounLabel.setPosition(330.f, 340.f);

    vector<string> pronounLabels = {
        "1. Femenino (ella / -a)",
        "2. Masculino (él / -o)",
        "3. Neutro (elle / -e)"
    };

    vector<sf::RectangleShape> pronounButtons(3);
    vector<sf::Text> pronounTexts(3);

    for (int i = 0; i < 3; ++i) {
        pronounButtons[i].setSize(sf::Vector2f(195.f, 52.f));
        pronounButtons[i].setPosition(330.f + i * 212.f, 380.f);
        pronounButtons[i].setOutlineThickness(2.f);

        pronounTexts[i].setFont(font);
        pronounTexts[i].setString(toUtf8SfString(pronounLabels[i]));
        pronounTexts[i].setCharacterSize(16);
        pronounTexts[i].setPosition(342.f + i * 212.f, 396.f);
    }

    sf::RectangleShape startButton(sf::Vector2f(320.f, 54.f));
    startButton.setPosition(480.f, 485.f);
    startButton.setFillColor(sf::Color(45, 38, 25));
    startButton.setOutlineThickness(2.f);
    startButton.setOutlineColor(sf::Color(235, 200, 125));

    sf::Text startButtonText(toUtf8SfString("Comenzar Aventura [Enter]"), font, 21);
    startButtonText.setFillColor(sf::Color(235, 200, 125));
    startButtonText.setPosition(508.f, 498.f);

    auto refreshCreationUI = [&]() {
        nameInputText.setString(inputNameSf + "_");
        for (int i = 0; i < 3; ++i) {
            if (i == selectedGenderIndex) {
                pronounButtons[i].setFillColor(sf::Color(55, 48, 32));
                pronounButtons[i].setOutlineColor(sf::Color(235, 200, 125));
                pronounTexts[i].setFillColor(sf::Color(235, 200, 125));
            } else {
                pronounButtons[i].setFillColor(sf::Color(25, 27, 42));
                pronounButtons[i].setOutlineColor(sf::Color(100, 105, 130));
                pronounTexts[i].setFillColor(sf::Color(190, 195, 210));
            }
        }
    };

    refreshCreationUI();

    // =========================================================================
    // UI 2: PANTALLA DE DIÁLOGO Y BOTONES DE DECISIÓN
    // =========================================================================
    sf::RectangleShape dialogueBox(sf::Vector2f(1160.f, 190.f));
    dialogueBox.setPosition(60.f, 490.f);
    dialogueBox.setFillColor(sf::Color(15, 16, 26, 235));
    dialogueBox.setOutlineThickness(2.f);
    dialogueBox.setOutlineColor(sf::Color(180, 150, 95));

    sf::RectangleShape speakerBox(sf::Vector2f(260.f, 44.f));
    speakerBox.setPosition(60.f, 446.f);
    speakerBox.setFillColor(sf::Color(28, 30, 48, 245));
    speakerBox.setOutlineThickness(2.f);
    speakerBox.setOutlineColor(sf::Color(180, 150, 95));

    sf::Text speakerText;
    speakerText.setFont(font);
    speakerText.setCharacterSize(24);
    speakerText.setFillColor(sf::Color(235, 200, 125));
    speakerText.setPosition(80.f, 452.f);

    sf::Text dialogueText;
    dialogueText.setFont(font);
    dialogueText.setCharacterSize(24);
    dialogueText.setFillColor(sf::Color(240, 240, 245));
    dialogueText.setLineSpacing(1.3f);
    dialogueText.setPosition(90.f, 515.f);

    sf::Text hintText;
    hintText.setFont(font);
    hintText.setCharacterSize(16);
    hintText.setFillColor(sf::Color(160, 165, 185));
    hintText.setPosition(960.f, 645.f);

    vector<sf::RectangleShape> choiceButtons;
    vector<sf::Text> choiceTexts;

    auto updateDialogueUI = [&]() {
        choiceButtons.clear();
        choiceTexts.clear();

        if (const DialogueNode* node = dialogueManager.getCurrentNode()) {
            speakerText.setString(toUtf8SfString(gameState.formatText(node->speaker)));
            string formattedDialogue = gameState.formatText(node->text);
            dialogueText.setString(wrapText(formattedDialogue, font, 24, 1100.f));

            if (node->choices.empty()) {
                hintText.setString(toUtf8SfString("[Espacio / Enter / Clic] Continuar"));
                hintText.setPosition(960.f, 645.f);
            } else {
                hintText.setString(toUtf8SfString("Elige una opción (Clic o tecla 1-" + to_string(node->choices.size()) + ")"));
                hintText.setPosition(890.f, 645.f);

                float buttonWidth = 860.f;
                float buttonHeight = 52.f;
                float startX = (1280.f - buttonWidth) / 2.f;
                float spacing = 16.f;
                float totalHeight = node->choices.size() * buttonHeight + (node->choices.size() - 1) * spacing;
                float startY = 230.f - (totalHeight / 2.f);

                for (size_t i = 0; i < node->choices.size(); ++i) {
                    sf::RectangleShape btn(sf::Vector2f(buttonWidth, buttonHeight));
                    btn.setPosition(startX, startY + i * (buttonHeight + spacing));
                    btn.setFillColor(sf::Color(22, 24, 38, 240));
                    btn.setOutlineThickness(2.f);
                    btn.setOutlineColor(sf::Color(180, 150, 95));
                    choiceButtons.push_back(btn);

                    string label = to_string(i + 1) + ". " + gameState.formatText(node->choices[i].text);
                    sf::Text txt(toUtf8SfString(label), font, 20);
                    txt.setFillColor(sf::Color(240, 240, 245));
                    txt.setPosition(startX + 24.f, startY + i * (buttonHeight + spacing) + 13.f);
                    choiceTexts.push_back(txt);
                }
            }
        } else {
            speakerText.setString(toUtf8SfString("Sistema"));
            dialogueText.setString(toUtf8SfString("Fin del prólogo de Caronta."));
            hintText.setString(toUtf8SfString("Cierra la ventana para salir"));
            hintText.setPosition(995.f, 645.f);
        }
    };

    auto confirmCharacterCreation = [&]() {
        string finalName = sfStringToUtf8(inputNameSf);
        gameState.playerName = finalName.empty() ? "Alya" : finalName;

        if (selectedGenderIndex == 0) {
            gameState.pronoun = "ella";
            gameState.article = "la";
            gameState.genderEnding = "a";
        } else if (selectedGenderIndex == 1) {
            gameState.pronoun = "él";
            gameState.article = "el";
            gameState.genderEnding = "o";
        } else {
            gameState.pronoun = "elle";
            gameState.article = "le";
            gameState.genderEnding = "e";
        }

        updateDialogueUI();
        currentScreen = ScreenMode::Dialogue;
    };

    // =========================================================================
    // BUCLE PRINCIPAL
    // =========================================================================
    while (window.isOpen()) {
        sf::Event event;
        while (window.pollEvent(event)) {
            if (event.type == sf::Event::Closed) {
                window.close();
            }

            if (currentScreen == ScreenMode::CharacterCreation) {
                if (event.type == sf::Event::TextEntered) {
                    sf::Uint32 unicode = event.text.unicode;
                    if (unicode == 8) {
                        if (!inputNameSf.isEmpty()) {
                            inputNameSf.erase(inputNameSf.getSize() - 1, 1);
                            refreshCreationUI();
                        }
                    } else if (unicode >= 32 && unicode != 127 &&
                               unicode != '1' && unicode != '2' && unicode != '3') {
                        if (inputNameSf.getSize() < 22) {
                            inputNameSf += unicode;
                            refreshCreationUI();
                        }
                    }
                }

                if (event.type == sf::Event::KeyPressed) {
                    if (event.key.code == sf::Keyboard::Num1 || event.key.code == sf::Keyboard::Numpad1) {
                        selectedGenderIndex = 0;
                        refreshCreationUI();
                    } else if (event.key.code == sf::Keyboard::Num2 || event.key.code == sf::Keyboard::Numpad2) {
                        selectedGenderIndex = 1;
                        refreshCreationUI();
                    } else if (event.key.code == sf::Keyboard::Num3 || event.key.code == sf::Keyboard::Numpad3) {
                        selectedGenderIndex = 2;
                        refreshCreationUI();
                    } else if (event.key.code == sf::Keyboard::Return) {
                        confirmCharacterCreation();
                    }
                }

                if (event.type == sf::Event::MouseButtonPressed &&
                    event.mouseButton.button == sf::Mouse::Left) {
                    sf::Vector2f mousePos(static_cast<float>(event.mouseButton.x),
                                          static_cast<float>(event.mouseButton.y));

                    for (int i = 0; i < 3; ++i) {
                        if (pronounButtons[i].getGlobalBounds().contains(mousePos)) {
                            selectedGenderIndex = i;
                            refreshCreationUI();
                        }
                    }

                    if (startButton.getGlobalBounds().contains(mousePos)) {
                        confirmCharacterCreation();
                    }
                }
            } else if (currentScreen == ScreenMode::Dialogue) {
                const DialogueNode* currentNode = dialogueManager.getCurrentNode();
                bool hasChoices = (currentNode != nullptr && !currentNode->choices.empty());

                if (hasChoices) {
                    // Selección por teclado (1..9)
                    if (event.type == sf::Event::KeyPressed) {
                        int choiceIdx = -1;
                        if (event.key.code >= sf::Keyboard::Num1 && event.key.code <= sf::Keyboard::Num9) {
                            choiceIdx = event.key.code - sf::Keyboard::Num1;
                        } else if (event.key.code >= sf::Keyboard::Numpad1 && event.key.code <= sf::Keyboard::Numpad9) {
                            choiceIdx = event.key.code - sf::Keyboard::Numpad1;
                        }

                        if (choiceIdx >= 0 && static_cast<size_t>(choiceIdx) < choiceButtons.size()) {
                            dialogueManager.selectChoice(static_cast<size_t>(choiceIdx));
                            updateDialogueUI();
                        }
                    }

                    // Selección por clic izquierdo
                    if (event.type == sf::Event::MouseButtonPressed &&
                        event.mouseButton.button == sf::Mouse::Left) {
                        sf::Vector2f mousePos(static_cast<float>(event.mouseButton.x),
                                              static_cast<float>(event.mouseButton.y));

                        for (size_t i = 0; i < choiceButtons.size(); ++i) {
                            if (choiceButtons[i].getGlobalBounds().contains(mousePos)) {
                                dialogueManager.selectChoice(i);
                                updateDialogueUI();
                                break;
                            }
                        }
                    }
                } else {
                    // Avance lineal normal
                    bool advanceTriggered = false;
                    if (event.type == sf::Event::KeyPressed &&
                       (event.key.code == sf::Keyboard::Space || event.key.code == sf::Keyboard::Return)) {
                        advanceTriggered = true;
                    } else if (event.type == sf::Event::MouseButtonPressed &&
                               event.mouseButton.button == sf::Mouse::Left) {
                        advanceTriggered = true;
                    }

                    if (advanceTriggered && !dialogueManager.isFinished()) {
                        dialogueManager.advance();
                        updateDialogueUI();
                    }
                }
            }
        }

        // Efecto hover en botones de decisión
        if (currentScreen == ScreenMode::Dialogue && !choiceButtons.empty()) {
            sf::Vector2i pixelPos = sf::Mouse::getPosition(window);
            sf::Vector2f mousePos(static_cast<float>(pixelPos.x), static_cast<float>(pixelPos.y));

            for (size_t i = 0; i < choiceButtons.size(); ++i) {
                if (choiceButtons[i].getGlobalBounds().contains(mousePos)) {
                    choiceButtons[i].setFillColor(sf::Color(55, 48, 32, 245));
                    choiceButtons[i].setOutlineColor(sf::Color(235, 200, 125));
                    choiceTexts[i].setFillColor(sf::Color(235, 200, 125));
                } else {
                    choiceButtons[i].setFillColor(sf::Color(22, 24, 38, 240));
                    choiceButtons[i].setOutlineColor(sf::Color(180, 150, 95));
                    choiceTexts[i].setFillColor(sf::Color(240, 240, 245));
                }
            }
        }

        window.clear(sf::Color(18, 18, 28));

        if (currentScreen == ScreenMode::CharacterCreation) {
            window.draw(creationPanel);
            window.draw(titleText);
            window.draw(nameLabel);
            window.draw(nameBox);
            window.draw(nameInputText);
            window.draw(pronounLabel);
            for (int i = 0; i < 3; ++i) {
                window.draw(pronounButtons[i]);
                window.draw(pronounTexts[i]);
            }
            window.draw(startButton);
            window.draw(startButtonText);
        } else {
            window.draw(dialogueBox);
            window.draw(speakerBox);
            window.draw(speakerText);
            window.draw(dialogueText);
            window.draw(hintText);
            for (size_t i = 0; i < choiceButtons.size(); ++i) {
                window.draw(choiceButtons[i]);
                window.draw(choiceTexts[i]);
            }
        }

        window.display();
    }

    return 0;
}