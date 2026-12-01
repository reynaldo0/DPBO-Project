#ifndef BALL_H
#define BALL_H

#include <SFML/Graphics.hpp>

class Ball
{
private:
    sf::CircleShape shape;
    float radius;
    sf::Vector2f velocity;
    int number;
    bool stripe;
    sf::Color ballColor;

public:
    Ball(float x, float y, float r, int ballNumber);

    void draw(sf::RenderWindow& window, const sf::Font& font);
    void update(float deltaTime);

    void shoot(float x, float y);
    void setVelocity(float x, float y);
    void setPosition(float x, float y);

    bool isMoving() const;

    sf::Vector2f getPosition() const;
    sf::Vector2f getVelocity() const;
    float getRadius() const;
    int getNumber() const;
    bool isStripe() const;
};

#endif
