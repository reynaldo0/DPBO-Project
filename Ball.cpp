#include "Ball.h"
#include "UIHelper.h"
#include <cmath>
#include <sstream>

Ball::Ball(float x, float y, float r, int ballNumber)
{
    radius = r;
    number = ballNumber;
    stripe = (ballNumber >= 9 && ballNumber <= 15);
    ballColor = UI::getBallColor(ballNumber);

    shape.setPointCount(36);
    shape.setRadius(radius);
    shape.setOrigin(radius, radius);
    shape.setPosition(x, y);
    shape.setFillColor(stripe ? sf::Color(248, 249, 250) : ballColor);
    shape.setOutlineThickness(1.2f);
    shape.setOutlineColor(sf::Color(15, 18, 24, 165));

    velocity = sf::Vector2f(0.f, 0.f);
}

void Ball::draw(sf::RenderWindow& window, const sf::Font& font)
{
    sf::Vector2f pos = shape.getPosition();

    // Bayangan lembut di bawah bola
    sf::CircleShape shadow(radius, 28);
    shadow.setOrigin(radius, radius);
    shadow.setPosition(pos.x + 3.f, pos.y + 4.f);
    shadow.setFillColor(sf::Color(0, 0, 0, 80));
    window.draw(shadow);

    // Badan bola utama
    window.draw(shape);

    // Pita warna untuk bola belang (9-15)
    if (stripe)
    {
        UI::drawStripeBand(window, pos.x, pos.y, radius - 0.6f, ballColor);
    }

    // Lingkaran putih & angka untuk bola target (1-15)
    if (number > 0)
    {
        float innerRadius = radius * 0.50f;
        sf::CircleShape innerCircle(innerRadius, 24);
        innerCircle.setOrigin(innerRadius, innerRadius);
        innerCircle.setPosition(pos.x, pos.y);
        innerCircle.setFillColor(sf::Color(248, 249, 250, 240));
        window.draw(innerCircle);

        std::stringstream ss;
        ss << number;

        sf::Text numText;
        numText.setFont(font);
        numText.setString(ss.str());
        numText.setCharacterSize(number >= 10 ? 9 : 10);
        numText.setStyle(sf::Text::Bold);
        numText.setFillColor(sf::Color(20, 24, 30));
        UI::centerText(numText, pos.x, pos.y - 0.8f);
        window.draw(numText);
    }

    // Kilau cahaya agar bola terlihat 3D
    float shineRadius = radius * 0.34f;
    sf::CircleShape shine(shineRadius, 20);
    shine.setOrigin(shineRadius, shineRadius);
    shine.setPosition(pos.x - radius * 0.34f, pos.y - radius * 0.34f);
    shine.setFillColor(sf::Color(255, 255, 255, 105));
    window.draw(shine);

    float dotRadius = radius * 0.14f;
    sf::CircleShape shineDot(dotRadius, 14);
    shineDot.setOrigin(dotRadius, dotRadius);
    shineDot.setPosition(pos.x - radius * 0.38f, pos.y - radius * 0.38f);
    shineDot.setFillColor(sf::Color(255, 255, 255, 205));
    window.draw(shineDot);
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

int Ball::getNumber() const
{
    return number;
}

bool Ball::isStripe() const
{
    return stripe;
}
