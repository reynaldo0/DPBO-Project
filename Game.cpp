
#include "Game.h"
#include <iostream>
#include <cmath>
#include <sstream>

Game::Game()
    : window(
        sf::VideoMode(1000, 700),
        "Billiard Game 2D"
    ),
      menu(font)
{
    state = MENU;

    aiming = false;
    shotInProgress = false;
    targetPocketedThisTurn = false;
    foulThisTurn = false;

    scores[0] = 0;
    scores[1] = 0;
    currentPlayer = 0;
    pocketedCountThisTurn = 0;

    window.setFramerateLimit(60);

    if (!font.loadFromFile("C:/Windows/Fonts/arial.ttf"))
    {
        std::cout << "Font tidak ditemukan!" << std::endl;
        window.close();
        return;
    }

    scoreText.setFont(font);
    scoreText.setCharacterSize(18);
    scoreText.setFillColor(sf::Color::White);

    createBalls();
}

void Game::run()
{
    while (window.isOpen())
    {
        float deltaTime = clock.restart().asSeconds();

        // Mencegah lompatan posisi ketika program sempat tertahan
        if (deltaTime > 0.03f)
        {
            deltaTime = 0.03f;
        }

        processInput();
        update(deltaTime);
        render();
    }
}

void Game::processInput()
{
    sf::Event event;

    while (window.pollEvent(event))
    {
        if (event.type == sf::Event::Closed)
        {
            window.close();
        }

        if (event.type == sf::Event::MouseButtonPressed &&
            event.mouseButton.button == sf::Mouse::Left)
        {
            sf::Vector2f mousePosition =
                window.mapPixelToCoords(
                    sf::Mouse::getPosition(window)
                );

            if (state == MENU)
            {
                int result = menu.handleClick(mousePosition);

                if (result == 1)
                {
                    state = PLAYING;
                }
                else if (result == 2)
                {
                    window.close();
                }
            }
            else if (state == PLAYING)
{
    if (!shotInProgress && allBallsStopped() &&
        !balls.empty())
    {
        if (placingCueBall)
        {
            sf::FloatRect bounds = table.getBounds();

            float radius = balls[0].getRadius();

            bool validPosition =
                mousePosition.x >= bounds.left + radius &&
                mousePosition.x <= bounds.left + bounds.width - radius &&
                mousePosition.y >= bounds.top + radius &&
                mousePosition.y <= bounds.top + bounds.height - radius;

            // Cek agar bola putih tidak menimpa bola lain
            for (size_t i = 1; i < balls.size(); i++)
            {
                float dx = mousePosition.x - balls[i].getPosition().x;
                float dy = mousePosition.y - balls[i].getPosition().y;

                float distance = std::sqrt(dx * dx + dy * dy);

                if (distance < radius + balls[i].getRadius())
                {
                    validPosition = false;
                    break;
                }
            }

            // Cek agar bola putih tidak ditempatkan di lubang
            const float pocketX[3] = {120.f, 500.f, 880.f};
            const float pocketY[2] = {150.f, 530.f};

            for (int row = 0; row < 2; row++)
            {
                for (int col = 0; col < 3; col++)
                {
                    float dx = mousePosition.x - pocketX[col];
                    float dy = mousePosition.y - pocketY[row];

                    float distance = std::sqrt(dx * dx + dy * dy);

                    if (distance < 24.f)
                    {
                        validPosition = false;
                    }
                }
            }

            if (validPosition)
            {
                balls[0].setPosition(
                    mousePosition.x,
                    mousePosition.y
                );

                balls[0].setVelocity(0.f, 0.f);

                placingCueBall = false;
            }
        }
        else
        {
            aiming = true;
            aimPosition = mousePosition;
        }
    }
}
        }

// Restart permainan menggunakan tombol R
if (event.type == sf::Event::KeyPressed &&
    event.key.code == sf::Keyboard::R)
{
    if (state == PLAYING || state == GAME_OVER)
    {
        resetGame();
    }
}
        if (event.type == sf::Event::MouseButtonReleased &&
            event.mouseButton.button == sf::Mouse::Left)
        {
            if (state == PLAYING && aiming && !balls.empty())
            {
                sf::Vector2f cuePosition =
                    balls[0].getPosition();

                sf::Vector2f mousePosition =
                    window.mapPixelToCoords(
                        sf::Mouse::getPosition(window)
                    );

                float dx = cuePosition.x - mousePosition.x;
                float dy = cuePosition.y - mousePosition.y;

                float distance = std::sqrt(dx * dx + dy * dy);

                if (distance > 5.f)
                {
                    float power = distance * 4.f;

                    if (power > 900.f)
                    {
                        power = 900.f;
                    }

                    balls[0].shoot(
                        (dx / distance) * power,
                        (dy / distance) * power
                    );

                    shotInProgress = true;
					targetPocketedThisTurn = false;
					foulThisTurn = false;
					pocketedCountThisTurn = 0;
                }

                aiming = false;
            }
        }

        if (event.type == sf::Event::KeyPressed &&
            event.key.code == sf::Keyboard::Escape)
        {
            if (state == PLAYING)
            {
                state = MENU;
                aiming = false;
            }
            else
            {
                window.close();
            }
        }
    }
}

