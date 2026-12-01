#ifndef GAME_H
#define GAME_H

#include <SFML/Graphics.hpp>
#include <vector>
#include <string>

#include "UIHelper.h"
#include "Table.h"
#include "Menu.h"
#include "Ball.h"

class Game
{
private:
    enum GameState
    {
        MENU,
        PLAYING,
        GAME_OVER
    };

    sf::RenderWindow window;
    sf::Font font;

    Table table;
    Menu menu;

    GameState state;
    GameMode currentMode;

    std::vector<Ball> balls;

    sf::Clock clock;

    bool aiming;
    bool shotInProgress;
    bool foulThisTurn;
    bool placingCueBall;
    bool isBreakShot;

    sf::Vector2f aimPosition;

    int scores[2];
    int currentPlayer;
    int winner;

    // 8-Ball: 0 = belum ditentukan (open), 1 = Solids (1-7), 2 = Stripes (9-15)
    int playerGroup[2];

    // Pelacakan kondisi pada 1 giliran tembakan
    int firstHitBallNumber;
    int lowestBallAtShotStart;
    bool groupClearedAtShotStart;
    std::vector<int> pocketedThisTurn;

    // 10-Ball: indeks lubang yang dipilih untuk Call Shot (-1 = belum dipilih)
    int calledPocket;
    int tenBallPocketIndex;

    std::string lastNotice;
    std::string winReason;

    sf::FloatRect playAgainBounds;
    sf::FloatRect backMenuBounds;

    void createBalls();
    void resetGame();
    void spotBall(int ballNumber);

    void processInput();
    void update(float deltaTime);
    void render();

    void checkCollisions();
    void checkPockets();
    void checkTableBounds();

    void finishTurn();
    void finishTurn8Ball();
    void finishTurn9Ball();
    void finishTurn10Ball();
    void finishTurn15Ball();

    bool allBallsStopped() const;
    bool isValidCuePosition(sf::Vector2f pos) const;
    int getLowestBallNumber() const;
    int countGroupBalls(int group) const;
    bool isLegalFirstHit(int player, int ballNumber) const;
    std::vector<int> getTargetBallsForPlayer(int player) const;
    std::string getModeName() const;
    std::string getPocketName(int index) const;

    void drawBackground();
    void drawPlayerCard(
        int playerIndex,
        float x,
        float y,
        sf::Color accentColor
    );
    void drawHUD();
    void drawRemainingBallsTray();
    void drawTargetHighlights();
    void drawCalledPocket();
    void drawAimingGuide();
    void drawCueBallPreview();
    void drawGameOverOverlay();

public:
    Game();

    void run();
};

#endif
