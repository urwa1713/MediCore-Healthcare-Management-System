#include "gui/components/IconRenderer.hpp"

#include "gui/components/DrawUtils.hpp"

#include <SFML/Graphics/CircleShape.hpp>
#include <SFML/Graphics/ConvexShape.hpp>
#include <SFML/Graphics/RectangleShape.hpp>
#include <cmath>

using namespace std;

namespace medicore::gui::icons
{

namespace
{

constexpr float kPi = 3.14159265359f;
constexpr float kDegToRad = kPi / 180.0f;

void drawLine(sf::RenderTarget& target,
              sf::Vector2f a,
              sf::Vector2f b,
              float thickness,
              sf::Color color)
{
    const float dx = b.x - a.x;
    const float dy = b.y - a.y;
    const float len = std::sqrt(dx * dx + dy * dy);
    if (len < 0.001f)
    {
        return;
    }

    const float angleDeg = std::atan2(dy, dx) * 180.0f / kPi;
    sf::RectangleShape rect({len, thickness});
    rect.setOrigin({0.0f, thickness * 0.5f});
    rect.setPosition(a);
    rect.setRotation(sf::degrees(angleDeg));
    rect.setFillColor(color);
    target.draw(rect);

    const float r = thickness * 0.5f;
    sf::CircleShape cap(r);
    cap.setOrigin({r, r});
    cap.setFillColor(color);
    cap.setPosition(a);
    target.draw(cap);
    cap.setPosition(b);
    target.draw(cap);
}

void drawArc(sf::RenderTarget& target,
             sf::Vector2f center,
             float rx,
             float ry,
             float startDeg,
             float endDeg,
             float thickness,
             sf::Color color,
             int segments = 16)
{
    if (segments < 2)
    {
        segments = 2;
    }

    sf::Vector2f prev;
    for (int i = 0; i <= segments; ++i)
    {
        const float t = static_cast<float>(i) / static_cast<float>(segments);
        const float rad = (startDeg + t * (endDeg - startDeg)) * kDegToRad;
        const sf::Vector2f pt(center.x + rx * std::cos(rad), center.y + ry * std::sin(rad));
        if (i > 0)
        {
            drawLine(target, prev, pt, thickness, color);
        }
        prev = pt;
    }
}

void drawCircleOutline(sf::RenderTarget& target,
                       sf::Vector2f center,
                       float radius,
                       float thickness,
                       sf::Color color)
{
    sf::CircleShape c(radius);
    c.setOrigin({radius, radius});
    c.setPosition(center);
    c.setFillColor(sf::Color::Transparent);
    c.setOutlineThickness(thickness);
    c.setOutlineColor(color);
    target.draw(c);
}

} // namespace

void drawTreeOutline(sf::RenderTarget& target, sf::Vector2f topLeft, float size, sf::Color color, float stroke)
{
    // One parent and two children use the same line and circle helpers as the route icon.
    const auto root = topLeft + sf::Vector2f{size * 0.5f, size * 0.2f};
    const auto left = topLeft + sf::Vector2f{size * 0.2f, size * 0.8f};
    const auto right = topLeft + sf::Vector2f{size * 0.8f, size * 0.8f};
    drawLine(target, root, left, stroke, color);
    drawLine(target, root, right, stroke, color);
    for (const auto point : {root, left, right})
    {
        sf::CircleShape node(size * 0.13f);
        node.setOrigin({node.getRadius(), node.getRadius()});
        node.setPosition(point);
        node.setFillColor(color);
        target.draw(node);
    }
}

void drawReportOutline(sf::RenderTarget& target, sf::Vector2f topLeft, float size, sf::Color color, float stroke)
{
    const auto p = topLeft + sf::Vector2f{size * 0.16f, size * 0.08f};
    draw_utils::drawRoundedRect(target, {p, {size * 0.68f, size * 0.84f}},
                                2.0f, sf::Color::Transparent, stroke, color);
    for (int i = 0; i < 3; ++i)
    {
        const auto base = p + sf::Vector2f{size * (0.17f + 0.17f * i), size * 0.63f};
        drawLine(target, base, base - sf::Vector2f{0, size * (0.13f + i * 0.10f)}, stroke, color);
    }
}

void drawHouse(sf::RenderTarget& target, sf::Vector2f topLeft, float size, sf::Color color, float stroke)
{
    const float s = size / 20.0f;
    const sf::Vector2f peak(topLeft.x + 10.0f * s, topLeft.y + 2.0f * s);
    const sf::Vector2f roofLeft(topLeft.x + 2.0f * s, topLeft.y + 9.2f * s);
    const sf::Vector2f roofRight(topLeft.x + 18.0f * s, topLeft.y + 9.2f * s);

    drawLine(target, roofLeft, peak, stroke, color);
    drawLine(target, peak, roofRight, stroke, color);

    const float wallL = topLeft.x + 4.0f * s;
    const float wallR = topLeft.x + 16.0f * s;
    const float wallTop = topLeft.y + 8.0f * s;
    const float base = topLeft.y + 17.5f * s;

    drawLine(target, {wallL, wallTop}, {wallL, base}, stroke, color);
    drawLine(target, {wallR, wallTop}, {wallR, base}, stroke, color);
    drawLine(target, {wallL, base}, {wallR, base}, stroke, color);

    // Doorway centered at bottom
    const float doorL = topLeft.x + 8.0f * s;
    const float doorR = topLeft.x + 12.0f * s;
    const float doorTop = topLeft.y + 11.8f * s;
    drawLine(target, {doorL, base}, {doorL, doorTop}, stroke, color);
    drawLine(target, {doorL, doorTop}, {doorR, doorTop}, stroke, color);
    drawLine(target, {doorR, doorTop}, {doorR, base}, stroke, color);
}

void drawPatientsTwo(sf::RenderTarget& target, sf::Vector2f topLeft, float size, sf::Color color, float stroke)
{
    const float s = size / 20.0f;

    // Front person (left)
    drawCircleOutline(target, {topLeft.x + 7.2f * s, topLeft.y + 6.0f * s}, 3.0f * s, stroke, color);
    drawArc(target, {topLeft.x + 7.2f * s, topLeft.y + 17.2f * s}, 5.2f * s, 4.6f * s, 190.0f, 350.0f, stroke, color, 14);

    // Secondary person (right, offset back)
    drawCircleOutline(target, {topLeft.x + 13.8f * s, topLeft.y + 6.5f * s}, 2.4f * s, stroke, color);
    drawArc(target, {topLeft.x + 13.8f * s, topLeft.y + 16.8f * s}, 4.2f * s, 3.8f * s, 265.0f, 350.0f, stroke, color, 10);
}

void drawPersonSingle(sf::RenderTarget& target, sf::Vector2f topLeft, float size, sf::Color color, float stroke)
{
    const float s = size / 20.0f;
    drawCircleOutline(target, {topLeft.x + 10.0f * s, topLeft.y + 6.0f * s}, 3.4f * s, stroke, color);
    drawArc(target, {topLeft.x + 10.0f * s, topLeft.y + 17.8f * s}, 6.2f * s, 5.2f * s, 190.0f, 350.0f, stroke, color, 16);
}

void drawPersonPlus(sf::RenderTarget& target, sf::Vector2f topLeft, float size, sf::Color color, float stroke)
{
    const float s = size / 20.0f;
    drawCircleOutline(target, {topLeft.x + 8.0f * s, topLeft.y + 6.0f * s}, 3.2f * s, stroke, color);
    drawArc(target, {topLeft.x + 8.0f * s, topLeft.y + 17.6f * s}, 5.8f * s, 4.8f * s, 190.0f, 350.0f, stroke, color, 14);

    // Small '+' on the right
    const float px = topLeft.x + 16.0f * s;
    const float py = topLeft.y + 11.5f * s;
    const float arm = 2.6f * s;
    drawLine(target, {px - arm, py}, {px + arm, py}, stroke, color);
    drawLine(target, {px, py - arm}, {px, py + arm}, stroke, color);
}

void drawStethoscope(sf::RenderTarget& target, sf::Vector2f topLeft, float size, sf::Color color, float stroke)
{
    const float s = size / 20.0f;
    // Earpiece tips + U-loop
    drawLine(target, {topLeft.x + 4.8f * s, topLeft.y + 2.5f * s}, {topLeft.x + 4.8f * s, topLeft.y + 7.5f * s}, stroke, color);
    drawLine(target, {topLeft.x + 11.2f * s, topLeft.y + 2.5f * s}, {topLeft.x + 11.2f * s, topLeft.y + 7.5f * s}, stroke, color);
    drawArc(target, {topLeft.x + 8.0f * s, topLeft.y + 7.5f * s}, 3.2f * s, 3.2f * s, 0.0f, 180.0f, stroke, color, 12);

    // Downward tube curving right up to the chest piece diaphragm
    drawLine(target, {topLeft.x + 8.0f * s, topLeft.y + 10.7f * s}, {topLeft.x + 8.0f * s, topLeft.y + 13.8f * s}, stroke, color);
    drawArc(target, {topLeft.x + 11.5f * s, topLeft.y + 13.8f * s}, 3.5f * s, 3.5f * s, 0.0f, 180.0f, stroke, color, 12);
    drawLine(target, {topLeft.x + 15.0f * s, topLeft.y + 13.8f * s}, {topLeft.x + 15.0f * s, topLeft.y + 10.5f * s}, stroke, color);

    drawCircleOutline(target, {topLeft.x + 15.0f * s, topLeft.y + 8.4f * s}, 2.1f * s, stroke, color);
}

void drawSearchMedical(sf::RenderTarget& target, sf::Vector2f topLeft, float size, sf::Color color, float stroke)
{
    const float s = size / 20.0f;
    const sf::Vector2f center(topLeft.x + 8.5f * s, topLeft.y + 8.5f * s);
    const float r = 5.6f * s;

    drawCircleOutline(target, center, r, stroke, color);

    // Small medical '+' inside lens
    const float plusArm = 2.6f * s;
    drawLine(target, {center.x - plusArm, center.y}, {center.x + plusArm, center.y}, stroke * 0.9f, color);
    drawLine(target, {center.x, center.y - plusArm}, {center.x, center.y + plusArm}, stroke * 0.9f, color);

    // Diagonal handle
    const float hStart = 0.7071f * r;
    drawLine(
        target,
        {center.x + hStart, center.y + hStart},
        {topLeft.x + 17.5f * s, topLeft.y + 17.5f * s},
        stroke * 1.1f,
        color
    );
}

void drawCalendar(sf::RenderTarget& target, sf::Vector2f topLeft, float size, sf::Color color, float stroke)
{
    const float s = size / 20.0f;
    draw_utils::drawRoundedRect(
        target,
        {{topLeft.x + 2.5f * s, topLeft.y + 4.0f * s}, {15.0f * s, 13.8f * s}},
        2.4f * s,
        sf::Color::Transparent,
        stroke,
        color
    );

    // Top divider bar
    drawLine(target, {topLeft.x + 2.8f * s, topLeft.y + 8.6f * s}, {topLeft.x + 17.2f * s, topLeft.y + 8.6f * s}, stroke * 0.9f, color);

    // Top binding rings
    drawLine(target, {topLeft.x + 6.5f * s, topLeft.y + 2.0f * s}, {topLeft.x + 6.5f * s, topLeft.y + 5.2f * s}, stroke, color);
    drawLine(target, {topLeft.x + 13.5f * s, topLeft.y + 2.0f * s}, {topLeft.x + 13.5f * s, topLeft.y + 5.2f * s}, stroke, color);
}

void drawCalendarCheck(sf::RenderTarget& target, sf::Vector2f topLeft, float size, sf::Color color, float stroke)
{
    drawCalendar(target, topLeft, size, color, stroke);

    const float s = size / 20.0f;
    const sf::Vector2f p1(topLeft.x + 6.8f * s, topLeft.y + 13.0f * s);
    const sf::Vector2f p2(topLeft.x + 9.2f * s, topLeft.y + 15.2f * s);
    const sf::Vector2f p3(topLeft.x + 13.5f * s, topLeft.y + 10.8f * s);
    drawLine(target, p1, p2, stroke, color);
    drawLine(target, p2, p3, stroke, color);
}

void drawCalendarClock(sf::RenderTarget& target, sf::Vector2f topLeft, float size, sf::Color color, float stroke)
{
    const float s = size / 20.0f;
    // Left-shifted calendar frame + clock badge on bottom right
    draw_utils::drawRoundedRect(
        target,
        {{topLeft.x + 1.8f * s, topLeft.y + 3.8f * s}, {13.2f * s, 12.2f * s}},
        2.0f * s,
        sf::Color::Transparent,
        stroke,
        color
    );
    drawLine(target, {topLeft.x + 2.0f * s, topLeft.y + 7.8f * s}, {topLeft.x + 14.8f * s, topLeft.y + 7.8f * s}, stroke * 0.9f, color);
    drawLine(target, {topLeft.x + 5.2f * s, topLeft.y + 1.8f * s}, {topLeft.x + 5.2f * s, topLeft.y + 4.8f * s}, stroke, color);
    drawLine(target, {topLeft.x + 11.4f * s, topLeft.y + 1.8f * s}, {topLeft.x + 11.4f * s, topLeft.y + 4.8f * s}, stroke, color);

    // Overlapped clock at bottom-right
    const sf::Vector2f clockCenter(topLeft.x + 14.2f * s, topLeft.y + 14.2f * s);
    sf::CircleShape mask(4.2f * s);
    mask.setOrigin({4.2f * s, 4.2f * s});
    mask.setPosition(clockCenter);
    mask.setFillColor(sf::Color::White);
    target.draw(mask);

    drawCircleOutline(target, clockCenter, 4.0f * s, stroke * 0.95f, color);
    drawLine(target, clockCenter, {clockCenter.x, clockCenter.y - 2.1f * s}, stroke * 0.85f, color);
    drawLine(target, clockCenter, {clockCenter.x + 1.8f * s, clockCenter.y + 0.5f * s}, stroke * 0.85f, color);
}

void drawSiren(sf::RenderTarget& target, sf::Vector2f topLeft, float size, sf::Color color, float stroke)
{
    const float s = size / 20.0f;
    const float cx = topLeft.x + 10.0f * s;

    // Siren dome arch
    drawArc(target, {cx, topLeft.y + 10.8f * s}, 4.2f * s, 4.4f * s, 180.0f, 360.0f, stroke, color, 14);
    drawLine(target, {cx - 4.2f * s, topLeft.y + 10.8f * s}, {cx - 4.8f * s, topLeft.y + 15.2f * s}, stroke, color);
    drawLine(target, {cx + 4.2f * s, topLeft.y + 10.8f * s}, {cx + 4.8f * s, topLeft.y + 15.2f * s}, stroke, color);

    // Base platform
    drawLine(target, {topLeft.x + 3.2f * s, topLeft.y + 15.4f * s}, {topLeft.x + 16.8f * s, topLeft.y + 15.4f * s}, stroke, color);
    drawLine(target, {topLeft.x + 2.5f * s, topLeft.y + 17.6f * s}, {topLeft.x + 17.5f * s, topLeft.y + 17.6f * s}, stroke, color);

    // Radiating light rays around top/sides
    drawLine(target, {cx, topLeft.y + 2.0f * s}, {cx, topLeft.y + 4.2f * s}, stroke * 0.9f, color);
    drawLine(target, {topLeft.x + 4.2f * s, topLeft.y + 4.2f * s}, {topLeft.x + 5.7f * s, topLeft.y + 5.8f * s}, stroke * 0.9f, color);
    drawLine(target, {topLeft.x + 15.8f * s, topLeft.y + 4.2f * s}, {topLeft.x + 14.3f * s, topLeft.y + 5.8f * s}, stroke * 0.9f, color);
    drawLine(target, {topLeft.x + 1.8f * s, topLeft.y + 9.8f * s}, {topLeft.x + 3.8f * s, topLeft.y + 9.8f * s}, stroke * 0.9f, color);
    drawLine(target, {topLeft.x + 16.2f * s, topLeft.y + 9.8f * s}, {topLeft.x + 18.2f * s, topLeft.y + 9.8f * s}, stroke * 0.9f, color);
}

void drawRouteBranch(sf::RenderTarget& target, sf::Vector2f topLeft, float size, sf::Color color, float stroke)
{
    const float s = size / 20.0f;
    const sf::Vector2f leftNode(topLeft.x + 4.2f * s, topLeft.y + 10.0f * s);
    const sf::Vector2f topRight(topLeft.x + 15.5f * s, topLeft.y + 5.2f * s);
    const sf::Vector2f botRight(topLeft.x + 15.5f * s, topLeft.y + 14.8f * s);
    const sf::Vector2f junction(topLeft.x + 9.5f * s, topLeft.y + 10.0f * s);

    drawLine(target, {leftNode.x + 2.2f * s, leftNode.y}, junction, stroke, color);
    drawLine(target, junction, {topRight.x - 2.2f * s, topRight.y}, stroke, color);
    drawLine(target, junction, {botRight.x - 2.2f * s, botRight.y}, stroke, color);

    drawCircleOutline(target, leftNode, 2.2f * s, stroke, color);
    drawCircleOutline(target, topRight, 2.2f * s, stroke, color);
    drawCircleOutline(target, botRight, 2.2f * s, stroke, color);
}

void drawGear(sf::RenderTarget& target, sf::Vector2f topLeft, float size, sf::Color color, float stroke)
{
    const float s = size / 20.0f;
    const sf::Vector2f center(topLeft.x + 10.0f * s, topLeft.y + 10.0f * s);

    drawCircleOutline(target, center, 2.7f * s, stroke, color);
    drawCircleOutline(target, center, 5.6f * s, stroke, color);

    // 8 radial gear teeth extending from outer ring
    for (int i = 0; i < 8; ++i)
    {
        const float angle = static_cast<float>(i) * 45.0f * kDegToRad;
        const sf::Vector2f p1(center.x + 5.8f * s * std::cos(angle), center.y + 5.8f * s * std::sin(angle));
        const sf::Vector2f p2(center.x + 7.9f * s * std::cos(angle), center.y + 7.9f * s * std::sin(angle));
        drawLine(target, p1, p2, stroke * 1.15f, color);
    }
}

void drawDatabaseCylinder(sf::RenderTarget& target, sf::Vector2f topLeft, float size, sf::Color color, float stroke)
{
    const float s = size / 20.0f;
    const float cx = topLeft.x + 10.0f * s;
    const float rx = 6.2f * s;
    const float ry = 2.2f * s;

    // Top full ellipse
    drawArc(target, {cx, topLeft.y + 5.0f * s}, rx, ry, 0.0f, 360.0f, stroke * 0.9f, color, 20);
    // Vertical walls
    drawLine(target, {cx - rx, topLeft.y + 5.0f * s}, {cx - rx, topLeft.y + 15.0f * s}, stroke, color);
    drawLine(target, {cx + rx, topLeft.y + 5.0f * s}, {cx + rx, topLeft.y + 15.0f * s}, stroke, color);
    // Middle & bottom curved arcs
    drawArc(target, {cx, topLeft.y + 10.0f * s}, rx, ry, 0.0f, 180.0f, stroke * 0.9f, color, 14);
    drawArc(target, {cx, topLeft.y + 15.0f * s}, rx, ry, 0.0f, 180.0f, stroke * 0.9f, color, 14);
}

void drawRefresh(sf::RenderTarget& target, sf::Vector2f topLeft, float size, sf::Color color, float stroke)
{
    const float s = size / 16.0f;
    const sf::Vector2f center(topLeft.x + 8.0f * s, topLeft.y + 8.0f * s);
    const float r = 5.8f * s;

    // Two open circular arcs
    drawArc(target, center, r, r, 205.0f, 340.0f, stroke, color, 12);
    drawArc(target, center, r, r, 25.0f, 160.0f, stroke, color, 12);

    // Top-right arrowhead
    const sf::Vector2f tip1(center.x + r * std::cos(340.0f * kDegToRad),
                            center.y + r * std::sin(340.0f * kDegToRad));
    drawLine(target, tip1, {tip1.x - 3.0f * s, tip1.y - 0.5f * s}, stroke, color);
    drawLine(target, tip1, {tip1.x + 0.4f * s, tip1.y - 3.0f * s}, stroke, color);

    // Bottom-left arrowhead
    const sf::Vector2f tip2(center.x + r * std::cos(160.0f * kDegToRad),
                            center.y + r * std::sin(160.0f * kDegToRad));
    drawLine(target, tip2, {tip2.x + 3.0f * s, tip2.y + 0.5f * s}, stroke, color);
    drawLine(target, tip2, {tip2.x - 0.4f * s, tip2.y + 3.0f * s}, stroke, color);
}

void drawDoctorProfile(sf::RenderTarget& target, sf::Vector2f topLeft, float size, sf::Color color, float stroke)
{
    const float s = size / 20.0f;
    // Head circle
    drawCircleOutline(target, {topLeft.x + 10.0f * s, topLeft.y + 5.6f * s}, 3.1f * s, stroke * 0.9f, color);
    // Shoulders arc
    drawArc(target, {topLeft.x + 10.0f * s, topLeft.y + 17.5f * s}, 6.2f * s, 5.8f * s, 195.0f, 345.0f, stroke, color, 16);
    // Stethoscope draped on chest (V/U loop + chest piece)
    drawArc(target, {topLeft.x + 10.0f * s, topLeft.y + 11.8f * s}, 2.8f * s, 3.6f * s, 10.0f, 170.0f, stroke * 0.85f, color, 12);
    drawLine(target, {topLeft.x + 10.0f * s, topLeft.y + 15.4f * s}, {topLeft.x + 10.0f * s, topLeft.y + 17.4f * s}, stroke * 0.85f, color);
    drawCircleOutline(target, {topLeft.x + 10.0f * s, topLeft.y + 17.8f * s}, 1.0f * s, stroke * 0.75f, color);
}

void drawDocumentPerson(sf::RenderTarget& target, sf::Vector2f topLeft, float size, sf::Color color, float stroke)
{
    const float s = size / 20.0f;
    const float x0 = topLeft.x + 4.0f * s;
    const float x1 = topLeft.x + 16.0f * s;
    const float fold = 4.0f * s;
    const float y0 = topLeft.y + 2.5f * s;
    const float y1 = topLeft.y + 17.5f * s;

    // Document outline with folded top-right corner
    drawLine(target, {x0, y0}, {x1 - fold, y0}, stroke, color);
    drawLine(target, {x1 - fold, y0}, {x1, y0 + fold}, stroke, color);
    drawLine(target, {x1, y0 + fold}, {x1, y1}, stroke, color);
    drawLine(target, {x1, y1}, {x0, y1}, stroke, color);
    drawLine(target, {x0, y1}, {x0, y0}, stroke, color);
    // Fold crease
    drawLine(target, {x1 - fold, y0}, {x1 - fold, y0 + fold}, stroke * 0.8f, color);
    drawLine(target, {x1 - fold, y0 + fold}, {x1, y0 + fold}, stroke * 0.8f, color);

    // Small person/record symbol inside document
    drawCircleOutline(target, {topLeft.x + 9.2f * s, topLeft.y + 9.2f * s}, 1.7f * s, stroke * 0.8f, color);
    drawArc(target, {topLeft.x + 9.2f * s, topLeft.y + 15.0f * s}, 3.0f * s, 2.5f * s, 195.0f, 345.0f, stroke * 0.8f, color, 10);
}

} // namespace medicore::gui::icons