void Game::update(float deltaTime)
{
    if (state != PLAYING)
    {
        return;
    }

    for (size_t i = 0; i < balls.size(); i++)
    {
        balls[i].update(deltaTime);
    }

    checkPockets();
    checkCollisions();
    checkTableBounds();

    if (shotInProgress && allBallsStopped())
    {
        finishTurn();
    }

    // Permainan selesai jika hanya bola putih tersisa
    if (balls.size() <= 1 &&
    allBallsStopped() &&
    !shotInProgress)
{
    state = GAME_OVER;
}
}

void Game::checkCollisions()
{
    for (size_t i = 0; i < balls.size(); i++)
    {
        for (size_t j = i + 1; j < balls.size(); j++)
        {
            sf::Vector2f pos1 = balls[i].getPosition();
            sf::Vector2f pos2 = balls[j].getPosition();

            float dx = pos2.x - pos1.x;
            float dy = pos2.y - pos1.y;

            float distance = std::sqrt(dx * dx + dy * dy);

            float minDistance =
                balls[i].getRadius() + balls[j].getRadius();

            if (distance < minDistance && distance > 0.001f)
            {
                float nx = dx / distance;
                float ny = dy / distance;

                float overlap = minDistance - distance;

                // Memisahkan kedua bola agar tidak bertumpuk
                balls[i].setPosition(
                    pos1.x - nx * overlap / 2.f,
                    pos1.y - ny * overlap / 2.f
                );

                balls[j].setPosition(
                    pos2.x + nx * overlap / 2.f,
                    pos2.y + ny * overlap / 2.f
                );

                sf::Vector2f v1 = balls[i].getVelocity();
                sf::Vector2f v2 = balls[j].getVelocity();

                float relativeVelocity =
                    (v1.x - v2.x) * nx +
                    (v1.y - v2.y) * ny;

                if (relativeVelocity > 0.f)
                {
                    float impulse = relativeVelocity;

                    balls[i].setVelocity(
                        v1.x - impulse * nx,
                        v1.y - impulse * ny
                    );

                    balls[j].setVelocity(
                        v2.x + impulse * nx,
                        v2.y + impulse * ny
                    );
                }
            }
        }
    }
}

void Game::checkPockets()
{
    const float pocketRadius = 24.f;

    const float pocketX[3] = {120.f, 500.f, 880.f};
    const float pocketY[2] = {150.f, 530.f};

    for (size_t i = 0; i < balls.size();)
    {
        sf::Vector2f pos = balls[i].getPosition();

        bool pocketed = false;

        for (int row = 0; row < 2; row++)
        {
            for (int col = 0; col < 3; col++)
            {
                float dx = pos.x - pocketX[col];
                float dy = pos.y - pocketY[row];

                float distance =
                    std::sqrt(dx * dx + dy * dy);

                if (distance < pocketRadius)
                {
                    pocketed = true;
                    break;
                }
            }

            if (pocketed)
            {
                break;
            }
        }

        if (pocketed)
        {
            if (i == 0)
{
    // Bola putih masuk pocket: foul
    foulThisTurn = true;

    placingCueBall = true;

    // Posisi sementara sebelum pemain memilih posisi baru
    balls[i].setPosition(250.f, 340.f);
    balls[i].setVelocity(0.f, 0.f);

    i++;
}
            else
            {
                // Bola target masuk pocket
				pocketedCountThisTurn++;
				targetPocketedThisTurn = true;
				
				balls.erase(balls.begin() + i);
            }
        }
        else
        {
            i++;
        }
    }
}

void Game::checkTableBounds()
{
    sf::FloatRect bounds = table.getBounds();

    for (size_t i = 0; i < balls.size(); i++)
    {
        sf::Vector2f pos = balls[i].getPosition();
        sf::Vector2f vel = balls[i].getVelocity();

        float radius = balls[i].getRadius();

        float left = bounds.left + radius;
        float right = bounds.left + bounds.width - radius;

        float top = bounds.top + radius;
        float bottom = bounds.top + bounds.height - radius;

        if (pos.x < left)
        {
            balls[i].setPosition(left, pos.y);
            balls[i].setVelocity(
                std::abs(vel.x), vel.y
            );
        }
        else if (pos.x > right)
        {
            balls[i].setPosition(right, pos.y);
            balls[i].setVelocity(
                -std::abs(vel.x), vel.y
            );
        }

        if (pos.y < top)
        {
            balls[i].setPosition(pos.x, top);
            balls[i].setVelocity(
                balls[i].getVelocity().x,
                std::abs(vel.y)
            );
        }
        else if (pos.y > bottom)
        {
            balls[i].setPosition(pos.x, bottom);
            balls[i].setVelocity(
                balls[i].getVelocity().x,
                -std::abs(vel.y)
            );
        }
    }
}

