
#include "Ball.h"
#include <cmath>

Ball::Ball(float x, float y, float r, sf::Color color)
{
    radius = r;

    shape.setRadius(radius);
    shape.setOrigin(radius, radius);
    shape.setPosition(x, y);
    shape.setFillColor(color);
    shape.setOutlineThickness(1.f);
    shape.setOutlineColor(sf::Color::Black);

    velocity = sf::Vector2f(0.f, 0.f);
}

void Ball::draw(sf::RenderWindow& window)
{
    window.draw(shape);
}

void Ball::update(float deltaTime)
{
    shape.move(
        velocity.x * deltaTime,
        velocity.y * deltaTime
    );

    // Gesekan bola
    float friction = 0.985f;

    velocity.x *= std::pow(friction, deltaTime * 60.f);
    velocity.y *= std::pow(friction, deltaTime * 60.f);

    if (std::abs(velocity.x) < 5.f &&
        std::abs(velocity.y) < 5.f)
    {
        velocity = sf::Vector2f(0.f, 0.f);
    }
}

void Ball::shoot(float x, float y)
{
    velocity = sf::Vector2f(x, y);
}

void Ball::setVelocity(float x, float y)
{
    velocity = sf::Vector2f(x, y);
}

void Ball::setPosition(float x, float y)
{
    shape.setPosition(x, y);
}

bool Ball::isMoving() const
{
    return velocity.x != 0.f || velocity.y != 0.f;
}

sf::Vector2f Ball::getPosition() const
{
    return shape.getPosition();
}

sf::Vector2f Ball::getVelocity() const
{
    return velocity;
}

float Ball::getRadius() const
{
    return radius;
}

