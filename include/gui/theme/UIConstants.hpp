#pragma once

#include <SFML/Graphics/View.hpp>

#include <SFML/Graphics/Rect.hpp>

namespace medicore::gui::layout
{

// The layout uses these units in both restored and maximized windows.
inline constexpr unsigned int WindowWidth = 1344;
inline constexpr unsigned int WindowHeight = 768;
inline constexpr unsigned int FrameRateLimit = 60;

// Keep the layout in proportion. Application uses this same view to map mouse clicks.
inline sf::View fitWindowView(sf::Vector2u size)
{
    sf::View view(sf::FloatRect({0.0f, 0.0f}, {static_cast<float>(WindowWidth), static_cast<float>(WindowHeight)}));
    if (size.x == 0 || size.y == 0) return view;
    const float windowRatio = static_cast<float>(size.x) / size.y;
    const float layoutRatio = static_cast<float>(WindowWidth) / WindowHeight;
    if (windowRatio > layoutRatio)
    {
        const float width = layoutRatio / windowRatio;
        view.setViewport({{(1.0f - width) / 2.0f, 0.0f}, {width, 1.0f}});
    }
    else
    {
        const float height = windowRatio / layoutRatio;
        view.setViewport({{0.0f, (1.0f - height) / 2.0f}, {1.0f, height}});
    }
    return view;
}

// Structural proportions
inline constexpr float SidebarWidth = 248.0f; // ~18.5% of 1344px matching reference
inline constexpr float HeaderHeight = 88.0f;
inline constexpr float ContentPadding = 28.0f;
inline constexpr float CardSpacing = 16.0f; // Gap between neighbouring cards.
inline constexpr float FieldLabelSpace = 22.0f; // Reserve space above a labelled input.
inline constexpr float FieldGap = 12.0f; // Space from one input to the next label.
inline constexpr float TableTop = 70.0f; // From the top of a titled card to its table.
inline constexpr float CardPadding = 24.0f;
inline constexpr float ButtonHeight = 44.0f;
inline constexpr float InputHeight = 42.0f;
inline constexpr float NavItemHeight = 45.0f;
inline constexpr float NavItemSpacing = 6.0f;
inline constexpr float BorderRadius = 12.0f;
inline constexpr float SmallRadius = 8.0f;
inline constexpr float PillRadius = 14.0f;

// Typography hierarchy
inline constexpr unsigned int FontBrand = 24;
inline constexpr unsigned int FontTitle = 32;
inline constexpr unsigned int FontHeading = 20;
inline constexpr unsigned int FontKpiValue = 40;
inline constexpr unsigned int FontSubheading = 16;
inline constexpr unsigned int FontBody = 14;
inline constexpr unsigned int FontSmall = 13;
inline constexpr unsigned int FontMicro = 11;

// Computed geometry helpers
inline sf::FloatRect getSidebarRect()
{
    return sf::FloatRect({0.0f, 0.0f}, {SidebarWidth, static_cast<float>(WindowHeight)});
}

inline sf::FloatRect getHeaderRect()
{
    return sf::FloatRect(
        {SidebarWidth, 0.0f},
        {static_cast<float>(WindowWidth) - SidebarWidth, HeaderHeight}
    );
}

inline sf::FloatRect getContentAreaRect()
{
    return sf::FloatRect(
        {SidebarWidth + ContentPadding, HeaderHeight + ContentPadding},
        {
            static_cast<float>(WindowWidth) - SidebarWidth - (2.0f * ContentPadding),
            static_cast<float>(WindowHeight) - HeaderHeight - (2.0f * ContentPadding)
        }
    );
}

} // namespace medicore::gui::layout
