#ifndef BALL_H
#define BALL_H

#include <SFML/Graphics.hpp>

class Ball
{
private:
    sf::CircleShape shape;
    float radius;
    sf::Vector2f velocity;

public:
    Ball(float x, float y, float r, sf::Color color);

    void draw(sf::RenderWindow& window);
    void update(float deltaTime);

    void shoot(float x, float y);
    void setVelocity(float x, float y);
    void setPosition(float x, float y);

    bool isMoving() const;

    sf::Vector2f getPosition() const;
    sf::Vector2f getVelocity() const;
    float getRadius() const;
};

#endif

