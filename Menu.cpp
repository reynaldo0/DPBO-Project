#include "Menu.h"

Menu::Menu(sf::Font& gameFont)
    : font(gameFont)
{
    selectedMode = MODE_8BALL;

    // 4 baris pilihan mode di kolom kanan
    float listX = 518.f;
    float listY = 178.f;
    float rowW = 406.f;
    float rowH = 78.f;
    float gap = 14.f;

    for (int i = 0; i < 4; i++)
    {
        modeBounds[i] = sf::FloatRect(
            listX,
            listY + i * (rowH + gap),
            rowW,
            rowH
        );
    }

    // Tombol aksi di kolom kiri
    playBounds = sf::FloatRect(78.f, 434.f, 332.f, 48.f);
    scoreboardBounds = sf::FloatRect(78.f, 496.f, 200.f, 44.f);
    exitBounds = sf::FloatRect(292.f, 496.f, 118.f, 44.f);

    playHovered = false;
    scoreboardHovered = false;
    exitHovered = false;
    hoveredMode = -1;
}

GameMode Menu::getSelectedMode() const
{
    return selectedMode;
}

void Menu::updateHover(sf::Vector2f mousePosition)
{
    playHovered = playBounds.contains(mousePosition);
    scoreboardHovered = scoreboardBounds.contains(mousePosition);
    exitHovered = exitBounds.contains(mousePosition);
    hoveredMode = -1;

    for (int i = 0; i < 4; i++)
    {
        if (modeBounds[i].contains(mousePosition))
        {
            hoveredMode = i;
            break;
        }
    }
}

void Menu::drawRuleSummary(sf::RenderWindow& window)
{
    std::string line1;
    std::string line2;

    if (selectedMode == MODE_8BALL)
    {
        line1 = "Claim Solids (1-7) or Stripes (9-15) after the break.";
        line2 = "Clear your group, then legally sink the 8-ball to win.";
    }
    else if (selectedMode == MODE_9BALL)
    {
        line1 = "Balls 1-9. Always contact the lowest ball on the table first.";
        line2 = "Sink the 9-ball on any legal shot or combination to win.";
    }
    else if (selectedMode == MODE_10BALL)
    {
        line1 = "Balls 1-10. Hit the lowest ball first and call your pocket.";
        line2 = "A 10-ball pocketed on the break is placed back on the spot.";
    }
    else
    {
        line1 = "Balls 1-15 in order. Each ball scores points equal to its number.";
        line2 = "First player to reach 61 points wins the match.";
    }

    sf::Text t1;
    t1.setFont(font);
    t1.setString(line1);
    t1.setCharacterSize(14);
    t1.setFillColor(sf::Color(186, 180, 170));
    t1.setPosition(78.f, 344.f);
    window.draw(t1);

    sf::Text t2;
    t2.setFont(font);
    t2.setString(line2);
    t2.setCharacterSize(14);
    t2.setFillColor(sf::Color(150, 145, 138));
    t2.setPosition(78.f, 368.f);
    window.draw(t2);
}

