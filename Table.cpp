#include "Table.h"
#include "UIHelper.h"

Table::Table()
{
    width = 820.0f;
    height = 440.0f;
    railThickness = 30.0f;
    pocketRadius = 20.0f;
}

void Table::draw(sf::RenderWindow& window)
{
    float tableX = 90.0f;
    float tableY = 120.0f;

    // Bayangan lembut membulat di bawah meja
    UI::drawRoundedRect(
        window,
        tableX - 10.f, tableY - 2.f,
        width + 20.f, height + 24.f,
        24.f,
        sf::Color(0, 0, 0, 55)
    );
    UI::drawRoundedRect(
        window,
        tableX - 4.f, tableY + 2.f,
        width + 8.f, height + 12.f,
        20.f,
        sf::Color(0, 0, 0, 95)
    );

    // Bingkai kayu mahoni luar dengan sudut membulat
    UI::drawRoundedRect(
        window,
        tableX, tableY,
        width, height,
        18.f,
        sf::Color(88, 46, 26),
        3.f,
        sf::Color(44, 22, 12)
    );

    // Kilau halus pada tepi bingkai kayu
    UI::drawRoundedRect(
        window,
        tableX + 5.f, tableY + 5.f,
        width - 10.f, height - 10.f,
        14.f,
        sf::Color::Transparent,
        1.5f,
        sf::Color(145, 86, 52, 120)
    );

    // Permukaan kain hijau (felt) dan bantalan pinggir
    float feltX = tableX + railThickness;
    float feltY = tableY + railThickness;
    float feltW = width - (railThickness * 2.0f);
    float feltH = height - (railThickness * 2.0f);

    sf::RectangleShape playingSurface(sf::Vector2f(feltW, feltH));
    playingSurface.setPosition(feltX, feltY);
    playingSurface.setFillColor(sf::Color(16, 102, 68));
    playingSurface.setOutlineThickness(5.0f);
    playingSurface.setOutlineColor(sf::Color(11, 62, 42));
    window.draw(playingSurface);

    // Efek sorotan lampu meja billiard di tengah kain hijau
    UI::drawSoftGlow(
        window,
        feltX + feltW / 2.f,
        feltY + feltH / 2.f,
        feltH * 0.62f,
        sf::Color(55, 185, 125, 38)
    );

    // Bayangan tipis dari bantalan rail ke permukaan kain
    sf::RectangleShape topShadow(sf::Vector2f(feltW, 8.f));
    topShadow.setPosition(feltX, feltY);
    topShadow.setFillColor(sf::Color(0, 0, 0, 48));
    window.draw(topShadow);

    sf::RectangleShape leftShadow(sf::Vector2f(8.f, feltH));
    leftShadow.setPosition(feltX, feltY);
    leftShadow.setFillColor(sf::Color(0, 0, 0, 40));
    window.draw(leftShadow);

    // Garis batas area break (head string)
    sf::RectangleShape headLine(sf::Vector2f(1.5f, feltH));
    headLine.setPosition(250.0f, feltY);
    headLine.setFillColor(sf::Color(255, 255, 255, 38));
    window.draw(headLine);

    // Titik posisi bola putih & titik susunan segitiga
    sf::CircleShape spot(3.2f, 20);
    spot.setOrigin(3.2f, 3.2f);
    spot.setFillColor(sf::Color(255, 255, 255, 75));

    spot.setPosition(250.0f, feltY + feltH / 2.0f);
    window.draw(spot);

    spot.setPosition(620.0f, feltY + feltH / 2.0f);
    window.draw(spot);

    // Titik berlian (diamond sights) kuningan di bingkai kayu
    sf::CircleShape diamond(3.5f, 4);
    diamond.setOrigin(3.5f, 3.5f);
    diamond.setFillColor(sf::Color(228, 198, 132, 215));

    float topRailY = tableY + railThickness * 0.5f;
    float bottomRailY = tableY + height - railThickness * 0.5f;
    float leftSegment = (feltW / 2.0f) / 4.0f;

    for (int i = 1; i <= 3; i++)
    {
        float xLeft = feltX + leftSegment * i;
        float xRight = feltX + (feltW / 2.0f) + leftSegment * i;

        diamond.setPosition(xLeft, topRailY);
        window.draw(diamond);
        diamond.setPosition(xLeft, bottomRailY);
        window.draw(diamond);

        diamond.setPosition(xRight, topRailY);
        window.draw(diamond);
        diamond.setPosition(xRight, bottomRailY);
        window.draw(diamond);
    }

    float leftRailX = tableX + railThickness * 0.5f;
    float rightRailX = tableX + width - railThickness * 0.5f;
    float sideSegment = feltH / 4.0f;

    for (int i = 1; i <= 3; i++)
    {
        float yPos = feltY + sideSegment * i;

        diamond.setPosition(leftRailX, yPos);
        window.draw(diamond);
        diamond.setPosition(rightRailX, yPos);
        window.draw(diamond);
    }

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

    float positions[6][2] = {
        {left, top},
        {centerX, top},
        {right, top},
        {left, bottom},
        {centerX, bottom},
        {right, bottom}
    };

    for (int i = 0; i < 6; i++)
    {
        // Ring kuningan luar
        sf::CircleShape outerRim(pocketRadius + 5.0f, 32);
        outerRim.setOrigin(pocketRadius + 5.0f, pocketRadius + 5.0f);
        outerRim.setPosition(positions[i][0], positions[i][1]);
        outerRim.setFillColor(sf::Color(115, 82, 40));
        window.draw(outerRim);

        // Ring kuningan terang
        sf::CircleShape rim(pocketRadius + 3.0f, 32);
        rim.setOrigin(pocketRadius + 3.0f, pocketRadius + 3.0f);
        rim.setPosition(positions[i][0], positions[i][1]);
        rim.setFillColor(sf::Color(185, 145, 76));
        window.draw(rim);

        // Lubang pocket utama
        sf::CircleShape pocket(pocketRadius, 32);
        pocket.setOrigin(pocketRadius, pocketRadius);
        pocket.setPosition(positions[i][0], positions[i][1]);
        pocket.setFillColor(sf::Color(12, 15, 18));
        window.draw(pocket);

        // Bagian terdalam lubang agar tampak cekung
        sf::CircleShape innerHole(pocketRadius - 4.0f, 32);
        innerHole.setOrigin(pocketRadius - 4.0f, pocketRadius - 4.0f);
        innerHole.setPosition(positions[i][0], positions[i][1]);
        innerHole.setFillColor(sf::Color(4, 5, 7));
        window.draw(innerHole);
    }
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
