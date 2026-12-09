#include "Game.h"
#include <iostream>
#include <cmath>
#include <sstream>
#include <algorithm>

Game::Game()
    : window(
        sf::VideoMode(1000, 700),
        "Billiard 2D",
        sf::Style::Titlebar | sf::Style::Close,
        sf::ContextSettings(0, 0, 8)
    ),
      menu(font)
{
    state = MENU;
    currentMode = MODE_8BALL;

    aiming = false;
    shotInProgress = false;
    foulThisTurn = false;
    placingCueBall = false;
    isBreakShot = true;

    scores[0] = 0;
    scores[1] = 0;
    shotsTaken[0] = 0;
    shotsTaken[1] = 0;
    ballsPocketed[0] = 0;
    ballsPocketed[1] = 0;
    foulsCommitted[0] = 0;
    foulsCommitted[1] = 0;
    currentPlayer = 0;
    winner = -1;

    totalWins[0] = 0;
    totalWins[1] = 0;
    totalDraws = 0;
    showScoreboard = false;

    playerGroup[0] = 0;
    playerGroup[1] = 0;

    firstHitBallNumber = 0;
    lowestBallAtShotStart = 0;
    groupClearedAtShotStart = false;

    calledPocket = -1;
    tenBallPocketIndex = -1;

    playAgainBounds = sf::FloatRect(256.f, 496.f, 154.f, 44.f);
    scoreboardBtnBounds = sf::FloatRect(423.f, 496.f, 154.f, 44.f);
    backMenuBounds = sf::FloatRect(590.f, 496.f, 154.f, 44.f);
    closeScoreboardBounds = sf::FloatRect(425.f, 524.f, 150.f, 42.f);

    resumeBtnBounds = sf::FloatRect(356.f, 304.f, 288.f, 46.f);
    pauseRestartBounds = sf::FloatRect(356.f, 362.f, 288.f, 44.f);
    pauseMenuBounds = sf::FloatRect(356.f, 418.f, 288.f, 44.f);

    window.setFramerateLimit(60);

    // Gunakan font modern Segoe UI, fallback ke Arial jika tidak ada
    if (!font.loadFromFile("C:/Windows/Fonts/segoeui.ttf") &&
        !font.loadFromFile("C:/Windows/Fonts/arial.ttf"))
    {
        std::cout << "Font tidak ditemukan!" << std::endl;
        window.close();
        return;
    }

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

        if (event.type == sf::Event::KeyPressed &&
            event.key.code == sf::Keyboard::M)
        {
            sound.toggleMute();
            continue;
        }

        if (event.type == sf::Event::KeyPressed &&
            event.key.code == sf::Keyboard::B)
        {
            sound.toggleMusic();
            continue;
        }

        if (event.type == sf::Event::KeyPressed &&
            event.key.code == sf::Keyboard::Tab)
        {
            sound.playClick();
            showScoreboard = !showScoreboard;
            if (showScoreboard) aiming = false;
            continue;
        }

        if (event.type == sf::Event::MouseButtonPressed &&
            event.mouseButton.button == sf::Mouse::Left)
        {
            sf::Vector2f mousePosition =
                window.mapPixelToCoords(
                    sf::Mouse::getPosition(window)
                );

            if (showScoreboard)
            {
                if (closeScoreboardBounds.contains(mousePosition))
                {
                    sound.playClick();
                    showScoreboard = false;
                }
                continue;
            }

            if (state == MENU)
            {
                GameMode prevMode = menu.getSelectedMode();
                int result = menu.handleClick(mousePosition);

                if (menu.getSelectedMode() != prevMode)
                {
                    sound.playClick();
                }

                if (result == 1)
                {
                    sound.playClick();
                    currentMode = menu.getSelectedMode();
                    resetGame();
                }
                else if (result == 2)
                {
                    window.close();
                }
                else if (result == 3)
                {
                    sound.playClick();
                    showScoreboard = true;
                }
            }
            else if (state == PAUSED)
            {
                if (resumeBtnBounds.contains(mousePosition))
                {
                    sound.playClick();
                    state = PLAYING;
                }
                else if (pauseRestartBounds.contains(mousePosition))
                {
                    sound.playClick();
                    resetGame();
                }
                else if (pauseMenuBounds.contains(mousePosition))
                {
                    sound.playClick();
                    state = MENU;
                    aiming = false;
                }
            }
            else if (state == GAME_OVER)
            {
                if (playAgainBounds.contains(mousePosition))
                {
                    sound.playClick();
                    resetGame();
                }
                else if (scoreboardBtnBounds.contains(mousePosition))
                {
                    sound.playClick();
                    showScoreboard = true;
                }
                else if (backMenuBounds.contains(mousePosition))
                {
                    sound.playClick();
                    resetGame();
                    state = MENU;
                }
            }
            else if (state == PLAYING)
            {
                if (!shotInProgress && allBallsStopped() && !balls.empty())
                {
                    if (placingCueBall)
                    {
                        if (isValidCuePosition(mousePosition))
                        {
                            balls[0].setPosition(
                                mousePosition.x,
                                mousePosition.y
                            );
                            balls[0].setVelocity(0.f, 0.f);
                            placingCueBall = false;
                            lastNotice = "";
                        }
                    }
                    else
                    {
                        // Di mode 10-Ball, klik langsung pada lubang untuk Call Shot
                        bool clickedPocket = false;
                        if (currentMode == MODE_10BALL)
                        {
                            const float pocketX[3] = {120.f, 500.f, 880.f};
                            const float pocketY[2] = {150.f, 530.f};
                            for (int row = 0; row < 2; row++)
                            {
                                for (int col = 0; col < 3; col++)
                                {
                                    float dx = mousePosition.x - pocketX[col];
                                    float dy = mousePosition.y - pocketY[row];
                                    if (std::sqrt(dx * dx + dy * dy) < 28.f)
                                    {
                                        sound.playClick();
                                        calledPocket = row * 3 + col;
                                        lastNotice = "Called Pocket: " + getPocketName(calledPocket);
                                        clickedPocket = true;
                                    }
                                }
                            }
                        }

                        if (!clickedPocket)
                        {
                            aiming = true;
                            aimPosition = mousePosition;
                        }
                    }
                }
            }
        }

        // Restart permainan menggunakan tombol R
        if (event.type == sf::Event::KeyPressed &&
            event.key.code == sf::Keyboard::R)
        {
            if (!showScoreboard &&
                (state == PLAYING || state == PAUSED || state == GAME_OVER))
            {
                resetGame();
            }
        }

        if (event.type == sf::Event::MouseButtonReleased &&
            event.mouseButton.button == sf::Mouse::Left)
        {
            if (state == PLAYING && aiming && !balls.empty())
            {
                sf::Vector2f cuePosition = balls[0].getPosition();
                sf::Vector2f mousePosition = window.mapPixelToCoords(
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

                    sound.playCueHit(power / 900.f);
                    shotsTaken[currentPlayer]++;
                    shotInProgress = true;
                    foulThisTurn = false;
                    firstHitBallNumber = 0;
                    lowestBallAtShotStart = getLowestBallNumber();
                    groupClearedAtShotStart = (
                        currentMode == MODE_8BALL &&
                        playerGroup[currentPlayer] != 0 &&
                        countGroupBalls(playerGroup[currentPlayer]) == 0
                    );
                    pocketedThisTurn.clear();
                    tenBallPocketIndex = -1;
                    lastNotice = "";
                }

                aiming = false;
            }
        }

        if (event.type == sf::Event::KeyPressed &&
            event.key.code == sf::Keyboard::Escape)
        {
            if (showScoreboard)
            {
                showScoreboard = false;
            }
            else if (state == PLAYING)
            {
                state = PAUSED;
                aiming = false;
            }
            else if (state == PAUSED)
            {
                state = PLAYING;
            }
            else if (state == GAME_OVER)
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
            float minDistance = balls[i].getRadius() + balls[j].getRadius();

            if (distance < minDistance && distance > 0.001f)
            {
                // Catat bola pertama yang disentuh bola putih
                if (i == 0 && firstHitBallNumber == 0)
                {
                    firstHitBallNumber = balls[j].getNumber();
                }

                float nx = dx / distance;
                float ny = dy / distance;
                float overlap = minDistance - distance;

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
                    sound.playBallHit(relativeVelocity);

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
        int pocketIndex = -1;

        for (int row = 0; row < 2; row++)
        {
            for (int col = 0; col < 3; col++)
            {
                float dx = pos.x - pocketX[col];
                float dy = pos.y - pocketY[row];
                if (std::sqrt(dx * dx + dy * dy) < pocketRadius)
                {
                    pocketIndex = row * 3 + col;
                    break;
                }
            }
            if (pocketIndex != -1) break;
        }

        if (pocketIndex != -1)
        {
            if (i == 0)
            {
                // Bola putih masuk pocket: foul
                sound.playFoul();
                foulThisTurn = true;
                placingCueBall = true;
                balls[i].setPosition(250.f, 340.f);
                balls[i].setVelocity(0.f, 0.f);
                i++;
            }
            else
            {
                sound.playPocket();
                int num = balls[i].getNumber();
                pocketedThisTurn.push_back(num);

                if (num == 10)
                {
                    tenBallPocketIndex = pocketIndex;
                }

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
            sound.playRailHit(std::abs(vel.x));
            balls[i].setPosition(left, pos.y);
            balls[i].setVelocity(std::abs(vel.x), vel.y);
        }
        else if (pos.x > right)
        {
            sound.playRailHit(std::abs(vel.x));
            balls[i].setPosition(right, pos.y);
            balls[i].setVelocity(-std::abs(vel.x), vel.y);
        }

        if (pos.y < top)
        {
            sound.playRailHit(std::abs(vel.y));
            balls[i].setPosition(pos.x, top);
            balls[i].setVelocity(balls[i].getVelocity().x, std::abs(vel.y));
        }
        else if (pos.y > bottom)
        {
            sound.playRailHit(std::abs(vel.y));
            balls[i].setPosition(pos.x, bottom);
            balls[i].setVelocity(balls[i].getVelocity().x, -std::abs(vel.y));
        }
    }
}

bool Game::allBallsStopped() const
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

int Game::getLowestBallNumber() const
{
    int lowest = 99;
    for (size_t i = 1; i < balls.size(); i++)
    {
        if (balls[i].getNumber() < lowest)
        {
            lowest = balls[i].getNumber();
        }
    }
    return (lowest == 99) ? 0 : lowest;
}

int Game::countGroupBalls(int group) const
{
    int count = 0;
    for (size_t i = 1; i < balls.size(); i++)
    {
        int num = balls[i].getNumber();
        if (group == 1 && num >= 1 && num <= 7) count++;
        if (group == 2 && num >= 9 && num <= 15) count++;
    }
    return count;
}

bool Game::isLegalFirstHit(int player, int ballNumber) const
{
    if (ballNumber <= 0) return false;

    if (currentMode == MODE_8BALL)
    {
        int group = playerGroup[player];
        if (group == 0)
        {
            // Open table: boleh mengenai bola 1-7 atau 9-15 (bukan bola 8)
            return ballNumber != 8;
        }
        if (countGroupBalls(group) > 0)
        {
            if (group == 1) return (ballNumber >= 1 && ballNumber <= 7);
            if (group == 2) return (ballNumber >= 9 && ballNumber <= 15);
        }
        // Kelompok sendiri sudah habis -> wajib mengenai bola 8
        return ballNumber == 8;
    }

    // Mode 9-Ball, 10-Ball, dan 15-Ball: wajib mengenai bola nomor terkecil
    return ballNumber == getLowestBallNumber();
}

std::vector<int> Game::getTargetBallsForPlayer(int player) const
{
    std::vector<int> targets;

    if (currentMode == MODE_8BALL)
    {
        int group = playerGroup[player];
        for (size_t i = 1; i < balls.size(); i++)
        {
            int num = balls[i].getNumber();
            if (group == 0)
            {
                if (num != 8) targets.push_back(num);
            }
            else if (group == 1)
            {
                if (num >= 1 && num <= 7) targets.push_back(num);
            }
            else if (group == 2)
            {
                if (num >= 9 && num <= 15) targets.push_back(num);
            }
        }

        // Jika kelompok bola sendiri sudah habis, targetnya adalah bola 8
        if (group != 0 && targets.empty())
        {
            for (size_t i = 1; i < balls.size(); i++)
            {
                if (balls[i].getNumber() == 8)
                {
                    targets.push_back(8);
                    break;
                }
            }
        }
    }
    else
    {
        int lowest = getLowestBallNumber();
        if (lowest > 0)
        {
            targets.push_back(lowest);
        }
    }

    std::sort(targets.begin(), targets.end());
    return targets;
}

void Game::spotBall(int ballNumber)
{
    float spotX = 620.f;
    float spotY = 340.f;
    float radius = 12.f;

    // Geser ke kanan sedikit jika titik spot sedang terisi bola lain
    for (int tries = 0; tries < 10; tries++)
    {
        bool clear = true;
        for (size_t i = 0; i < balls.size(); i++)
        {
            float dx = spotX - balls[i].getPosition().x;
            float dy = spotY - balls[i].getPosition().y;
            if (std::sqrt(dx * dx + dy * dy) < radius * 2.1f)
            {
                clear = false;
                break;
            }
        }
        if (clear) break;
        spotX += 26.f;
    }

    balls.push_back(Ball(spotX, spotY, radius, ballNumber));
}

void Game::recordMatchResult(int matchWinner, const std::string& reason)
{
    sound.playWin();

    winner = matchWinner;
    winReason = reason;
    state = GAME_OVER;

    MatchRecord rec;
    rec.mode = getModeName();
    rec.scoreP1 = scores[0];
    rec.scoreP2 = scores[1];
    rec.reason = reason;

    if (matchWinner == 0)
    {
        totalWins[0]++;
        rec.winnerLabel = "Player 1";
    }
    else if (matchWinner == 1)
    {
        totalWins[1]++;
        rec.winnerLabel = "Player 2";
    }
    else
    {
        totalDraws++;
        rec.winnerLabel = "Draw";
    }

    matchHistory.push_back(rec);
}

void Game::finishTurn()
{
    if (currentMode == MODE_8BALL)
    {
        finishTurn8Ball();
    }
    else if (currentMode == MODE_9BALL)
    {
        finishTurn9Ball();
    }
    else if (currentMode == MODE_10BALL)
    {
        finishTurn10Ball();
    }
    else
    {
        finishTurn15Ball();
    }

    isBreakShot = false;
    shotInProgress = false;
    foulThisTurn = false;
    firstHitBallNumber = 0;
    pocketedThisTurn.clear();
    calledPocket = -1;
    tenBallPocketIndex = -1;
}

void Game::finishTurn8Ball()
{
    // Cek pelanggaran sentuhan pertama (kecuali saat break)
    if (!isBreakShot && !foulThisTurn)
    {
        if (firstHitBallNumber == 0)
        {
            foulThisTurn = true;
            lastNotice = "FOUL! Cue ball missed all balls.";
        }
        else
        {
            int group = playerGroup[currentPlayer];
            bool legalHit = false;
            if (group == 0)
            {
                legalHit = (firstHitBallNumber != 8);
            }
            else if (groupClearedAtShotStart)
            {
                legalHit = (firstHitBallNumber == 8);
            }
            else if (group == 1)
            {
                legalHit = (firstHitBallNumber >= 1 && firstHitBallNumber <= 7);
            }
            else if (group == 2)
            {
                legalHit = (firstHitBallNumber >= 9 && firstHitBallNumber <= 15);
            }

            if (!legalHit)
            {
                foulThisTurn = true;
                lastNotice = "FOUL! Wrong first ball hit.";
            }
        }
    }

    bool eightPocketed = false;
    for (size_t i = 0; i < pocketedThisTurn.size(); i++)
    {
        if (pocketedThisTurn[i] == 8) eightPocketed = true;
    }

    // Penentuan menang/kalah jika bola 8 masuk
    if (eightPocketed)
    {
        if (foulThisTurn) foulsCommitted[currentPlayer]++;

        if (!foulThisTurn && !isBreakShot && groupClearedAtShotStart)
        {
            ballsPocketed[currentPlayer] += static_cast<int>(pocketedThisTurn.size());
            recordMatchResult(currentPlayer, "Legally pocketed the 8-Ball!");
        }
        else
        {
            std::string reason = foulThisTurn
                ? "Opponent fouled on the 8-Ball!"
                : "Opponent pocketed the 8-Ball too early!";
            recordMatchResult(1 - currentPlayer, reason);
        }
        return;
    }

    // Penentuan kelompok (Solids / Stripes) setelah break jika masih open table
    if (playerGroup[0] == 0 && !isBreakShot && !foulThisTurn && !pocketedThisTurn.empty())
    {
        int firstBall = pocketedThisTurn[0];
        if (firstBall >= 1 && firstBall <= 7)
        {
            playerGroup[currentPlayer] = 1;
            playerGroup[1 - currentPlayer] = 2;
            std::stringstream ss;
            ss << "Player " << (currentPlayer + 1) << " claimed SOLIDS (1-7)!";
            lastNotice = ss.str();
        }
        else if (firstBall >= 9 && firstBall <= 15)
        {
            playerGroup[currentPlayer] = 2;
            playerGroup[1 - currentPlayer] = 1;
            std::stringstream ss;
            ss << "Player " << (currentPlayer + 1) << " claimed STRIPES (9-15)!";
            lastNotice = ss.str();
        }
    }

    // Perbarui skor (jumlah bola kelompok masing-masing yang sudah masuk)
    if (playerGroup[0] == 1)
    {
        scores[0] = 7 - countGroupBalls(1);
        scores[1] = 7 - countGroupBalls(2);
    }
    else if (playerGroup[0] == 2)
    {
        scores[0] = 7 - countGroupBalls(2);
        scores[1] = 7 - countGroupBalls(1);
    }
    else if (!foulThisTurn)
    {
        scores[currentPlayer] += static_cast<int>(pocketedThisTurn.size());
    }

    // Cek apakah ada bola sah yang masuk agar giliran berlanjut
    bool pocketedOwnBall = false;
    if (!foulThisTurn)
    {
        int group = playerGroup[currentPlayer];
        for (size_t i = 0; i < pocketedThisTurn.size(); i++)
        {
            int num = pocketedThisTurn[i];
            if (group == 0) pocketedOwnBall = true;
            else if (group == 1 && num >= 1 && num <= 7) pocketedOwnBall = true;
            else if (group == 2 && num >= 9 && num <= 15) pocketedOwnBall = true;
        }
    }

    if (foulThisTurn)
    {
        foulsCommitted[currentPlayer]++;
        placingCueBall = true;
        currentPlayer = 1 - currentPlayer;
    }
    else
    {
        ballsPocketed[currentPlayer] += static_cast<int>(pocketedThisTurn.size());
        if (!pocketedOwnBall)
        {
            currentPlayer = 1 - currentPlayer;
        }
    }
}

void Game::finishTurn9Ball()
{
    if (!foulThisTurn && firstHitBallNumber != lowestBallAtShotStart)
    {
        foulThisTurn = true;
        std::stringstream ss;
        ss << "FOUL! Must hit Ball #" << lowestBallAtShotStart << " first.";
        lastNotice = ss.str();
    }

    bool ninePocketed = false;
    for (size_t i = 0; i < pocketedThisTurn.size(); i++)
    {
        if (pocketedThisTurn[i] == 9) ninePocketed = true;
    }

    if (ninePocketed)
    {
        if (!foulThisTurn)
        {
            int count = static_cast<int>(pocketedThisTurn.size());
            scores[currentPlayer] += count;
            ballsPocketed[currentPlayer] += count;
            recordMatchResult(currentPlayer, "Legally pocketed the 9-Ball!");
            return;
        }
        else
        {
            // Bola 9 masuk saat foul -> kembalikan ke spot
            spotBall(9);
            lastNotice = "FOUL! 9-Ball re-spotted.";
        }
    }

    if (!foulThisTurn && !pocketedThisTurn.empty())
    {
        int count = static_cast<int>(pocketedThisTurn.size());
        scores[currentPlayer] += count;
        ballsPocketed[currentPlayer] += count;
    }
    else
    {
        if (foulThisTurn)
        {
            foulsCommitted[currentPlayer]++;
            placingCueBall = true;
        }
        currentPlayer = 1 - currentPlayer;
    }
}

void Game::finishTurn10Ball()
{
    if (!foulThisTurn && firstHitBallNumber != lowestBallAtShotStart)
    {
        foulThisTurn = true;
        std::stringstream ss;
        ss << "FOUL! Must hit Ball #" << lowestBallAtShotStart << " first.";
        lastNotice = ss.str();
    }

    bool tenPocketed = false;
    for (size_t i = 0; i < pocketedThisTurn.size(); i++)
    {
        if (pocketedThisTurn[i] == 10) tenPocketed = true;
    }

    if (tenPocketed)
    {
        if (isBreakShot)
        {
            // Aturan 10-Ball: bola 10 masuk saat break dikembalikan ke spot
            spotBall(10);
            lastNotice = "10-Ball pocketed on break -> Re-spotted!";
        }
        else if (foulThisTurn)
        {
            spotBall(10);
            lastNotice = "FOUL! 10-Ball re-spotted.";
        }
        else if (calledPocket != -1 && tenBallPocketIndex != calledPocket)
        {
            spotBall(10);
            lastNotice = "Wrong pocket for 10-Ball -> Re-spotted!";
            currentPlayer = 1 - currentPlayer;
            return;
        }
        else
        {
            int count = static_cast<int>(pocketedThisTurn.size());
            scores[currentPlayer] += count;
            ballsPocketed[currentPlayer] += count;
            recordMatchResult(currentPlayer, "Legally pocketed the 10-Ball!");
            return;
        }
    }

    if (!foulThisTurn && !pocketedThisTurn.empty())
    {
        int count = static_cast<int>(pocketedThisTurn.size());
        scores[currentPlayer] += count;
        ballsPocketed[currentPlayer] += count;
    }
    else
    {
        if (foulThisTurn)
        {
            foulsCommitted[currentPlayer]++;
            placingCueBall = true;
        }
        currentPlayer = 1 - currentPlayer;
    }
}

void Game::finishTurn15Ball()
{
    if (!foulThisTurn && firstHitBallNumber != lowestBallAtShotStart)
    {
        foulThisTurn = true;
        std::stringstream ss;
        ss << "FOUL! Must hit Ball #" << lowestBallAtShotStart << " first.";
        lastNotice = ss.str();
    }

    if (!foulThisTurn && !pocketedThisTurn.empty())
    {
        int gained = 0;
        for (size_t i = 0; i < pocketedThisTurn.size(); i++)
        {
            gained += pocketedThisTurn[i];
        }
        scores[currentPlayer] += gained;
        ballsPocketed[currentPlayer] += static_cast<int>(pocketedThisTurn.size());

        std::stringstream ss;
        ss << "Player " << (currentPlayer + 1) << " +" << gained << " pts!";
        lastNotice = ss.str();

        // Pemain pertama mencapai 61 poin menang
        if (scores[currentPlayer] >= 61)
        {
            recordMatchResult(currentPlayer, "Reached 61+ Rotation points!");
            return;
        }
    }
    else
    {
        if (foulThisTurn)
        {
            foulsCommitted[currentPlayer]++;
            placingCueBall = true;
        }
        currentPlayer = 1 - currentPlayer;
    }

    // Jika semua bola target habis sebelum 61 poin
    if (balls.size() <= 1)
    {
        if (scores[0] > scores[1])
        {
            recordMatchResult(0, "Higher total Rotation points!");
        }
        else if (scores[1] > scores[0])
        {
            recordMatchResult(1, "Higher total Rotation points!");
        }
        else
        {
            recordMatchResult(2, "Equal Rotation points!");
        }
    }
}

bool Game::isValidCuePosition(sf::Vector2f pos) const
{
    if (balls.empty()) return false;

    sf::FloatRect bounds = table.getBounds();
    float radius = balls[0].getRadius();

    if (pos.x < bounds.left + radius ||
        pos.x > bounds.left + bounds.width - radius ||
        pos.y < bounds.top + radius ||
        pos.y > bounds.top + bounds.height - radius)
    {
        return false;
    }

    for (size_t i = 1; i < balls.size(); i++)
    {
        float dx = pos.x - balls[i].getPosition().x;
        float dy = pos.y - balls[i].getPosition().y;
        if (std::sqrt(dx * dx + dy * dy) < radius + balls[i].getRadius())
        {
            return false;
        }
    }

    const float pocketX[3] = {120.f, 500.f, 880.f};
    const float pocketY[2] = {150.f, 530.f};

    for (int row = 0; row < 2; row++)
    {
        for (int col = 0; col < 3; col++)
        {
            float dx = pos.x - pocketX[col];
            float dy = pos.y - pocketY[row];
            if (std::sqrt(dx * dx + dy * dy) < 24.f)
            {
                return false;
            }
        }
    }

    return true;
}

std::string Game::getModeName() const
{
    if (currentMode == MODE_8BALL)  return "8-BALL";
    if (currentMode == MODE_9BALL)  return "9-BALL";
    if (currentMode == MODE_10BALL) return "10-BALL";
    return "15-BALL ROTATION";
}

std::string Game::getPocketName(int index) const
{
    const char* names[6] = {
        "Top-Left", "Top-Center", "Top-Right",
        "Bottom-Left", "Bottom-Center", "Bottom-Right"
    };
    if (index >= 0 && index < 6) return names[index];
    return "Any";
}

void Game::drawBackground()
{
    UI::drawGradientRect(
        window,
        0.f, 0.f, 1000.f, 700.f,
        sf::Color(25, 24, 22),
        sf::Color(18, 17, 16)
    );
}

void Game::drawPlayerCard(
    int playerIndex,
    float x,
    float y,
    sf::Color accentColor
)
{
    bool isActive = (currentPlayer == playerIndex);
    float cardW = 304.f;
    float cardH = 82.f;

    UI::drawRoundedRect(
        window,
        x, y,
        cardW, cardH,
        8.f,
        isActive ? sf::Color(40, 38, 35) : sf::Color(30, 28, 26),
        1.f,
        isActive ? accentColor : sf::Color(54, 51, 47)
    );

    // Garis aksen tipis di sisi kiri (Player 1) atau kanan (Player 2) saat aktif
    if (isActive)
    {
        sf::RectangleShape sideBar(sf::Vector2f(4.f, cardH - 16.f));
        sideBar.setPosition(playerIndex == 0 ? x + 2.f : x + cardW - 6.f, y + 8.f);
        sideBar.setFillColor(accentColor);
        window.draw(sideBar);
    }

    // Baris atas: Nama pemain, kelompok/target, dan angka skor
    sf::Text nameText;
    nameText.setFont(font);
    nameText.setString(playerIndex == 0 ? "Player 1" : "Player 2");
    nameText.setCharacterSize(15);
    nameText.setStyle(sf::Text::Bold);
    nameText.setFillColor(
        isActive ? sf::Color(244, 240, 232) : sf::Color(156, 150, 142)
    );
    nameText.setPosition(x + 16.f, y + 10.f);
    window.draw(nameText);

    std::string tagStr;
    sf::Color tagColor(138, 132, 124);
    if (currentMode == MODE_8BALL)
    {
        if (playerGroup[playerIndex] == 1)
        {
            tagStr = "Solids (1-7)";
            tagColor = sf::Color(218, 180, 92);
        }
        else if (playerGroup[playerIndex] == 2)
        {
            tagStr = "Stripes (9-15)";
            tagColor = sf::Color(126, 182, 224);
        }
        else
        {
            tagStr = "Open Table";
        }
    }
    else if (currentMode == MODE_15BALL)
    {
        tagStr = "Goal: 61 pts";
        tagColor = sf::Color(208, 174, 98);
    }
    else
    {
        tagStr = isActive ? "Active" : "Waiting";
        tagColor = isActive ? accentColor : sf::Color(118, 114, 108);
    }

    sf::Text tagText;
    tagText.setFont(font);
    tagText.setString(tagStr);
    tagText.setCharacterSize(12);
    tagText.setFillColor(tagColor);
    tagText.setPosition(x + 92.f, y + 12.f);
    window.draw(tagText);

    std::stringstream ss;
    ss << scores[playerIndex];

    sf::Text scoreNum;
    scoreNum.setFont(font);
    scoreNum.setString(ss.str());
    scoreNum.setCharacterSize(20);
    scoreNum.setStyle(sf::Text::Bold);
    scoreNum.setFillColor(sf::Color(244, 240, 232));
    UI::centerText(scoreNum, x + cardW - 28.f, y + 21.f);
    window.draw(scoreNum);

    // Garis pemisah tipis di dalam panel pemain
    sf::RectangleShape sep(sf::Vector2f(cardW - 28.f, 1.f));
    sep.setPosition(x + 14.f, y + 42.f);
    sep.setFillColor(sf::Color(52, 49, 45));
    window.draw(sep);

    // Baris bawah: Bola sasaran yang boleh/wajib dipukul pemain ini
    sf::Text hitLabel;
    hitLabel.setFont(font);
    hitLabel.setCharacterSize(11);
    hitLabel.setFillColor(sf::Color(148, 142, 134));

    float rowY = y + 62.f;
    std::vector<int> targets = getTargetBallsForPlayer(playerIndex);

    if (currentMode == MODE_8BALL)
    {
        if (playerGroup[playerIndex] == 0)
        {
            hitLabel.setString("Target: Any solid or stripe (not 8)");
            hitLabel.setPosition(x + 16.f, rowY - 7.f);
            window.draw(hitLabel);
        }
        else
        {
            hitLabel.setString("Target:");
            hitLabel.setPosition(x + 16.f, rowY - 7.f);
            window.draw(hitLabel);

            float bx = x + 72.f;
            for (size_t i = 0; i < targets.size(); i++)
            {
                UI::drawMiniBall(
                    window, font,
                    bx + i * 24.f, rowY,
                    10.f, targets[i], isActive && targets[i] == 8
                );
            }
        }
    }
    else
    {
        hitLabel.setString("Hit first:");
        hitLabel.setPosition(x + 16.f, rowY - 7.f);
        window.draw(hitLabel);

        if (!targets.empty())
        {
            int targetNum = targets[0];
            UI::drawMiniBall(
                window, font,
                x + 84.f, rowY,
                10.5f, targetNum, isActive
            );

            std::stringstream ts;
            ts << "Ball #" << targetNum;
            sf::Text targetName;
            targetName.setFont(font);
            targetName.setString(ts.str());
            targetName.setCharacterSize(12);
            targetName.setStyle(sf::Text::Bold);
            targetName.setFillColor(sf::Color(232, 228, 220));
            targetName.setPosition(x + 102.f, rowY - 8.f);
            window.draw(targetName);
        }
    }
}

void Game::drawHUD()
{
    // Header bar datar dan rapi
    sf::RectangleShape topBar(sf::Vector2f(1000.f, 102.f));
    topBar.setPosition(0.f, 0.f);
    topBar.setFillColor(sf::Color(28, 26, 24));
    window.draw(topBar);

    sf::RectangleShape topDivider(sf::Vector2f(1000.f, 1.f));
    topDivider.setPosition(0.f, 102.f);
    topDivider.setFillColor(sf::Color(50, 47, 43));
    window.draw(topDivider);

    // Panel Player 1 (kiri) & Player 2 (kanan)
    drawPlayerCard(0, 20.f, 10.f, sf::Color(208, 170, 92));
    drawPlayerCard(1, 676.f, 10.f, sf::Color(112, 172, 216));

    // Informasi mode & giliran di tengah header (tanpa kotak bertumpuk)
    sf::Color mainColor(244, 240, 232);
    std::string mainLine;
    std::string subLine;

    if (placingCueBall)
    {
        mainColor = sf::Color(232, 186, 82);
        mainLine = "Foul - Ball in Hand";
        subLine = lastNotice.empty()
            ? "Click on the table to place the cue ball"
            : lastNotice;
    }
    else if (shotInProgress)
    {
        mainColor = sf::Color(175, 170, 162);
        mainLine = "Shot in Progress";
        subLine = "Waiting for balls to stop...";
    }
    else
    {
        std::stringstream turnInfo;
        turnInfo << "Player " << (currentPlayer + 1) << "'s Turn";
        mainLine = turnInfo.str();

        if (!lastNotice.empty())
        {
            subLine = lastNotice;
        }
        else if (currentMode == MODE_10BALL)
        {
            subLine = (calledPocket == -1)
                ? "Click a pocket to call shot, then drag"
                : ("Called Pocket: " + getPocketName(calledPocket));
        }
        else
        {
            subLine = "Drag from cue ball to shoot";
        }
    }

    sf::Text modeText;
    modeText.setFont(font);
    modeText.setString(getModeName());
    modeText.setCharacterSize(11);
    modeText.setStyle(sf::Text::Bold);
    modeText.setFillColor(sf::Color(192, 158, 90));
    UI::centerText(modeText, 500.f, 24.f);
    window.draw(modeText);

    sf::Text statusMain;
    statusMain.setFont(font);
    statusMain.setCharacterSize(17);
    statusMain.setStyle(sf::Text::Bold);
    statusMain.setFillColor(mainColor);
    statusMain.setString(mainLine);
    UI::centerText(statusMain, 500.f, 50.f);
    window.draw(statusMain);

    sf::Text statusSub;
    statusSub.setFont(font);
    statusSub.setCharacterSize(12);
    statusSub.setFillColor(sf::Color(148, 142, 134));
    statusSub.setString(subLine);
    UI::centerText(statusSub, 500.f, 74.f);
    window.draw(statusSub);

    // Tray daftar bola tersisa di bawah meja
    drawRemainingBallsTray();

    // Footer bar sederhana di bagian bawah
    sf::RectangleShape bottomBar(sf::Vector2f(1000.f, 58.f));
    bottomBar.setPosition(0.f, 642.f);
    bottomBar.setFillColor(sf::Color(28, 26, 24));
    window.draw(bottomBar);

    sf::RectangleShape bottomDivider(sf::Vector2f(1000.f, 1.f));
    bottomDivider.setPosition(0.f, 642.f);
    bottomDivider.setFillColor(sf::Color(50, 47, 43));
    window.draw(bottomDivider);

    std::string sfxLabel = sound.isMuted() ? "M: SFX OFF" : "M: SFX ON";
    std::string bgmLabel = sound.isMusicMuted() ? "B: BGM OFF" : "B: BGM ON";
    std::string hintStr = (currentMode == MODE_10BALL)
        ? ("Drag: Shoot | Click Pocket: Call | " + sfxLabel + " | " + bgmLabel + " | ESC: Pause")
        : ("Drag: Shoot | TAB: Score | " + sfxLabel + " | " + bgmLabel + " | R: Restart | ESC: Pause");

    sf::Text hintText;
    hintText.setFont(font);
    hintText.setString(hintStr);
    hintText.setCharacterSize(12);
    hintText.setFillColor(sf::Color(142, 136, 128));
    hintText.setPosition(28.f, 662.f);
    window.draw(hintText);

    // Power Meter sederhana & presisi di sisi kanan footer
    float powerRatio = 0.f;
    if (aiming && !balls.empty())
    {
        sf::Vector2f cuePos = balls[0].getPosition();
        sf::Vector2f mousePos = window.mapPixelToCoords(
            sf::Mouse::getPosition(window)
        );
        float dx = cuePos.x - mousePos.x;
        float dy = cuePos.y - mousePos.y;
        float distance = std::sqrt(dx * dx + dy * dy);
        powerRatio = (distance * 4.f) / 900.f;
        if (powerRatio > 1.f) powerRatio = 1.f;
    }

    float cy = 671.f;
    sf::Text powerLabel;
    powerLabel.setFont(font);
    powerLabel.setCharacterSize(11);
    powerLabel.setStyle(sf::Text::Bold);
    powerLabel.setFillColor(sf::Color(168, 162, 152));
    powerLabel.setString("POWER");
    UI::centerText(powerLabel, 696.f, cy - 1.f);
    window.draw(powerLabel);

    float barX = 730.f;
    float barY = cy - 6.f;
    float barW = 190.f;
    float barH = 12.f;

    UI::drawRoundedRect(
        window,
        barX, barY, barW, barH, 6.f,
        sf::Color(40, 38, 35),
        1.f,
        sf::Color(66, 62, 57)
    );

    sf::Color barColor(48, 165, 108);
    if (powerRatio > 0.7f) barColor = sf::Color(208, 76, 72);
    else if (powerRatio > 0.4f) barColor = sf::Color(218, 174, 72);

    if (powerRatio > 0.03f)
    {
        float fillW = barW * powerRatio;
        if (fillW < 12.f) fillW = 12.f;
        UI::drawRoundedRect(window, barX, barY, fillW, barH, 6.f, barColor);
    }

    std::stringstream pct;
    pct << static_cast<int>(powerRatio * 100.f) << "%";

    sf::Text pctText;
    pctText.setFont(font);
    pctText.setCharacterSize(12);
    pctText.setStyle(sf::Text::Bold);
    pctText.setFillColor(aiming ? barColor : sf::Color(135, 130, 122));
    pctText.setString(pct.str());
    UI::centerText(pctText, 948.f, cy - 1.f);
    window.draw(pctText);
}

void Game::drawRemainingBallsTray()
{
    std::vector<int> remaining;
    for (size_t i = 1; i < balls.size(); i++)
    {
        remaining.push_back(balls[i].getNumber());
    }
    std::sort(remaining.begin(), remaining.end());

    float trayW = 540.f;
    float trayH = 38.f;
    float trayX = 500.f - trayW / 2.f;
    float trayY = 584.f;

    UI::drawRoundedRect(
        window,
        trayX, trayY, trayW, trayH, 8.f,
        sf::Color(30, 28, 26),
        1.f,
        sf::Color(54, 51, 47)
    );

    sf::Text label;
    label.setFont(font);
    label.setString("ON TABLE");
    label.setCharacterSize(11);
    label.setStyle(sf::Text::Bold);
    label.setFillColor(sf::Color(145, 140, 132));
    label.setPosition(trayX + 16.f, trayY + 12.f);
    window.draw(label);

    float startX = trayX + 98.f;
    float spacing = 27.f;

    for (size_t i = 0; i < remaining.size(); i++)
    {
        int num = remaining[i];
        bool legal = isLegalFirstHit(currentPlayer, num);
        UI::drawMiniBall(
            window, font,
            startX + i * spacing,
            trayY + trayH / 2.f,
            10.f, num, legal && !shotInProgress
        );
    }
}

void Game::drawTargetHighlights()
{
    if (shotInProgress || placingCueBall || state != PLAYING)
    {
        return;
    }

    if (currentMode == MODE_8BALL && playerGroup[currentPlayer] == 0)
    {
        return;
    }

    sf::Color ringColor = (currentPlayer == 0)
        ? sf::Color(225, 188, 102, 200)
        : sf::Color(120, 182, 228, 200);

    for (size_t i = 1; i < balls.size(); i++)
    {
        if (isLegalFirstHit(currentPlayer, balls[i].getNumber()))
        {
            float r = balls[i].getRadius() + 4.5f;
            sf::CircleShape ring(r, 28);
            ring.setOrigin(r, r);
            ring.setPosition(balls[i].getPosition());
            ring.setFillColor(sf::Color::Transparent);
            ring.setOutlineThickness(2.f);
            ring.setOutlineColor(ringColor);
            window.draw(ring);
        }
    }
}

void Game::drawCalledPocket()
{
    if (currentMode != MODE_10BALL || calledPocket < 0 || calledPocket >= 6)
    {
        return;
    }

    const float pocketX[3] = {120.f, 500.f, 880.f};
    const float pocketY[2] = {150.f, 530.f};

    int row = calledPocket / 3;
    int col = calledPocket % 3;

    sf::CircleShape callRing(27.f, 32);
    callRing.setOrigin(27.f, 27.f);
    callRing.setPosition(pocketX[col], pocketY[row]);
    callRing.setFillColor(sf::Color(250, 205, 65, 35));
    callRing.setOutlineThickness(2.5f);
    callRing.setOutlineColor(sf::Color(250, 205, 65));
    window.draw(callRing);
}

void Game::drawAimingGuide()
{
    if (!aiming || balls.empty()) return;

    sf::Vector2f cuePos = balls[0].getPosition();
    sf::Vector2f mousePos = window.mapPixelToCoords(
        sf::Mouse::getPosition(window)
    );

    float dx = cuePos.x - mousePos.x;
    float dy = cuePos.y - mousePos.y;
    float distance = std::sqrt(dx * dx + dy * dy);
    if (distance <= 5.f) return;

    float dirX = dx / distance;
    float dirY = dy / distance;

    int dotCount = 13;
    float step = 17.f;
    for (int i = 1; i <= dotCount; i++)
    {
        float alpha = 230.f * (1.f - static_cast<float>(i) / (dotCount + 2));
        sf::CircleShape aimDot(2.4f, 16);
        aimDot.setOrigin(2.4f, 2.4f);
        aimDot.setPosition(
            cuePos.x + dirX * (i * step),
            cuePos.y + dirY * (i * step)
        );
        aimDot.setFillColor(sf::Color(255, 255, 255, static_cast<sf::Uint8>(alpha)));
        window.draw(aimDot);
    }

    float pullBack = distance * 0.45f;
    if (pullBack > 85.f) pullBack = 85.f;

    float angleDeg = std::atan2(dirY, dirX) * 180.f / 3.14159265f;
    float stickStart = 20.f + pullBack;

    sf::RectangleShape stickShadow(sf::Vector2f(218.f, 6.f));
    stickShadow.setOrigin(218.f + stickStart, 3.f);
    stickShadow.setPosition(cuePos.x + 3.f, cuePos.y + 6.f);
    stickShadow.setRotation(angleDeg);
    stickShadow.setFillColor(sf::Color(0, 0, 0, 65));
    window.draw(stickShadow);

    sf::RectangleShape stick(sf::Vector2f(218.f, 6.f));
    stick.setOrigin(218.f + stickStart, 3.f);
    stick.setPosition(cuePos);
    stick.setRotation(angleDeg);
    stick.setFillColor(sf::Color(218, 178, 122));
    stick.setOutlineThickness(0.8f);
    stick.setOutlineColor(sf::Color(60, 35, 18, 170));
    window.draw(stick);

    sf::RectangleShape handle(sf::Vector2f(88.f, 7.f));
    handle.setOrigin(218.f + stickStart, 3.5f);
    handle.setPosition(cuePos);
    handle.setRotation(angleDeg);
    handle.setFillColor(sf::Color(38, 28, 24));
    window.draw(handle);

    sf::RectangleShape goldRing(sf::Vector2f(5.f, 7.f));
    goldRing.setOrigin(130.f + stickStart, 3.5f);
    goldRing.setPosition(cuePos);
    goldRing.setRotation(angleDeg);
    goldRing.setFillColor(sf::Color(225, 185, 92));
    window.draw(goldRing);

    sf::RectangleShape ferrule(sf::Vector2f(10.f, 6.f));
    ferrule.setOrigin(10.f + stickStart, 3.f);
    ferrule.setPosition(cuePos);
    ferrule.setRotation(angleDeg);
    ferrule.setFillColor(sf::Color(242, 244, 248));
    window.draw(ferrule);

    sf::RectangleShape tip(sf::Vector2f(4.f, 6.f));
    tip.setOrigin(4.f + stickStart, 3.f);
    tip.setPosition(cuePos);
    tip.setRotation(angleDeg);
    tip.setFillColor(sf::Color(60, 150, 235));
    window.draw(tip);
}

void Game::drawCueBallPreview()
{
    if (!placingCueBall || balls.empty()) return;

    sf::Vector2f mousePos = window.mapPixelToCoords(
        sf::Mouse::getPosition(window)
    );
    float radius = balls[0].getRadius();
    bool valid = isValidCuePosition(mousePos);

    sf::CircleShape ring(radius + 5.f, 32);
    ring.setOrigin(radius + 5.f, radius + 5.f);
    ring.setPosition(mousePos);
    ring.setFillColor(sf::Color::Transparent);
    ring.setOutlineThickness(2.f);
    ring.setOutlineColor(
        valid ? sf::Color(65, 225, 145, 160) : sf::Color(238, 76, 82, 180)
    );
    window.draw(ring);

    sf::CircleShape preview(radius, 32);
    preview.setOrigin(radius, radius);
    preview.setPosition(mousePos);
    preview.setFillColor(sf::Color(255, 255, 255, 150));
    preview.setOutlineThickness(2.f);
    preview.setOutlineColor(
        valid ? sf::Color(65, 225, 145) : sf::Color(238, 76, 82)
    );
    window.draw(preview);
}

void Game::drawPauseOverlay()
{
    sf::Vector2f mousePos = window.mapPixelToCoords(
        sf::Mouse::getPosition(window)
    );

    sf::RectangleShape dim(sf::Vector2f(1000.f, 700.f));
    dim.setFillColor(sf::Color(12, 11, 10, 190));
    window.draw(dim);

    // Kartu menu jeda (Pause) bergaya matte clubhouse
    UI::drawRoundedRect(
        window,
        320.f, 198.f, 360.f, 304.f, 10.f,
        sf::Color(30, 28, 26),
        1.5f,
        sf::Color(198, 162, 92)
    );

    sf::Text kicker;
    kicker.setFont(font);
    kicker.setString(getModeName());
    kicker.setCharacterSize(11);
    kicker.setStyle(sf::Text::Bold);
    kicker.setFillColor(sf::Color(198, 162, 92));
    UI::centerText(kicker, 500.f, 226.f);
    window.draw(kicker);

    sf::Text title;
    title.setFont(font);
    title.setString("Game Paused");
    title.setCharacterSize(28);
    title.setStyle(sf::Text::Bold);
    title.setFillColor(sf::Color(244, 240, 232));
    UI::centerText(title, 500.f, 256.f);
    window.draw(title);

    sf::Text sub;
    sub.setFont(font);
    sub.setString("Continue playing or return to main menu?");
    sub.setCharacterSize(12);
    sub.setFillColor(sf::Color(150, 145, 138));
    UI::centerText(sub, 500.f, 284.f);
    window.draw(sub);

    bool hoverResume = resumeBtnBounds.contains(mousePos);
    bool hoverRestart = pauseRestartBounds.contains(mousePos);
    bool hoverMenu = pauseMenuBounds.contains(mousePos);

    // Tombol Resume Match (hijau kain meja biliar)
    UI::drawRoundedRect(
        window,
        resumeBtnBounds.left, resumeBtnBounds.top,
        resumeBtnBounds.width, resumeBtnBounds.height,
        8.f,
        hoverResume ? sf::Color(36, 134, 88) : sf::Color(28, 112, 74),
        1.f,
        sf::Color(68, 162, 115)
    );

    sf::Text resumeText;
    resumeText.setFont(font);
    resumeText.setString("Resume Match");
    resumeText.setCharacterSize(15);
    resumeText.setStyle(sf::Text::Bold);
    resumeText.setFillColor(sf::Color(248, 248, 246));
    UI::centerText(
        resumeText,
        resumeBtnBounds.left + resumeBtnBounds.width / 2.f,
        resumeBtnBounds.top + resumeBtnBounds.height / 2.f - 1.f
    );
    window.draw(resumeText);

    // Tombol Restart Match
    UI::drawRoundedRect(
        window,
        pauseRestartBounds.left, pauseRestartBounds.top,
        pauseRestartBounds.width, pauseRestartBounds.height,
        8.f,
        hoverRestart ? sf::Color(48, 45, 40) : sf::Color(36, 34, 31),
        1.f,
        hoverRestart ? sf::Color(198, 162, 92) : sf::Color(68, 64, 59)
    );

    sf::Text restartText;
    restartText.setFont(font);
    restartText.setString("Restart Match");
    restartText.setCharacterSize(14);
    restartText.setStyle(sf::Text::Bold);
    restartText.setFillColor(
        hoverRestart ? sf::Color(235, 204, 132) : sf::Color(220, 214, 204)
    );
    UI::centerText(
        restartText,
        pauseRestartBounds.left + pauseRestartBounds.width / 2.f,
        pauseRestartBounds.top + pauseRestartBounds.height / 2.f - 1.f
    );
    window.draw(restartText);

    // Tombol Main Menu
    UI::drawRoundedRect(
        window,
        pauseMenuBounds.left, pauseMenuBounds.top,
        pauseMenuBounds.width, pauseMenuBounds.height,
        8.f,
        hoverMenu ? sf::Color(56, 46, 44) : sf::Color(36, 34, 31),
        1.f,
        hoverMenu ? sf::Color(156, 92, 88) : sf::Color(68, 64, 59)
    );

    sf::Text menuText;
    menuText.setFont(font);
    menuText.setString("Back to Main Menu");
    menuText.setCharacterSize(14);
    menuText.setStyle(sf::Text::Bold);
    menuText.setFillColor(sf::Color(218, 212, 204));
    UI::centerText(
        menuText,
        pauseMenuBounds.left + pauseMenuBounds.width / 2.f,
        pauseMenuBounds.top + pauseMenuBounds.height / 2.f - 1.f
    );
    window.draw(menuText);

    sf::Text escHint;
    escHint.setFont(font);
    escHint.setString("Press ESC again to resume");
    escHint.setCharacterSize(11);
    escHint.setFillColor(sf::Color(118, 114, 108));
    UI::centerText(escHint, 500.f, 482.f);
    window.draw(escHint);
}

void Game::drawGameOverOverlay()
{
    sf::Vector2f mousePos = window.mapPixelToCoords(
        sf::Mouse::getPosition(window)
    );

    sf::RectangleShape dim(sf::Vector2f(1000.f, 700.f));
    dim.setFillColor(sf::Color(12, 11, 10, 198));
    window.draw(dim);

    // Kartu pesan akhir bergaya matte clubhouse
    UI::drawRoundedRect(
        window,
        220.f, 130.f, 560.f, 440.f, 10.f,
        sf::Color(30, 28, 26),
        1.5f,
        sf::Color(198, 162, 92)
    );

    sf::Text header;
    header.setFont(font);
    header.setString(getModeName() + "  -  FINAL RESULT");
    header.setCharacterSize(12);
    header.setStyle(sf::Text::Bold);
    header.setFillColor(sf::Color(198, 162, 92));
    UI::centerText(header, 500.f, 160.f);
    window.draw(header);

    sf::Text result;
    result.setFont(font);
    result.setCharacterSize(32);
    result.setStyle(sf::Text::Bold);
    result.setFillColor(sf::Color(244, 240, 232));

    if (winner == 0) result.setString("Player 1 Wins");
    else if (winner == 1) result.setString("Player 2 Wins");
    else result.setString("Draw Match");

    UI::centerText(result, 500.f, 200.f);
    window.draw(result);

    sf::Text reasonText;
    reasonText.setFont(font);
    reasonText.setString(winReason);
    reasonText.setCharacterSize(14);
    reasonText.setFillColor(sf::Color(168, 162, 152));
    UI::centerText(reasonText, 500.f, 234.f);
    window.draw(reasonText);

    // Ringkasan seri sesi saat ini
    std::stringstream series;
    series << "Session Series:   Player 1 (" << totalWins[0]
           << ")  -  (" << totalWins[1] << ") Player 2";
    sf::Text seriesText;
    seriesText.setFont(font);
    seriesText.setString(series.str());
    seriesText.setCharacterSize(12);
    seriesText.setStyle(sf::Text::Bold);
    seriesText.setFillColor(sf::Color(198, 162, 92));
    UI::centerText(seriesText, 500.f, 262.f);
    window.draw(seriesText);

    // Tabel statistik pertandingan (Score, Balls Pocketed, Shots, Fouls)
    float tableX = 256.f;
    float tableY = 286.f;
    float tableW = 488.f;
    float tableH = 184.f;

    UI::drawRoundedRect(
        window,
        tableX, tableY, tableW, tableH, 8.f,
        sf::Color(36, 34, 31),
        1.f,
        sf::Color(56, 53, 49)
    );

    // Header kolom tabel statistik
    sf::Text colMetric;
    colMetric.setFont(font);
    colMetric.setString("MATCH STATS");
    colMetric.setCharacterSize(11);
    colMetric.setStyle(sf::Text::Bold);
    colMetric.setFillColor(sf::Color(145, 140, 132));
    colMetric.setPosition(tableX + 20.f, tableY + 12.f);
    window.draw(colMetric);

    sf::Text colP1;
    colP1.setFont(font);
    colP1.setString("PLAYER 1");
    colP1.setCharacterSize(11);
    colP1.setStyle(sf::Text::Bold);
    colP1.setFillColor(sf::Color(208, 170, 92));
    UI::centerText(colP1, tableX + 318.f, tableY + 19.f);
    window.draw(colP1);

    sf::Text colP2;
    colP2.setFont(font);
    colP2.setString("PLAYER 2");
    colP2.setCharacterSize(11);
    colP2.setStyle(sf::Text::Bold);
    colP2.setFillColor(sf::Color(112, 172, 216));
    UI::centerText(colP2, tableX + 428.f, tableY + 19.f);
    window.draw(colP2);

    const char* statLabels[4] = {
        "Final Score",
        "Balls Pocketed",
        "Shots Taken",
        "Fouls"
    };
    int p1Stats[4] = {
        scores[0], ballsPocketed[0], shotsTaken[0], foulsCommitted[0]
    };
    int p2Stats[4] = {
        scores[1], ballsPocketed[1], shotsTaken[1], foulsCommitted[1]
    };

    for (int i = 0; i < 4; i++)
    {
        float rowY = tableY + 38.f + i * 35.f;

        sf::RectangleShape rowLine(sf::Vector2f(tableW - 28.f, 1.f));
        rowLine.setPosition(tableX + 14.f, rowY);
        rowLine.setFillColor(sf::Color(50, 47, 43));
        window.draw(rowLine);

        sf::Text lbl;
        lbl.setFont(font);
        lbl.setString(statLabels[i]);
        lbl.setCharacterSize(13);
        lbl.setFillColor(sf::Color(196, 190, 180));
        lbl.setPosition(tableX + 20.f, rowY + 9.f);
        window.draw(lbl);

        std::stringstream v1;
        v1 << p1Stats[i];
        sf::Text t1;
        t1.setFont(font);
        t1.setString(v1.str());
        t1.setCharacterSize(15);
        t1.setStyle(sf::Text::Bold);
        t1.setFillColor(sf::Color(244, 240, 232));
        UI::centerText(t1, tableX + 318.f, rowY + 17.f);
        window.draw(t1);

        std::stringstream v2;
        v2 << p2Stats[i];
        sf::Text t2;
        t2.setFont(font);
        t2.setString(v2.str());
        t2.setCharacterSize(15);
        t2.setStyle(sf::Text::Bold);
        t2.setFillColor(sf::Color(244, 240, 232));
        UI::centerText(t2, tableX + 428.f, rowY + 17.f);
        window.draw(t2);
    }

    // 3 Tombol aksi: Play Again, Scoreboard, Main Menu
    bool hoverPlay = playAgainBounds.contains(mousePos);
    bool hoverScore = scoreboardBtnBounds.contains(mousePos);
    bool hoverMenu = backMenuBounds.contains(mousePos);

    UI::drawRoundedRect(
        window,
        playAgainBounds.left, playAgainBounds.top,
        playAgainBounds.width, playAgainBounds.height,
        8.f,
        hoverPlay ? sf::Color(36, 134, 88) : sf::Color(28, 112, 74),
        1.f,
        sf::Color(68, 162, 115)
    );

    sf::Text playAgainText;
    playAgainText.setFont(font);
    playAgainText.setString("Play Again");
    playAgainText.setCharacterSize(14);
    playAgainText.setStyle(sf::Text::Bold);
    playAgainText.setFillColor(sf::Color(248, 248, 246));
    UI::centerText(
        playAgainText,
        playAgainBounds.left + playAgainBounds.width / 2.f,
        playAgainBounds.top + playAgainBounds.height / 2.f - 1.f
    );
    window.draw(playAgainText);

    UI::drawRoundedRect(
        window,
        scoreboardBtnBounds.left, scoreboardBtnBounds.top,
        scoreboardBtnBounds.width, scoreboardBtnBounds.height,
        8.f,
        hoverScore ? sf::Color(48, 45, 40) : sf::Color(36, 34, 31),
        1.f,
        hoverScore ? sf::Color(198, 162, 92) : sf::Color(86, 76, 58)
    );

    sf::Text scoreBtnText;
    scoreBtnText.setFont(font);
    scoreBtnText.setString("Scoreboard");
    scoreBtnText.setCharacterSize(14);
    scoreBtnText.setStyle(sf::Text::Bold);
    scoreBtnText.setFillColor(
        hoverScore ? sf::Color(235, 204, 132) : sf::Color(220, 214, 204)
    );
    UI::centerText(
        scoreBtnText,
        scoreboardBtnBounds.left + scoreboardBtnBounds.width / 2.f,
        scoreboardBtnBounds.top + scoreboardBtnBounds.height / 2.f - 1.f
    );
    window.draw(scoreBtnText);

    UI::drawRoundedRect(
        window,
        backMenuBounds.left, backMenuBounds.top,
        backMenuBounds.width, backMenuBounds.height,
        8.f,
        hoverMenu ? sf::Color(50, 47, 43) : sf::Color(36, 34, 31),
        1.f,
        sf::Color(70, 66, 61)
    );

    sf::Text backMenuText;
    backMenuText.setFont(font);
    backMenuText.setString("Main Menu");
    backMenuText.setCharacterSize(14);
    backMenuText.setStyle(sf::Text::Bold);
    backMenuText.setFillColor(sf::Color(218, 212, 204));
    UI::centerText(
        backMenuText,
        backMenuBounds.left + backMenuBounds.width / 2.f,
        backMenuBounds.top + backMenuBounds.height / 2.f - 1.f
    );
    window.draw(backMenuText);
}

void Game::drawScoreboardOverlay()
{
    sf::Vector2f mousePos = window.mapPixelToCoords(
        sf::Mouse::getPosition(window)
    );

    sf::RectangleShape dim(sf::Vector2f(1000.f, 700.f));
    dim.setFillColor(sf::Color(12, 11, 10, 205));
    window.draw(dim);

    // Panel utama Scoreboard
    float cardX = 180.f;
    float cardY = 108.f;
    float cardW = 640.f;
    float cardH = 484.f;

    UI::drawRoundedRect(
        window,
        cardX, cardY, cardW, cardH, 10.f,
        sf::Color(30, 28, 26),
        1.5f,
        sf::Color(198, 162, 92)
    );

    sf::Text kicker;
    kicker.setFont(font);
    kicker.setString("SESSION STANDINGS");
    kicker.setCharacterSize(11);
    kicker.setStyle(sf::Text::Bold);
    kicker.setFillColor(sf::Color(198, 162, 92));
    UI::centerText(kicker, 500.f, cardY + 26.f);
    window.draw(kicker);

    sf::Text title;
    title.setFont(font);
    title.setString("Scoreboard");
    title.setCharacterSize(28);
    title.setStyle(sf::Text::Bold);
    title.setFillColor(sf::Color(244, 240, 232));
    UI::centerText(title, 500.f, cardY + 56.f);
    window.draw(title);

    // 3 kotak ringkasan kemenangan sesi: Player 1, Draws, Player 2
    float boxY = cardY + 86.f;
    float boxW = 182.f;
    float boxH = 74.f;

    UI::drawRoundedRect(
        window, cardX + 34.f, boxY, boxW, boxH, 8.f,
        sf::Color(38, 36, 33), 1.f, sf::Color(208, 170, 92)
    );
    UI::drawRoundedRect(
        window, cardX + 229.f, boxY, boxW, boxH, 8.f,
        sf::Color(36, 34, 31), 1.f, sf::Color(62, 58, 54)
    );
    UI::drawRoundedRect(
        window, cardX + 424.f, boxY, boxW, boxH, 8.f,
        sf::Color(38, 36, 33), 1.f, sf::Color(112, 172, 216)
    );

    const char* sumLabels[3] = { "PLAYER 1 WINS", "DRAWS", "PLAYER 2 WINS" };
    int sumValues[3] = { totalWins[0], totalDraws, totalWins[1] };
    sf::Color sumColors[3] = {
        sf::Color(208, 170, 92),
        sf::Color(156, 150, 142),
        sf::Color(112, 172, 216)
    };
    float sumCenters[3] = {
        cardX + 34.f + boxW / 2.f,
        cardX + 229.f + boxW / 2.f,
        cardX + 424.f + boxW / 2.f
    };

    for (int i = 0; i < 3; i++)
    {
        sf::Text lbl;
        lbl.setFont(font);
        lbl.setString(sumLabels[i]);
        lbl.setCharacterSize(11);
        lbl.setStyle(sf::Text::Bold);
        lbl.setFillColor(sumColors[i]);
        UI::centerText(lbl, sumCenters[i], boxY + 21.f);
        window.draw(lbl);

        std::stringstream ss;
        ss << sumValues[i];
        sf::Text val;
        val.setFont(font);
        val.setString(ss.str());
        val.setCharacterSize(26);
        val.setStyle(sf::Text::Bold);
        val.setFillColor(sf::Color(244, 240, 232));
        UI::centerText(val, sumCenters[i], boxY + 49.f);
        window.draw(val);
    }

    // Tabel riwayat pertandingan terbaru (maksimal 5 terakhir)
    float histX = cardX + 34.f;
    float histY = boxY + 92.f;
    float histW = cardW - 68.f;
    float histH = 220.f;

    UI::drawRoundedRect(
        window,
        histX, histY, histW, histH, 8.f,
        sf::Color(35, 33, 30),
        1.f,
        sf::Color(54, 51, 47)
    );

    sf::Text hCol1, hCol2, hCol3, hCol4;
    hCol1.setFont(font); hCol1.setString("#");       hCol1.setCharacterSize(11); hCol1.setStyle(sf::Text::Bold); hCol1.setFillColor(sf::Color(145, 140, 132)); hCol1.setPosition(histX + 16.f, histY + 11.f);
    hCol2.setFont(font); hCol2.setString("MODE");    hCol2.setCharacterSize(11); hCol2.setStyle(sf::Text::Bold); hCol2.setFillColor(sf::Color(145, 140, 132)); hCol2.setPosition(histX + 52.f, histY + 11.f);
    hCol3.setFont(font); hCol3.setString("WINNER");  hCol3.setCharacterSize(11); hCol3.setStyle(sf::Text::Bold); hCol3.setFillColor(sf::Color(145, 140, 132)); hCol3.setPosition(histX + 204.f, histY + 11.f);
    hCol4.setFont(font); hCol4.setString("SCORE");   hCol4.setCharacterSize(11); hCol4.setStyle(sf::Text::Bold); hCol4.setFillColor(sf::Color(145, 140, 132)); hCol4.setPosition(histX + 318.f, histY + 11.f);

    sf::Text hCol5;
    hCol5.setFont(font); hCol5.setString("NOTE");    hCol5.setCharacterSize(11); hCol5.setStyle(sf::Text::Bold); hCol5.setFillColor(sf::Color(145, 140, 132)); hCol5.setPosition(histX + 392.f, histY + 11.f);

    window.draw(hCol1);
    window.draw(hCol2);
    window.draw(hCol3);
    window.draw(hCol4);
    window.draw(hCol5);

    if (matchHistory.empty())
    {
        sf::RectangleShape sep(sf::Vector2f(histW - 24.f, 1.f));
        sep.setPosition(histX + 12.f, histY + 34.f);
        sep.setFillColor(sf::Color(50, 47, 43));
        window.draw(sep);

        sf::Text emptyMsg;
        emptyMsg.setFont(font);
        emptyMsg.setString("No completed matches yet. Finish a match to record results.");
        emptyMsg.setCharacterSize(13);
        emptyMsg.setFillColor(sf::Color(135, 130, 122));
        UI::centerText(emptyMsg, histX + histW / 2.f, histY + 122.f);
        window.draw(emptyMsg);
    }
    else
    {
        int total = static_cast<int>(matchHistory.size());
        int shown = (total > 5) ? 5 : total;

        for (int i = 0; i < shown; i++)
        {
            // Tampilkan dari pertandingan paling baru
            int idx = total - 1 - i;
            const MatchRecord& rec = matchHistory[idx];
            float rowY = histY + 34.f + i * 36.f;

            sf::RectangleShape rowLine(sf::Vector2f(histW - 24.f, 1.f));
            rowLine.setPosition(histX + 12.f, rowY);
            rowLine.setFillColor(sf::Color(50, 47, 43));
            window.draw(rowLine);

            std::stringstream numStr;
            numStr << (idx + 1);
            sf::Text c1;
            c1.setFont(font);
            c1.setString(numStr.str());
            c1.setCharacterSize(12);
            c1.setFillColor(sf::Color(150, 145, 138));
            c1.setPosition(histX + 16.f, rowY + 10.f);
            window.draw(c1);

            sf::Text c2;
            c2.setFont(font);
            c2.setString(rec.mode);
            c2.setCharacterSize(12);
            c2.setStyle(sf::Text::Bold);
            c2.setFillColor(sf::Color(225, 220, 212));
            c2.setPosition(histX + 52.f, rowY + 10.f);
            window.draw(c2);

            sf::Text c3;
            c3.setFont(font);
            c3.setString(rec.winnerLabel);
            c3.setCharacterSize(12);
            c3.setStyle(sf::Text::Bold);
            if (rec.winnerLabel == "Player 1") c3.setFillColor(sf::Color(208, 170, 92));
            else if (rec.winnerLabel == "Player 2") c3.setFillColor(sf::Color(112, 172, 216));
            else c3.setFillColor(sf::Color(175, 170, 162));
            c3.setPosition(histX + 204.f, rowY + 10.f);
            window.draw(c3);

            std::stringstream scoreStr;
            scoreStr << rec.scoreP1 << " - " << rec.scoreP2;
            sf::Text c4;
            c4.setFont(font);
            c4.setString(scoreStr.str());
            c4.setCharacterSize(12);
            c4.setStyle(sf::Text::Bold);
            c4.setFillColor(sf::Color(240, 236, 228));
            c4.setPosition(histX + 318.f, rowY + 10.f);
            window.draw(c4);

            std::string shortNote = rec.reason;
            if (shortNote.length() > 26)
            {
                shortNote = shortNote.substr(0, 23) + "...";
            }
            sf::Text c5;
            c5.setFont(font);
            c5.setString(shortNote);
            c5.setCharacterSize(11);
            c5.setFillColor(sf::Color(145, 140, 132));
            c5.setPosition(histX + 392.f, rowY + 11.f);
            window.draw(c5);
        }
    }

    // Tombol Close
    bool hoverClose = closeScoreboardBounds.contains(mousePos);

    UI::drawRoundedRect(
        window,
        closeScoreboardBounds.left, closeScoreboardBounds.top,
        closeScoreboardBounds.width, closeScoreboardBounds.height,
        8.f,
        hoverClose ? sf::Color(50, 47, 43) : sf::Color(36, 34, 31),
        1.f,
        hoverClose ? sf::Color(198, 162, 92) : sf::Color(70, 66, 61)
    );

    sf::Text closeText;
    closeText.setFont(font);
    closeText.setString("Close");
    closeText.setCharacterSize(14);
    closeText.setStyle(sf::Text::Bold);
    closeText.setFillColor(sf::Color(232, 228, 220));
    UI::centerText(
        closeText,
        closeScoreboardBounds.left + closeScoreboardBounds.width / 2.f,
        closeScoreboardBounds.top + closeScoreboardBounds.height / 2.f - 1.f
    );
    window.draw(closeText);

    sf::Text closeHint;
    closeHint.setFont(font);
    closeHint.setString("Press TAB or ESC to close");
    closeHint.setCharacterSize(11);
    closeHint.setFillColor(sf::Color(118, 114, 108));
    UI::centerText(closeHint, 500.f, cardY + cardH - 14.f);
    window.draw(closeHint);
}

void Game::render()
{
    drawBackground();

    if (state == MENU)
    {
        sf::Vector2f mousePosition = window.mapPixelToCoords(
            sf::Mouse::getPosition(window)
        );
        menu.draw(window, mousePosition);
    }
    else if (state == PLAYING || state == PAUSED || state == GAME_OVER)
    {
        table.draw(window);
        drawCalledPocket();
        drawTargetHighlights();

        for (size_t i = 0; i < balls.size(); i++)
        {
            if (i == 0 && placingCueBall) continue;
            balls[i].draw(window, font);
        }

        drawCueBallPreview();
        drawAimingGuide();
        drawHUD();

        if (state == PAUSED)
        {
            drawPauseOverlay();
        }
        else if (state == GAME_OVER)
        {
            drawGameOverOverlay();
        }
    }

    if (showScoreboard)
    {
        drawScoreboardOverlay();
    }

    window.display();
}

void Game::createBalls()
{
    balls.clear();

    float r = 12.f;
    float startX = 620.f;
    float centerY = 340.f;
    float stepX = 21.5f;
    float stepY = 24.5f;

    // Bola putih (cue ball = nomor 0)
    balls.push_back(Ball(250.f, centerY, r, 0));

    if (currentMode == MODE_8BALL)
    {
        // Formasi segitiga 15 bola (bola 8 di tengah, sudut belakang solid & stripe)
        int order[15] = {
            1,
            9, 2,
            3, 8, 10,
            11, 4, 12, 5,
            6, 13, 7, 14, 15
        };

        int idx = 0;
        for (int row = 0; row < 5; row++)
        {
            float x = startX + row * stepX;
            float firstY = centerY - (row * stepY) / 2.f;
            for (int col = 0; col <= row; col++)
            {
                balls.push_back(Ball(x, firstY + col * stepY, r, order[idx++]));
            }
        }
    }
    else if (currentMode == MODE_9BALL)
    {
        // Formasi belah ketupat (diamond) 9 bola: 1 di depan, 9 di tengah
        int rowCounts[5] = { 1, 2, 3, 2, 1 };
        int order[9] = { 1, 2, 3, 4, 9, 5, 6, 7, 8 };

        int idx = 0;
        for (int col = 0; col < 5; col++)
        {
            int count = rowCounts[col];
            float x = startX + col * stepX;
            float firstY = centerY - ((count - 1) * stepY) / 2.f;
            for (int j = 0; j < count; j++)
            {
                balls.push_back(Ball(x, firstY + j * stepY, r, order[idx++]));
            }
        }
    }
    else if (currentMode == MODE_10BALL)
    {
        // Formasi segitiga 10 bola: 1 di depan, 10 di tengah baris ke-3
        int order[10] = {
            1,
            2, 3,
            4, 10, 5,
            6, 7, 8, 9
        };

        int idx = 0;
        for (int row = 0; row < 4; row++)
        {
            float x = startX + row * stepX;
            float firstY = centerY - (row * stepY) / 2.f;
            for (int col = 0; col <= row; col++)
            {
                balls.push_back(Ball(x, firstY + col * stepY, r, order[idx++]));
            }
        }
    }
    else
    {
        // 15-Ball Rotation: segitiga 15 bola (1 di depan, 15 di tengah)
        int order[15] = {
            1,
            2, 3,
            4, 15, 5,
            6, 7, 8, 9,
            10, 11, 12, 13, 14
        };

        int idx = 0;
        for (int row = 0; row < 5; row++)
        {
            float x = startX + row * stepX;
            float firstY = centerY - (row * stepY) / 2.f;
            for (int col = 0; col <= row; col++)
            {
                balls.push_back(Ball(x, firstY + col * stepY, r, order[idx++]));
            }
        }
    }
}

void Game::resetGame()
{
    scores[0] = 0;
    scores[1] = 0;
    shotsTaken[0] = 0;
    shotsTaken[1] = 0;
    ballsPocketed[0] = 0;
    ballsPocketed[1] = 0;
    foulsCommitted[0] = 0;
    foulsCommitted[1] = 0;

    currentPlayer = 0;
    winner = -1;
    showScoreboard = false;

    playerGroup[0] = 0;
    playerGroup[1] = 0;

    aiming = false;
    shotInProgress = false;
    foulThisTurn = false;
    placingCueBall = false;
    isBreakShot = true;

    firstHitBallNumber = 0;
    lowestBallAtShotStart = 0;
    groupClearedAtShotStart = false;
    pocketedThisTurn.clear();

    calledPocket = -1;
    tenBallPocketIndex = -1;
    lastNotice = "";
    winReason = "";

    createBalls();

    state = PLAYING;
}