void Menu::drawModeList(sf::RenderWindow& window)
{
    const char* titles[4] = {
        "8-Ball",
        "9-Ball",
        "10-Ball",
        "15-Ball Rotation"
    };
    const char* subtitles[4] = {
        "Balls 1-15  |  Solids vs Stripes",
        "Balls 1-9   |  Lowest ball first",
        "Balls 1-10  |  Call shot & lowest first",
        "Balls 1-15  |  First to 61 points"
    };
    const int iconNumbers[4] = { 8, 9, 10, 15 };

    sf::Text listHeader;
    listHeader.setFont(font);
    listHeader.setString("GAME MODE");
    listHeader.setCharacterSize(12);
    listHeader.setStyle(sf::Text::Bold);
    listHeader.setFillColor(sf::Color(185, 152, 86));
    listHeader.setPosition(518.f, 146.f);
    window.draw(listHeader);

    for (int i = 0; i < 4; i++)
    {
        bool selected = (static_cast<int>(selectedMode) == i);
        bool hovered = (hoveredMode == i);

        float x = modeBounds[i].left;
        float y = modeBounds[i].top;
        float w = modeBounds[i].width;
        float h = modeBounds[i].height;

        sf::Color fill = selected
            ? sf::Color(44, 41, 37)
            : (hovered ? sf::Color(38, 36, 33) : sf::Color(31, 29, 27));

        sf::Color border = selected
            ? sf::Color(198, 162, 92)
            : (hovered ? sf::Color(86, 80, 72) : sf::Color(52, 49, 45));

        UI::drawRoundedRect(
            window,
            x, y, w, h, 8.f,
            fill,
            selected ? 1.5f : 1.f,
            border
        );

        // Garis aksen kuningan tipis di sisi kiri saat terpilih
        if (selected)
        {
            sf::RectangleShape bar(sf::Vector2f(4.f, h - 18.f));
            bar.setPosition(x + 2.f, y + 9.f);
            bar.setFillColor(sf::Color(208, 170, 94));
            window.draw(bar);
        }

        UI::drawMiniBall(
            window, font,
            x + 42.f, y + h / 2.f,
            17.f, iconNumbers[i], false
        );

        sf::Text title;
        title.setFont(font);
        title.setString(titles[i]);
        title.setCharacterSize(17);
        title.setStyle(sf::Text::Bold);
        title.setFillColor(
            selected ? sf::Color(245, 241, 232) : sf::Color(210, 205, 196)
        );
        title.setPosition(x + 76.f, y + 17.f);
        window.draw(title);

        sf::Text sub;
        sub.setFont(font);
        sub.setString(subtitles[i]);
        sub.setCharacterSize(12);
        sub.setFillColor(
            selected ? sf::Color(185, 165, 125) : sf::Color(135, 130, 122)
        );
        sub.setPosition(x + 76.f, y + 44.f);
        window.draw(sub);
    }
}

