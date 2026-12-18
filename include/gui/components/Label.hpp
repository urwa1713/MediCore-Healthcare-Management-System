#pragma once

#include <SFML/Graphics/Color.hpp>
#include <SFML/Graphics/Font.hpp>
#include <SFML/Graphics/RenderTarget.hpp>
#include <SFML/System/Vector2.hpp>
#include <string>

namespace medicore::gui
{

enum class TextAlign
{
    Left = 0,
    Center = 1,
    Right = 2
};

/**
 * @brief Reusable SFML 3.1.0 text label supporting alignment and color.
 */
class Label
{
public:
    Label() = default;
    Label(const std::string& text,
          unsigned int fontSize,
          sf::Color color,
          sf::Vector2f position = {0.0f, 0.0f},
          TextAlign align = TextAlign::Left);

    void setText(const std::string& text);
    void setFontSize(unsigned int fontSize);
    void setColor(sf::Color color);
    void setPosition(sf::Vector2f position);
    void setAlignment(TextAlign align);

    const std::string& getText() const;
    unsigned int getFontSize() const;
    sf::Color getColor() const;
    sf::Vector2f getPosition() const;

    void render(sf::RenderTarget& target, const sf::Font& font) const;

private:
    std::string text_;
    unsigned int fontSize_ = 14;
    sf::Color color_ = sf::Color(0x1E, 0x1B, 0x18);
    sf::Vector2f position_ = {0.0f, 0.0f};
    TextAlign align_ = TextAlign::Left;
};

} // namespace medicore::gui
