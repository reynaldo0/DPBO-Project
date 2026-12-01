#ifndef UI_HELPER_H
#define UI_HELPER_H

#include <SFML/Graphics.hpp>
#include <cmath>
#include <sstream>
#include <string>

enum GameMode
{
    MODE_8BALL = 0,
    MODE_9BALL = 1,
    MODE_10BALL = 2,
    MODE_15BALL = 3
};

namespace UI
{
    // Warna resmi bola billiard 1-15 (0 = bola putih)
    inline sf::Color getBallColor(int number)
    {
        switch (number)
        {
            case 0:  return sf::Color(248, 249, 250); // Cue ball (Putih)
            case 1:
            case 9:  return sf::Color(245, 198, 42);  // Kuning
            case 2:
            case 10: return sf::Color(46, 118, 228);  // Biru
            case 3:
            case 11: return sf::Color(225, 52, 56);   // Merah
            case 4:
            case 12: return sf::Color(138, 62, 195);  // Ungu
            case 5:
            case 13: return sf::Color(245, 128, 38);  // Oranye
            case 6:
            case 14: return sf::Color(34, 158, 86);   // Hijau
            case 7:
            case 15: return sf::Color(158, 38, 52);   // Maroon
            case 8:  return sf::Color(24, 28, 36);    // Hitam (Bola 8)
            default: return sf::Color(200, 200, 200);
        }
    }

    // Menggambar pita belang (stripe) yang melengkung pas di dalam lingkaran bola
    inline void drawStripeBand(
        sf::RenderWindow& window,
        float x,
        float y,
        float radius,
        sf::Color color
    )
    {
        const int arcPoints = 6;
        const float maxAngle = 0.56f; // ~32 derajat di atas dan bawah garis tengah

        sf::ConvexShape band;
        band.setPointCount(arcPoints * 2);

        int idx = 0;
        // Sisi kanan melengkung dari -maxAngle ke +maxAngle
        for (int i = 0; i < arcPoints; i++)
        {
            float t = static_cast<float>(i) / (arcPoints - 1);
            float angle = -maxAngle + (2.f * maxAngle) * t;
            band.setPoint(idx++, sf::Vector2f(
                x + std::cos(angle) * radius,
                y + std::sin(angle) * radius
            ));
        }

        // Sisi kiri melengkung dari +maxAngle ke -maxAngle
        const float pi = 3.14159265f;
        for (int i = 0; i < arcPoints; i++)
        {
            float t = static_cast<float>(i) / (arcPoints - 1);
            float angle = (pi - maxAngle) + (2.f * maxAngle) * t;
            band.setPoint(idx++, sf::Vector2f(
                x + std::cos(angle) * radius,
                y + std::sin(angle) * radius
            ));
        }

        band.setFillColor(color);
        window.draw(band);
    }
    // Menggambar persegi panjang dengan sudut membulat (rounded rectangle)
    inline void drawRoundedRect(
        sf::RenderWindow& window,
        float x,
        float y,
        float width,
        float height,
        float radius,
        sf::Color fillColor,
        float outlineThickness = 0.f,
        sf::Color outlineColor = sf::Color::Transparent
    )
    {
        if (radius > width / 2.f) radius = width / 2.f;
        if (radius > height / 2.f) radius = height / 2.f;

        const int cornerPoints = 8;
        const float pi = 3.14159265f;

        sf::ConvexShape shape;
        shape.setPointCount(cornerPoints * 4);

        float centers[4][2] = {
            { x + width - radius, y + radius },           // Kanan atas
            { x + width - radius, y + height - radius },  // Kanan bawah
            { x + radius,         y + height - radius },  // Kiri bawah
            { x + radius,         y + radius }            // Kiri atas
        };

        float startAngles[4] = {
            -pi / 2.f,
            0.f,
            pi / 2.f,
            pi
        };

        int index = 0;
        for (int c = 0; c < 4; c++)
        {
            for (int p = 0; p < cornerPoints; p++)
            {
                float angle = startAngles[c] +
                    (pi / 2.f) * static_cast<float>(p) / (cornerPoints - 1);

                float px = centers[c][0] + std::cos(angle) * radius;
                float py = centers[c][1] + std::sin(angle) * radius;

                shape.setPoint(index++, sf::Vector2f(px, py));
            }
        }

        shape.setFillColor(fillColor);
        shape.setOutlineThickness(outlineThickness);
        shape.setOutlineColor(outlineColor);

        window.draw(shape);
    }

    // Menggambar persegi panjang dengan gradasi vertikal
    inline void drawGradientRect(
        sf::RenderWindow& window,
        float x,
        float y,
        float width,
        float height,
        sf::Color topColor,
        sf::Color bottomColor
    )
    {
        sf::VertexArray quad(sf::Quads, 4);

        quad[0] = sf::Vertex(sf::Vector2f(x, y), topColor);
        quad[1] = sf::Vertex(sf::Vector2f(x + width, y), topColor);
        quad[2] = sf::Vertex(sf::Vector2f(x + width, y + height), bottomColor);
        quad[3] = sf::Vertex(sf::Vector2f(x, y + height), bottomColor);

        window.draw(quad);
    }

