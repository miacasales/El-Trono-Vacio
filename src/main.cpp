#include <SFML/Graphics.hpp>
#include <nlohmann/json.hpp>

using json = nlohmann::json;

int main()
{
    json config = R"({
        "titulo": "El Trono Vacio",
        "ancho": 1280,
        "alto": 720
    })"_json;

    sf::RenderWindow window(
        sf::VideoMode(config["ancho"], config["alto"]),
        config["titulo"].get<std::string>()
    );

    window.setFramerateLimit(60);

    while (window.isOpen())
    {
        sf::Event event;
        while (window.pollEvent(event))
        {
            if (event.type == sf::Event::Closed)
            {
                window.close();
            }
        }

        window.clear(sf::Color(18, 18, 28));
        window.display();
    }

    return 0;
}