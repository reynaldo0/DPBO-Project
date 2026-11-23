#ifndef TABLE_H
#define TABLE_H

#include <SFML/Graphics.hpp>

class Table
{
private:
    float width;
    float height;
    float railThickness;
    float pocketRadius;

public:
    Table();

    void draw(sf::RenderWindow& window);
    void drawPockets(sf::RenderWindow& window);

    sf::FloatRect getBounds() const;
};

#endif

