
#include "Menu.h"

Menu::Menu(sf::Font& font)
{
    // Judul permainan
    titleText.setFont(font);
    titleText.setString("BILLIARD GAME");
    titleText.setCharacterSize(48);
    titleText.setStyle(sf::Text::Bold);
    titleText.setFillColor(sf::Color::White);
    titleText.setPosition(300.0f, 150.0f);

    // Tombol Play
    playButton.setSize(sf::Vector2f(220.0f, 60.0f));
    playButton.setPosition(390.0f, 300.0f);
    playButton.setFillColor(sf::Color(35, 145, 90));

    playText.setFont(font);
    playText.setString("PLAY");
    playText.setCharacterSize(24);
    playText.setFillColor(sf::Color::White);
    playText.setPosition(470.0f, 315.0f);

    // Tombol Exit
    exitButton.setSize(sf::Vector2f(220.0f, 60.0f));
    exitButton.setPosition(390.0f, 390.0f);
    exitButton.setFillColor(sf::Color(170, 55, 55));

    exitText.setFont(font);
    exitText.setString("EXIT");
    exitText.setCharacterSize(24);
    exitText.setFillColor(sf::Color::White);
    exitText.setPosition(475.0f, 405.0f);
}

void Menu::draw(
    sf::RenderWindow& window,
    sf::Vector2f mousePosition
)
{
    updateHover(mousePosition);

    window.draw(titleText);
    window.draw(playButton);
    window.draw(playText);
    window.draw(exitButton);
    window.draw(exitText);
}

void Menu::updateHover(sf::Vector2f mousePosition)
{
    if (playButton.getGlobalBounds().contains(mousePosition))
    {
        playButton.setFillColor(sf::Color(50, 190, 110));
    }
    else
    {
        playButton.setFillColor(sf::Color(35, 145, 90));
    }

    if (exitButton.getGlobalBounds().contains(mousePosition))
    {
        exitButton.setFillColor(sf::Color(210, 75, 75));
    }
    else
    {
        exitButton.setFillColor(sf::Color(170, 55, 55));
    }
}

int Menu::handleClick(sf::Vector2f mousePosition)
{
    if (playButton.getGlobalBounds().contains(mousePosition))
    {
        return 1;
    }

    if (exitButton.getGlobalBounds().contains(mousePosition))
    {
        return 2;
    }

    return 0;
}

