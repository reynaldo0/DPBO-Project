
#include "Table.h"

Table::Table()
{
    width = 820.0f;
    height = 440.0f;
    railThickness = 30.0f;
    pocketRadius = 20.0f;
}

void Table::draw(sf::RenderWindow& window)
{
    // Bagian luar meja
    sf::RectangleShape outerTable(
        sf::Vector2f(width, height)
    );

    outerTable.setPosition(90.0f, 120.0f);
    outerTable.setFillColor(sf::Color(105, 61, 35));

    window.draw(outerTable);

    // Permukaan meja
    sf::RectangleShape playingSurface(
        sf::Vector2f(
            width - (railThickness * 2),
            height - (railThickness * 2)
        )
    );

    playingSurface.setPosition(
        90.0f + railThickness,
        120.0f + railThickness
    );

    playingSurface.setFillColor(sf::Color(24, 115, 70));

    window.draw(playingSurface);

    // Menggambar enam pocket
    drawPockets(window);
}

void Table::drawPockets(sf::RenderWindow& window)
{
    float left = 90.0f + railThickness;
    float top = 120.0f + railThickness;

    float right = 90.0f + width - railThickness;
    float bottom = 120.0f + height - railThickness;

    float centerX = (left + right) / 2.0f;

    // Ukuran pocket
    float radius = pocketRadius;

    sf::CircleShape pocket(radius);
    pocket.setOrigin(radius, radius);
    pocket.setFillColor(sf::Color(5, 5, 5));

    // Baris atas: 3 pocket
    pocket.setPosition(left, top);
    window.draw(pocket);

    pocket.setPosition(centerX, top);
    window.draw(pocket);

    pocket.setPosition(right, top);
    window.draw(pocket);

    // Baris bawah: 3 pocket
    pocket.setPosition(left, bottom);
    window.draw(pocket);

    pocket.setPosition(centerX, bottom);
    window.draw(pocket);

    pocket.setPosition(right, bottom);
    window.draw(pocket);
}

sf::FloatRect Table::getBounds() const
{
    return sf::FloatRect(
        90.0f + railThickness,
        120.0f + railThickness,
        width - (railThickness * 2),
        height - (railThickness * 2)
    );
}

