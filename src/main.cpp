#include <SFML/Graphics.hpp>
#include <iostream>
#include "DialogueManager.h"

#ifdef _WIN32
#include <windows.h>
#endif

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
#endif

    DialogueManager dialogueManager;

    if (!dialogueManager.loadFromFile("data/dialogues.json")) {
        std::cerr << "Fallo la carga de dialogos. Cerrando...\n";
        return 1;
    }

    sf::RenderWindow window(sf::VideoMode(1280, 720), "El Trono Vacio");
    window.setFramerateLimit(60);

    auto printCurrentNode = [&]() {
        if (const DialogueNode* node = dialogueManager.getCurrentNode()) {
            std::cout << "[" << node->speaker << "]: " << node->text << "\n";
            std::cout << "  -> Presiona ESPACIO o ENTER en la ventana para avanzar...\n\n";
        } else {
            std::cout << "--- Fin de los 5 dialogos de Caronta ---\n";
        }
    };

    printCurrentNode();

    while (window.isOpen()) {
        sf::Event event;
        while (window.pollEvent(event)) {
            if (event.type == sf::Event::Closed) {
                window.close();
            }

            if (event.type == sf::Event::KeyPressed &&
               (event.key.code == sf::Keyboard::Space || event.key.code == sf::Keyboard::Return)) {
                if (!dialogueManager.isFinished()) {
                    dialogueManager.advance();
                    printCurrentNode();
                }
            }
        }

        window.clear(sf::Color(18, 18, 28));
        window.display();
    }

    return 0;
}