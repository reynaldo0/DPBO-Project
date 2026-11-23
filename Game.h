
#ifndef GAME_H
#define GAME_H

#include <SFML/Graphics.hpp>
#include <vector>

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

    std::vector<Ball> balls;

    sf::Clock clock;

    bool aiming;
	bool shotInProgress;
	bool targetPocketedThisTurn;
	bool foulThisTurn;
	bool placingCueBall;

    sf::Vector2f aimPosition;

    int scores[2];
    int currentPlayer;
    int pocketedCountThisTurn;

    sf::Text scoreText;

    void createBalls();
    void resetGame();

    void processInput();
    void update(float deltaTime);
    void render();

    void checkCollisions();
    void checkPockets();
    void checkTableBounds();

    void finishTurn();
    bool allBallsStopped();

public:
    Game();

    void run();
};

#endif