void Menu::draw(
    sf::RenderWindow& window,
    sf::Vector2f mousePosition
)
{
    updateHover(mousePosition);

    // Latar belakang gelap hangat yang tenang dan fokus
    UI::drawGradientRect(
        window,
        0.f, 0.f, 1000.f, 700.f,
        sf::Color(26, 24, 22),
        sf::Color(18, 17, 16)
    );

    // Bingkai tipis di tepi layar
    sf::RectangleShape frame(sf::Vector2f(944.f, 644.f));
    frame.setPosition(28.f, 28.f);
    frame.setFillColor(sf::Color::Transparent);
    frame.setOutlineThickness(1.f);
    frame.setOutlineColor(sf::Color(50, 47, 43));
    window.draw(frame);

    // Garis pemisah vertikal tipis antar dua kolom
    sf::RectangleShape colDivider(sf::Vector2f(1.f, 480.f));
    colDivider.setPosition(474.f, 110.f);
    colDivider.setFillColor(sf::Color(48, 45, 41));
    window.draw(colDivider);

    // Kolom Kiri: Judul, deskripsi mode, dan tombol aksi
    sf::Text kicker;
    kicker.setFont(font);
    kicker.setString("LOCAL 2-PLAYER");
    kicker.setCharacterSize(12);
    kicker.setStyle(sf::Text::Bold);
    kicker.setFillColor(sf::Color(198, 162, 92));
    kicker.setPosition(78.f, 166.f);
    window.draw(kicker);

    sf::Text title;
    title.setFont(font);
    title.setString("BILLIARD");
    title.setCharacterSize(54);
    title.setStyle(sf::Text::Bold);
    title.setFillColor(sf::Color(244, 240, 232));
    title.setPosition(75.f, 186.f);
    window.draw(title);

    sf::Text edition;
    edition.setFont(font);
    edition.setString("Classic 2D Table Rules");
    edition.setCharacterSize(16);
    edition.setFillColor(sf::Color(145, 140, 132));
    edition.setPosition(78.f, 254.f);
    window.draw(edition);

    // Garis aksen kuningan singkat
    sf::RectangleShape ruleLine(sf::Vector2f(54.f, 2.5f));
    ruleLine.setPosition(78.f, 304.f);
    ruleLine.setFillColor(sf::Color(198, 162, 92));
    window.draw(ruleLine);

    drawRuleSummary(window);

    // Tombol Play Match (hijau kain meja biliar)
    sf::Color playFill = playHovered
        ? sf::Color(36, 134, 88)
        : sf::Color(28, 112, 74);

    UI::drawRoundedRect(
        window,
        playBounds.left, playBounds.top,
        playBounds.width, playBounds.height,
        8.f,
        playFill,
        1.f,
        sf::Color(68, 162, 115)
    );

    sf::Text playText;
    playText.setFont(font);
    playText.setString("Play Match");
    playText.setCharacterSize(16);
    playText.setStyle(sf::Text::Bold);
    playText.setFillColor(sf::Color(248, 248, 246));
    UI::centerText(
        playText,
        playBounds.left + playBounds.width / 2.f,
        playBounds.top + playBounds.height / 2.f - 1.f
    );
    window.draw(playText);

    // Tombol Scoreboard (matte dengan border kuningan saat hover)
    sf::Color scoreFill = scoreboardHovered
        ? sf::Color(46, 43, 39)
        : sf::Color(34, 32, 30);

    UI::drawRoundedRect(
        window,
        scoreboardBounds.left, scoreboardBounds.top,
        scoreboardBounds.width, scoreboardBounds.height,
        8.f,
        scoreFill,
        1.f,
        scoreboardHovered ? sf::Color(198, 162, 92) : sf::Color(66, 62, 57)
    );

    sf::Text scoreText;
    scoreText.setFont(font);
    scoreText.setString("Scoreboard");
    scoreText.setCharacterSize(15);
    scoreText.setStyle(sf::Text::Bold);
    scoreText.setFillColor(
        scoreboardHovered ? sf::Color(235, 204, 132) : sf::Color(218, 212, 204)
    );
    UI::centerText(
        scoreText,
        scoreboardBounds.left + scoreboardBounds.width / 2.f,
        scoreboardBounds.top + scoreboardBounds.height / 2.f - 1.f
    );
    window.draw(scoreText);

    // Tombol Exit (sederhana dan bersih)
    sf::Color exitFill = exitHovered
        ? sf::Color(54, 46, 44)
        : sf::Color(34, 32, 30);

    UI::drawRoundedRect(
        window,
        exitBounds.left, exitBounds.top,
        exitBounds.width, exitBounds.height,
        8.f,
        exitFill,
        1.f,
        exitHovered ? sf::Color(150, 88, 84) : sf::Color(66, 62, 57)
    );

    sf::Text exitText;
    exitText.setFont(font);
    exitText.setString("Exit");
    exitText.setCharacterSize(15);
    exitText.setStyle(sf::Text::Bold);
    exitText.setFillColor(sf::Color(212, 206, 198));
    UI::centerText(
        exitText,
        exitBounds.left + exitBounds.width / 2.f,
        exitBounds.top + exitBounds.height / 2.f - 1.f
    );
    window.draw(exitText);

    // Catatan kontrol minimalis di kiri bawah
    sf::Text controls;
    controls.setFont(font);
    controls.setString("Drag: Aim & Shoot   |   R: Restart   |   ESC: Menu");
    controls.setCharacterSize(12);
    controls.setFillColor(sf::Color(112, 108, 102));
    controls.setPosition(78.f, 598.f);
    window.draw(controls);

    // Kolom Kanan: Daftar 4 mode biliar
    drawModeList(window);
}

int Menu::handleClick(sf::Vector2f mousePosition)
{
    for (int i = 0; i < 4; i++)
    {
        if (modeBounds[i].contains(mousePosition))
        {
            selectedMode = static_cast<GameMode>(i);
            return 0;
        }
    }

    if (playBounds.contains(mousePosition))
    {
        return 1;
    }

    if (exitBounds.contains(mousePosition))
    {
        return 2;
    }

    if (scoreboardBounds.contains(mousePosition))
    {
        return 3;
    }

    return 0;
}
