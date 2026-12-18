#include "gui/components/Label.hpp"
#include "gui/components/DrawUtils.hpp"

#include <SFML/Graphics/Text.hpp>

using namespace std;

namespace medicore::gui
{

Label::Label(const std::string& text,
             unsigned int fontSize,
             sf::Color color,
             sf::Vector2f position,
             TextAlign align)
    : text_(text),
      fontSize_(fontSize),
      color_(color),
      position_(position),
      align_(align)
{
}

void Label::setText(const std::string& text)
{
    text_ = text;
}

void Label::setFontSize(unsigned int fontSize)
{
    fontSize_ = fontSize;
}

void Label::setColor(sf::Color color)
{
    color_ = color;
}

void Label::setPosition(sf::Vector2f position)
{
    position_ = position;
}

void Label::setAlignment(TextAlign align)
{
    align_ = align;
}

const std::string& Label::getText() const
{
    return text_;
}

unsigned int Label::getFontSize() const
{
    return fontSize_;
}

sf::Color Label::getColor() const
{
    return color_;
}

sf::Vector2f Label::getPosition() const
{
    return position_;
}

void Label::render(sf::RenderTarget& target, const sf::Font& font) const
{
    if (text_.empty())
    {
        return;
    }

    sf::Text drawable(font, sf::String::fromUtf8(text_.begin(), text_.end()), fontSize_);
    drawable.setFillColor(color_);

    const sf::FloatRect bounds = drawable.getLocalBounds();
    float drawX = position_.x - bounds.position.x;
    if (align_ == TextAlign::Center)
    {
        drawX = position_.x - (bounds.size.x * 0.5f) - bounds.position.x;
    }
    else if (align_ == TextAlign::Right)
    {
        drawX = position_.x - bounds.size.x - bounds.position.x;
    }

    drawable.setPosition({drawX, position_.y});
    draw_utils::drawText(target, drawable);
}

} // namespace medicore::gui