    // Menggambar cahaya lembut berbentuk lingkaran berlapis
    inline void drawSoftGlow(
        sf::RenderWindow& window,
        float centerX,
        float centerY,
        float maxRadius,
        sf::Color color
    )
    {
        for (int i = 3; i >= 1; i--)
        {
            float ratio = static_cast<float>(i) / 3.f;
            float r = maxRadius * ratio;
            sf::Uint8 alpha = static_cast<sf::Uint8>(
                color.a * (1.f - ratio * 0.65f)
            );

            sf::CircleShape glow(r, 48);
            glow.setOrigin(r, r);
            glow.setPosition(centerX, centerY);
            glow.setFillColor(sf::Color(color.r, color.g, color.b, alpha));
            window.draw(glow);
        }
    }

    // Menengahkan teks tepat pada koordinat (centerX, centerY)
    inline void centerText(sf::Text& text, float centerX, float centerY)
    {
        sf::FloatRect bounds = text.getLocalBounds();
        text.setOrigin(
            bounds.left + bounds.width / 2.f,
            bounds.top + bounds.height / 2.f
        );
        text.setPosition(centerX, centerY);
    }

    // Menggambar badge tombol keyboard (contoh: [R] Restart)
    inline float drawKeyBadge(
        sf::RenderWindow& window,
        const sf::Font& font,
        const std::string& keyLabel,
        const std::string& descLabel,
        float x,
        float y
    )
    {
        sf::Text keyText;
        keyText.setFont(font);
        keyText.setString(keyLabel);
        keyText.setCharacterSize(11);
        keyText.setStyle(sf::Text::Bold);
        keyText.setFillColor(sf::Color(225, 235, 245));

        sf::FloatRect kb = keyText.getLocalBounds();
        float badgeW = kb.width + 16.f;
        float badgeH = 22.f;

        drawRoundedRect(
            window,
            x, y - badgeH / 2.f,
            badgeW, badgeH,
            6.f,
            sf::Color(38, 48, 64),
            1.f,
            sf::Color(85, 105, 130, 160)
        );

        centerText(keyText, x + badgeW / 2.f, y);
        window.draw(keyText);

        sf::Text descText;
        descText.setFont(font);
        descText.setString(descLabel);
        descText.setCharacterSize(13);
        descText.setFillColor(sf::Color(155, 170, 190));

        sf::FloatRect db = descText.getLocalBounds();
        descText.setOrigin(db.left, db.top + db.height / 2.f);
        descText.setPosition(x + badgeW + 8.f, y);
        window.draw(descText);

        return x + badgeW + 8.f + db.width + 20.f;
    }

    // Menggambar ikon bola billiard mini (untuk HUD & daftar bola tersisa)
    inline void drawMiniBall(
        sf::RenderWindow& window,
        const sf::Font& font,
        float x,
        float y,
        float radius,
        int number,
        bool highlight = false
    )
    {
        if (highlight)
        {
            sf::CircleShape ring(radius + 3.f, 24);
            ring.setOrigin(radius + 3.f, radius + 3.f);
            ring.setPosition(x, y);
            ring.setFillColor(sf::Color::Transparent);
            ring.setOutlineThickness(1.8f);
            ring.setOutlineColor(sf::Color(250, 210, 75));
            window.draw(ring);
        }

        bool isStripe = (number >= 9 && number <= 15);
        sf::Color color = getBallColor(number);

        sf::CircleShape base(radius, 24);
        base.setOrigin(radius, radius);
        base.setPosition(x, y);
        base.setFillColor(isStripe ? sf::Color(248, 249, 250) : color);
        base.setOutlineThickness(0.9f);
        base.setOutlineColor(sf::Color(15, 20, 28, 170));
        window.draw(base);

        if (isStripe)
        {
            drawStripeBand(window, x, y, radius - 0.5f, color);
        }

        if (number > 0)
        {
            float innerR = radius * 0.52f;
            sf::CircleShape inner(innerR, 18);
            inner.setOrigin(innerR, innerR);
            inner.setPosition(x, y);
            inner.setFillColor(sf::Color(248, 249, 250));
            window.draw(inner);

            std::stringstream ss;
            ss << number;
            sf::Text numText;
            numText.setFont(font);
            numText.setString(ss.str());
            unsigned int charSize = (number >= 10)
                ? static_cast<unsigned int>(radius * 0.72f)
                : static_cast<unsigned int>(radius * 0.85f);
            if (charSize < 8) charSize = 8;
            numText.setCharacterSize(charSize);
            numText.setStyle(sf::Text::Bold);
            numText.setFillColor(sf::Color(20, 24, 30));
            centerText(numText, x, y - 0.8f);
            window.draw(numText);
        }

        sf::CircleShape shine(radius * 0.28f, 12);
        shine.setOrigin(radius * 0.28f, radius * 0.28f);
        shine.setPosition(x - radius * 0.34f, y - radius * 0.34f);
        shine.setFillColor(sf::Color(255, 255, 255, 130));
        window.draw(shine);
    }
}

#endif
