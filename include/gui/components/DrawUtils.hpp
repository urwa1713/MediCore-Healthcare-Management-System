#pragma once

#include <SFML/Graphics/Color.hpp>
#include <SFML/Graphics/Font.hpp>
#include <SFML/Graphics/Rect.hpp>
#include <SFML/Graphics/RenderTarget.hpp>
#include <SFML/Graphics/Text.hpp>
#include <string>
#include <optional>

namespace medicore::gui
{

/**
 * @brief Shared SFML 3.1.0 drawing primitives (rounded rectangles, shadows, text truncation).
 */
namespace draw_utils
{
// Uses one heading font across the shared components during an application frame.
class ScopedHeadingFont
{
public:
    explicit ScopedHeadingFont(const sf::Font& font);
    ~ScopedHeadingFont();

    ScopedHeadingFont(const ScopedHeadingFont&) = delete;
    ScopedHeadingFont& operator=(const ScopedHeadingFont&) = delete;

private:
    const sf::Font* previous_;
};

const sf::Font& headingFont(const sf::Font& fallback);

/** Temporarily disables cursor hover visuals for controls behind an open modal. */
class ScopedHoverSuppression
{
public:
    ScopedHoverSuppression();
    ~ScopedHoverSuppression();

    ScopedHoverSuppression(const ScopedHoverSuppression&) = delete;
    ScopedHoverSuppression& operator=(const ScopedHoverSuppression&) = delete;
};

// Draw glyphs at the actual window resolution while keeping layout coordinates unchanged.
void drawText(sf::RenderTarget& target, sf::Text text);
void drawTitleGlow(sf::RenderTarget& target, const sf::Text& text);
// Use the same logical coordinates as mouse clicks, including after a resize.
bool pointerOver(const sf::RenderTarget& target, sf::FloatRect bounds, bool previewHovered = false);
void drawHoverHalo(sf::RenderTarget& target, sf::FloatRect bounds, float radius);

void drawSegment(sf::RenderTarget& target, sf::Vector2f start, sf::Vector2f end, float width, sf::Color color);

void drawRoundedRect(
    sf::RenderTarget& target,
    const sf::FloatRect& bounds,
    float radius,
    sf::Color fillColor,
    float outlineThickness = 0.0f,
    sf::Color outlineColor = sf::Color::Transparent,
    std::optional<sf::Color> bottomColor = std::nullopt
);

// Shared frost treatment using the existing theme colors.
void drawGlassBackdrop(sf::RenderTarget& target);
void drawGlassPanel(sf::RenderTarget& target, const sf::FloatRect& bounds, float radius,
                    sf::Color top, sf::Color bottom, sf::Color border);
void drawGlassSheen(sf::RenderTarget& target, const sf::FloatRect& bounds, float radius);

/**
 * @brief Renders a multi-layered soft ambient drop shadow beneath cards and buttons.
 */
void drawSoftShadow(
    sf::RenderTarget& target,
    const sf::FloatRect& bounds,
    float radius,
    bool elevated = false
);

/**
 * @brief Clips `text` with "..." if its rendered pixel width exceeds `maxWidth`.
 */
std::string fitTextToWidth(
    const sf::Font& font,
    const std::string& text,
    unsigned int characterSize,
    float maxWidth
);

} // namespace draw_utils

} // namespace medicore::gui
