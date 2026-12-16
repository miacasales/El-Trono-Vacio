#include <SFML/Graphics.hpp>
#include <iostream>
#include <sstream>
#include <string>
#include "DialogueManager.h"

// Convierte std::string (UTF-8) a sf::String preservando tildes y eñes
sf::String toUtf8SfString(const std::string& utf8Text) {
    return sf::String::fromUtf8(utf8Text.begin(), utf8Text.end());
}

// Ajusta el texto automáticamente al ancho máximo en píxeles de la caja de diálogo
sf::String wrapText(const std::string& utf8Text, const sf::Font& font, unsigned int characterSize, float maxWidth) {
    std::istringstream words(utf8Text);
    std::string word;
    std::string currentLine;
    std::string wrappedResult;

    sf::Text measureText;
    measureText.setFont(font);
    measureText.setCharacterSize(characterSize);

    while (words >> word) {
        std::string testLine = currentLine.empty() ? word : currentLine + " " + word;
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
    DialogueManager dialogueManager;
    if (!dialogueManager.loadFromFile("data/dialogues.json")) {
        std::cerr << "[Error] No se pudo cargar data/dialogues.json\n";
        return 1;
    }

    sf::Font font;
    if (!font.loadFromFile("assets/fonts/georgia.ttf")) {
        std::cerr << "[Error] No se pudo cargar assets/fonts/georgia.ttf\n";
        return 1;
    }

    sf::RenderWindow window(sf::VideoMode(1280, 720), toUtf8SfString("El Trono Vacío"));
    window.setFramerateLimit(60);

    // --- Elementos visuales de la interfaz de diálogo ---
    // Caja principal de diálogo (parte inferior)
    sf::RectangleShape dialogueBox(sf::Vector2f(1160.f, 190.f));
    dialogueBox.setPosition(60.f, 490.f);
    dialogueBox.setFillColor(sf::Color(15, 16, 26, 235));
    dialogueBox.setOutlineThickness(2.f);
    dialogueBox.setOutlineColor(sf::Color(180, 150, 95)); // Borde dorado tenue

    // Caja para el nombre del hablante
    sf::RectangleShape speakerBox(sf::Vector2f(260.f, 44.f));
    speakerBox.setPosition(60.f, 446.f);
    speakerBox.setFillColor(sf::Color(28, 30, 48, 245));
    speakerBox.setOutlineThickness(2.f);
    speakerBox.setOutlineColor(sf::Color(180, 150, 95));

    // Texto del hablante
    sf::Text speakerText;
    speakerText.setFont(font);
    speakerText.setCharacterSize(24);
    speakerText.setFillColor(sf::Color(235, 200, 125));
    speakerText.setPosition(80.f, 452.f);

    // Texto del diálogo
    sf::Text dialogueText;
    dialogueText.setFont(font);
    dialogueText.setCharacterSize(24);
    dialogueText.setFillColor(sf::Color(240, 240, 245));
    dialogueText.setLineSpacing(1.3f);
    dialogueText.setPosition(90.f, 515.f);

    // Indicador de avance en la esquina inferior derecha
    sf::Text hintText;
    hintText.setFont(font);
    hintText.setCharacterSize(16);
    hintText.setFillColor(sf::Color(160, 165, 185));
    hintText.setString(toUtf8SfString("[Espacio / Enter / Clic] Continuar"));
    hintText.setPosition(960.f, 645.f);

    // Actualiza los textos en pantalla según el nodo actual
    auto updateUI = [&]() {
        if (const DialogueNode* node = dialogueManager.getCurrentNode()) {
            speakerText.setString(toUtf8SfString(node->speaker));
            dialogueText.setString(wrapText(node->text, font, 24, 1100.f));
            hintText.setString(toUtf8SfString("[Espacio / Enter / Clic] Continuar"));
        } else {
            speakerText.setString(toUtf8SfString("Sistema"));
            dialogueText.setString(toUtf8SfString("Fin de la escena de prueba de Caronta."));
            hintText.setString(toUtf8SfString("Cierra la ventana para salir"));
        }
    };

    updateUI();

    while (window.isOpen()) {
        sf::Event event;
        while (window.pollEvent(event)) {
            if (event.type == sf::Event::Closed) {
                window.close();
            }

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
                updateUI();
            }
        }

        window.clear(sf::Color(18, 18, 28));
        window.draw(dialogueBox);
        window.draw(speakerBox);
        window.draw(speakerText);
        window.draw(dialogueText);
        window.draw(hintText);
        window.display();
    }

    return 0;
}