bool Game::allBallsStopped()
{
    for (size_t i = 0; i < balls.size(); i++)
    {
        if (balls[i].isMoving())
        {
            return false;
        }
    }

    return true;
}


void Game::finishTurn()
{
    // Jika tidak terjadi foul, poin diberikan
    if (!foulThisTurn)
    {
        scores[currentPlayer] += pocketedCountThisTurn;
    }

    // Giliran berpindah jika foul
    // atau tidak ada bola target yang masuk
    if (foulThisTurn || !targetPocketedThisTurn)
    {
        currentPlayer = 1 - currentPlayer;
    }

    shotInProgress = false;
    targetPocketedThisTurn = false;
    foulThisTurn = false;
    pocketedCountThisTurn = 0;
}

void Game::render()
{
    window.clear(sf::Color(25, 35, 30));

    if (state == MENU)
    {
        sf::Vector2f mousePosition =
            window.mapPixelToCoords(
                sf::Mouse::getPosition(window)
            );

        menu.draw(window, mousePosition);
    }
    else if (state == PLAYING || state == GAME_OVER)
    {
        table.draw(window);

        for (size_t i = 0; i < balls.size(); i++)
{
    // Sembunyikan bola putih selama pemain memilih posisi
    if (i == 0 && placingCueBall)
    {
        continue;
    }

    balls[i].draw(window);
}
        std::stringstream info;

        info << "Player 1: " << scores[0]
             << "    Player 2: " << scores[1]
             << "    Turn: Player " << currentPlayer + 1;

        scoreText.setString(info.str());
        scoreText.setPosition(300.f, 35.f);

        window.draw(scoreText);
        sf::Text restartInfo;

restartInfo.setFont(font);
restartInfo.setCharacterSize(16);
restartInfo.setFillColor(sf::Color(200, 200, 200));

restartInfo.setString("Press R to Restart Game");
restartInfo.setPosition(390.f, 65.f);

window.draw(restartInfo);
        if (placingCueBall)
{
    sf::Text instruction;

    instruction.setFont(font);
    instruction.setCharacterSize(20);
    instruction.setFillColor(sf::Color::Yellow);

    instruction.setString("FOUL! Click the table to place the cue ball");

    instruction.setPosition(220.f, 75.f);

    window.draw(instruction);
}

        if (aiming && !balls.empty())
        {
            sf::Vector2f cuePosition =
                balls[0].getPosition();

            sf::Vector2f mousePosition =
                window.mapPixelToCoords(
                    sf::Mouse::getPosition(window)
                );

            sf::Vertex line[] =
            {
                sf::Vertex(cuePosition, sf::Color::White),
                sf::Vertex(
                    sf::Vector2f(
                        cuePosition.x +
                        (cuePosition.x - mousePosition.x),

                        cuePosition.y +
                        (cuePosition.y - mousePosition.y)
                    ),
                    sf::Color::Yellow
                )
            };

            window.draw(line, 2, sf::Lines);
        }

        if (state == GAME_OVER)
        {
            sf::Text result;
            result.setFont(font);
            result.setCharacterSize(32);
            result.setFillColor(sf::Color::Yellow);

            if (scores[0] > scores[1])
            {
                result.setString("PLAYER 1 WINS!");
            }
            else if (scores[1] > scores[0])
            {
                result.setString("PLAYER 2 WINS!");
            }
            else
            {
                result.setString("DRAW!");
            }

            result.setPosition(370.f, 600.f);
            window.draw(result);
        }
    }

    window.display();
}

void Game::createBalls()
{
    balls.clear();

    balls.push_back(
        Ball(250.f, 340.f, 12.f, sf::Color::White)
    );

    balls.push_back(Ball(620.f, 340.f, 12.f, sf::Color::Red));
    balls.push_back(Ball(644.f, 328.f, 12.f, sf::Color::Yellow));
    balls.push_back(Ball(644.f, 352.f, 12.f, sf::Color::Blue));

    balls.push_back(Ball(668.f, 316.f, 12.f, sf::Color::Green));
    balls.push_back(Ball(668.f, 340.f, 12.f, sf::Color::Magenta));
    balls.push_back(Ball(668.f, 364.f, 12.f, sf::Color::Cyan));

    balls.push_back(Ball(692.f, 304.f, 12.f, sf::Color(255, 165, 0)));
    balls.push_back(Ball(692.f, 328.f, 12.f, sf::Color(128, 0, 128)));
    balls.push_back(Ball(692.f, 352.f, 12.f, sf::Color(139, 69, 19)));
    balls.push_back(Ball(692.f, 376.f, 12.f, sf::Color(220, 20, 60)));
}


void Game::resetGame()
{
    scores[0] = 0;
    scores[1] = 0;

    currentPlayer = 0;

    aiming = false;
    shotInProgress = false;

    targetPocketedThisTurn = false;
    foulThisTurn = false;
    placingCueBall = false;

    pocketedCountThisTurn = 0;

    createBalls();

    state = PLAYING;
}

