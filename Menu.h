#ifndef MENU_H
#define MENU_H

#include <SFML/Graphics.hpp>
#include "UIHelper.h"

class Menu
{
private:
    sf::Font& font;

    sf::FloatRect modeBounds[4];
    sf::FloatRect playBounds;
    sf::FloatRect scoreboardBounds;
    sf::FloatRect exitBounds;

    GameMode selectedMode;

    bool playHovered;
    bool scoreboardHovered;
    bool exitHovered;
    int hoveredMode;

    void drawModeList(sf::RenderWindow& window);
    void drawRuleSummary(sf::RenderWindow& window);

public:
    Menu(sf::Font& gameFont);

    void draw(
        sf::RenderWindow& window,
        sf::Vector2f mousePosition
    );

    int handleClick(sf::Vector2f mousePosition);
    void updateHover(sf::Vector2f mousePosition);

    GameMode getSelectedMode() const;
};

#endif
