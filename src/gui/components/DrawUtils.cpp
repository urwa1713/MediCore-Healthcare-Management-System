#include "gui/components/DrawUtils.hpp"
#include "gui/theme/Theme.hpp"
#include "gui/theme/UIConstants.hpp"

#include <SFML/Graphics/ConvexShape.hpp>
#include <SFML/Graphics/RectangleShape.hpp>
#include <SFML/Graphics/RenderWindow.hpp>
#include <SFML/Graphics/Text.hpp>
#include <SFML/Graphics/VertexArray.hpp>
#include <SFML/Window/Mouse.hpp>
#include <algorithm>
#include <cmath>
#include <cstdint>

using namespace std;

namespace medicore::gui::draw_utils
{
namespace
{
int hoverSuppressionDepth = 0;
thread_local const sf::Font* currentHeadingFont = nullptr;
}

ScopedHeadingFont::ScopedHeadingFont(const sf::Font& font) : previous_(currentHeadingFont)
{
    currentHeadingFont = &font;
}

ScopedHeadingFont::~ScopedHeadingFont()
{
    currentHeadingFont = previous_;
}

const sf::Font& headingFont(const sf::Font& fallback)
{
    return currentHeadingFont ? *currentHeadingFont : fallback;
}

ScopedHoverSuppression::ScopedHoverSuppression()
{
    ++hoverSuppressionDepth;
}

ScopedHoverSuppression::~ScopedHoverSuppression()
{
    --hoverSuppressionDepth;
}

bool pointerOver(const sf::RenderTarget& target, sf::FloatRect bounds, bool previewHovered)
{
    if (hoverSuppressionDepth > 0) return false;
    const auto* window = dynamic_cast<const sf::RenderWindow*>(&target);
    if (!window) return previewHovered;
    if (!window->hasFocus()) return false;
    const auto pixel = sf::Mouse::getPosition(*window);
    return window->getViewport(window->getView()).contains(pixel) &&
        bounds.contains(window->mapPixelToCoords(pixel));
}

void drawHoverHalo(sf::RenderTarget& target, sf::FloatRect bounds, float radius)
{
    // Two low-opacity outlines make a soft edge without changing the hit box.
    drawRoundedRect(target, bounds, radius, sf::Color::Transparent, 5.0f, theme::HoverOuterGlow);
    drawRoundedRect(target, bounds, radius, sf::Color::Transparent, 2.5f, theme::FocusHalo);
}

void drawText(sf::RenderTarget& target, sf::Text text)
{
    const auto& view = target.getView();
    const auto pixels = target.getViewport(view).size;
    if (pixels.x <= 0 || pixels.y <= 0) return;

    // A 14-unit label at 150% needs a fresh 21-pixel font from the TTF file.
    // Undo the view zoom on the new glyphs so they are not enlarged twice.
    const float zoom = pixels.y / view.getSize().y;
    const auto size = static_cast<unsigned int>(round(text.getCharacterSize() * zoom));
    if (size > 0 && size != text.getCharacterSize())
    {
        const float width = text.getLocalBounds().size.x;
        const float outline = text.getOutlineThickness();
        text.setCharacterSize(size);
        text.setOutlineThickness(outline * zoom);
        const float newWidth = text.getLocalBounds().size.x / zoom;
        // Keep long strings inside the box measured by the layout.
        const float fit = width > 0 && newWidth > width + 2 ? width / newWidth : 1.0f;
        text.setScale({fit / zoom, 1.0f / zoom});
    }
    // Snap to a physical pixel, including the margins of a resized window.
    const auto pixel = target.mapCoordsToPixel(text.getPosition());
    text.setPosition(target.mapPixelToCoords(pixel));
    target.draw(text);
}

void drawTitleGlow(sf::RenderTarget& target, const sf::Text& text)
{
    // A soft rose outline behind the original text keeps the letters sharp.
    auto halo = text;
    halo.setFillColor(sf::Color::Transparent);
    halo.setOutlineColor(theme::TitleGlow);
    halo.setOutlineThickness(2.0f);
    drawText(target, halo);
    drawText(target, text);
}

void drawSegment(sf::RenderTarget& target, sf::Vector2f start, sf::Vector2f end, float width, sf::Color color)
{
    const auto delta = end - start;
    sf::RectangleShape segment({std::hypot(delta.x, delta.y), width});
    segment.setOrigin({0.0f, width / 2.0f});
    segment.setPosition(start);
    segment.setRotation(sf::radians(std::atan2(delta.y, delta.x)));
    segment.setFillColor(color);
    target.draw(segment);
}

void drawRoundedRect(
    sf::RenderTarget& target,
    const sf::FloatRect& bounds,
    float radius,
    sf::Color fillColor,
    float outlineThickness,
    sf::Color outlineColor,
    std::optional<sf::Color> bottomColor)
{
    if (bounds.size.x <= 0.0f || bounds.size.y <= 0.0f)
    {
        return;
    }

    float maxR = 0.5f * ((bounds.size.x < bounds.size.y) ? bounds.size.x : bounds.size.y);
    float r = (radius < 0.0f) ? 0.0f : ((radius > maxR) ? maxR : radius);

    constexpr int kCornerPoints = 6;
    constexpr float kHalfPi = 1.57079632679f;

    sf::ConvexShape shape(static_cast<std::size_t>(kCornerPoints * 4));

    const float left = bounds.position.x;
    const float top = bounds.position.y;
    const float right = left + bounds.size.x;
    const float bottom = top + bounds.size.y;

    const sf::Vector2f centers[4] = {
        {right - r, top + r},     // Top-right
        {right - r, bottom - r},  // Bottom-right
        {left + r, bottom - r},   // Bottom-left
        {left + r, top + r}       // Top-left
    };

    const float startAngles[4] = {
        -kHalfPi,
        0.0f,
        kHalfPi,
        2.0f * kHalfPi
    };

    std::size_t pointIndex = 0;
    for (int corner = 0; corner < 4; ++corner)
    {
        for (int step = 0; step < kCornerPoints; ++step)
        {
            const float t = static_cast<float>(step) / static_cast<float>(kCornerPoints - 1);
            const float angle = startAngles[corner] + t * kHalfPi;
            const float px = centers[corner].x + r * std::cos(angle);
            const float py = centers[corner].y + r * std::sin(angle);
            shape.setPoint(pointIndex++, {px, py});
        }
    }

    if (bottomColor)
    {
        sf::VertexArray gradient(sf::PrimitiveType::Triangles);
        const auto vertex = [&](sf::Vector2f p)
        {
            const float fraction = (p.y - top) / bounds.size.y;
            const auto mix = [fraction](unsigned char a, unsigned char b)
            {
                return static_cast<unsigned char>(a + (b - a) * fraction);
            };
            return sf::Vertex{p, sf::Color(mix(fillColor.r, bottomColor->r), mix(fillColor.g, bottomColor->g),
                                           mix(fillColor.b, bottomColor->b), mix(fillColor.a, bottomColor->a))};
        };
        for (std::size_t i = 0; i < shape.getPointCount(); ++i)
        {
            gradient.append(vertex(bounds.position + bounds.size / 2.0f));
            gradient.append(vertex(shape.getPoint(i)));
            gradient.append(vertex(shape.getPoint((i + 1) % shape.getPointCount())));
        }
        target.draw(gradient);
    }
    shape.setFillColor(bottomColor ? sf::Color::Transparent : fillColor);
    if (outlineThickness > 0.0f)
    {
        shape.setOutlineThickness(outlineThickness);
        shape.setOutlineColor(outlineColor);
    }

    target.draw(shape);
}

void drawGlassBackdrop(sf::RenderTarget& target)
{
    // Bake diffuse burgundy lighting once. Translucent panels reveal the same backdrop.
    static const auto backdrop = []
    {
        constexpr int columns = 32;
        constexpr int rows = 20;
        sf::VertexArray mesh(sf::PrimitiveType::Triangles);
        const auto vertex = [](int column, int row)
        {
            const sf::Vector2f point{column * (float(layout::WindowWidth) / columns),
                                     row * (float(layout::WindowHeight) / rows)};
            const auto light = [&](sf::Vector2f center, sf::Vector2f radius)
            {
                const float x = (point.x - center.x) / radius.x;
                const float y = (point.y - center.y) / radius.y;
                return std::exp(-(x * x + y * y));
            };
            const float amount = std::min(0.75f,
                0.58f * light({410.0f, 150.0f}, {450.0f, 145.0f}) +
                0.63f * light({1030.0f, 315.0f}, {325.0f, 205.0f}) +
                0.48f * light({625.0f, 685.0f}, {450.0f, 140.0f}) +
                0.48f * light({40.0f, 460.0f}, {300.0f, 250.0f}));
            const auto base = theme::MainBackground;
            const auto tint = theme::CardBorderHover;
            const auto mix = [amount](std::uint8_t a, std::uint8_t b)
            {
                return static_cast<std::uint8_t>(a + (b - a) * amount);
            };
            return sf::Vertex{point, sf::Color(mix(base.r, tint.r), mix(base.g, tint.g), mix(base.b, tint.b))};
        };
        for (int row = 0; row < rows; ++row)
            for (int column = 0; column < columns; ++column)
            {
                const auto topLeft = vertex(column, row);
                const auto topRight = vertex(column + 1, row);
                const auto bottomLeft = vertex(column, row + 1);
                const auto bottomRight = vertex(column + 1, row + 1);
                mesh.append(topLeft);
                mesh.append(topRight);
                mesh.append(bottomLeft);
                mesh.append(topRight);
                mesh.append(bottomRight);
                mesh.append(bottomLeft);
            }
        return mesh;
    }();
    target.draw(backdrop);
}

void drawGlassSheen(sf::RenderTarget& target, const sf::FloatRect& bounds, float radius)
{
    auto reflection = theme::WhiteText;
    reflection.a = 15;
    auto clear = reflection;
    clear.a = 0;
    drawRoundedRect(target, bounds, radius, reflection, 0.0f, sf::Color::Transparent, clear);
}

void drawGlassPanel(sf::RenderTarget& target, const sf::FloatRect& bounds, float radius,
                    sf::Color top, sf::Color bottom, sf::Color border)
{
    top.a = 150;
    bottom.a = 195;
    // A quiet rose rim comes from the existing text and border colors.
    const auto reflect = [](auto channel, auto highlight)
    {
        return static_cast<decltype(channel)>(channel + (highlight - channel) * 0.24f);
    };
    border.r = reflect(border.r, theme::WhiteText.r);
    border.g = reflect(border.g, theme::WhiteText.g);
    border.b = reflect(border.b, theme::WhiteText.b);
    drawRoundedRect(target, bounds, radius, top, 1.0f, border, bottom);
    drawGlassSheen(target, bounds, radius);
}

void drawSoftShadow(
    sf::RenderTarget& target,
    const sf::FloatRect& bounds,
    float radius,
    bool elevated)
{
    if (bounds.size.x <= 0.0f || bounds.size.y <= 0.0f)
    {
        return;
    }

    const int passes = elevated ? 4 : 3;
    for (int i = passes; i >= 1; --i)
    {
        const float spread = static_cast<float>(i) * (elevated ? 2.2f : 1.6f);
        const float offsetY = elevated
            ? (2.0f + static_cast<float>(i) * 1.4f)
            : (1.5f + static_cast<float>(i) * 1.1f);
        const unsigned char alpha = static_cast<unsigned char>(
            elevated ? (20 / i + 8) : (15 / i + 6)
        );
        const sf::FloatRect shadowBounds(
            {bounds.position.x - spread * 0.4f, bounds.position.y + offsetY - spread * 0.2f},
            {bounds.size.x + spread * 0.8f, bounds.size.y + spread * 0.7f}
        );
        drawRoundedRect(
            target,
            shadowBounds,
            radius + spread * 0.35f,
            sf::Color(0x05, 0x02, 0x04, alpha)
        );
    }
}

string fitTextToWidth(
    const sf::Font& font,
    const string& text,
    unsigned int characterSize,
    float maxWidth)
{
    if (maxWidth <= 0.0f || text.empty())
    {
        return "";
    }

    sf::Text probe(font, sf::String::fromUtf8(text.begin(), text.end()), characterSize);
    if (probe.getLocalBounds().size.x <= maxWidth)
    {
        return text;
    }

    const string ellipsis = "...";
    string candidate = text;
    while (!candidate.empty())
    {
        candidate.pop_back();
        const string withEllipsis = candidate + ellipsis;
        probe.setString(sf::String::fromUtf8(withEllipsis.begin(), withEllipsis.end()));
        if (probe.getLocalBounds().size.x <= maxWidth)
        {
            return withEllipsis;
        }
    }

    return "";
}

} // namespace medicore::gui::draw_utils
