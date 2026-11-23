
#ifndef MENU_H
#define MENU_H

#include <SFML/Graphics.hpp>

class Menu
{
private:
    sf::RectangleShape playButton;
    sf::RectangleShape exitButton;

    sf::Text titleText;
    sf::Text playText;
    sf::Text exitText;

public:
    Menu(sf::Font& font);

    void draw(
        sf::RenderWindow& window,
        sf::Vector2f mousePosition
    );

    int handleClick(sf::Vector2f mousePosition);

    void updateHover(sf::Vector2f mousePosition);
};

#endif

