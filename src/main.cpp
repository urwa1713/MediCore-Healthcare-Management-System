#include <SFML/Graphics.hpp>
#include <SFML/Window.hpp>

#include <optional>

int main()
{
    sf::RenderWindow window(
        sf::VideoMode({800, 600}),
        "MediCore - SFML 3.1.0 Setup Verification"
    );
    window.setFramerateLimit(60);

    sf::CircleShape statusIndicator(48.f);
    statusIndicator.setFillColor(sf::Color(46, 204, 113));
    statusIndicator.setPosition({352.f, 252.f});

    while (window.isOpen())
    {
        while (const std::optional event = window.pollEvent())
        {
            if (event->is<sf::Event::Closed>())
            {
                window.close();
            }
        }

        window.clear(sf::Color(24, 34, 48));
        window.draw(statusIndicator);
        window.display();
    }

    return 0;
}
