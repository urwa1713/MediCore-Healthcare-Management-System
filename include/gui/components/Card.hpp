#pragma once

#include <SFML/Graphics/Font.hpp>
#include <SFML/Graphics/Rect.hpp>
#include <SFML/Graphics/RenderTarget.hpp>
#include <string>

namespace medicore::gui
{

/**
 * @brief Reusable rounded white panel component with subtle shadow, warm border,
 *        optional heading, and optional subtitle.
 */
class Card
{
public:
    Card() = default;
    Card(sf::FloatRect bounds,
         const std::string& heading = "",
         const std::string& subtitle = "");

    void setBounds(sf::FloatRect bounds);
    void setHeading(const std::string& heading);
    void setSubtitle(const std::string& subtitle);
    void setHovered(bool hovered);
    void setShowHeaderDivider(bool showDivider);

    sf::FloatRect getBounds() const;
    sf::FloatRect getInnerContentBounds() const;

    void render(sf::RenderTarget& target, const sf::Font& font) const;
    void render(sf::RenderTarget& target, const sf::Font& headingFont, const sf::Font& subtitleFont) const;

private:
    sf::FloatRect bounds_ = {{0.0f, 0.0f}, {400.0f, 240.0f}};
    std::string heading_;
    std::string subtitle_;
    bool hovered_ = false;
    bool showHeaderDivider_ = true;
};

} // namespace medicore::gui
