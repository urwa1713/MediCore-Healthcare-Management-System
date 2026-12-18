#include "gui/components/Button.hpp"

#include "gui/components/DrawUtils.hpp"
#include "gui/theme/Theme.hpp"
#include "gui/theme/UIConstants.hpp"

#include <SFML/Graphics/Text.hpp>

using namespace std;

namespace medicore::gui
{

Button::Button(sf::FloatRect bounds, const std::string& label, ButtonVariant variant)
    : bounds_(bounds),
      label_(label),
      variant_(variant)
{
}

void Button::setBounds(sf::FloatRect bounds)
{
    bounds_ = bounds;
}

void Button::setLabel(const std::string& label)
{
    label_ = label;
}

void Button::setVariant(ButtonVariant variant)
{
    variant_ = variant;
}

void Button::setEnabled(bool enabled)
{
    enabled_ = enabled;
    if (!enabled_)
    {
        hovered_ = false;
        pressed_ = false;
    }
}

void Button::setFontSize(unsigned int fontSize)
{
    fontSize_ = fontSize;
}

void Button::setContentAlignment(TextAlign align)
{
    contentAlign_ = align;
}

void Button::setHorizontalPadding(float padding)
{
    horizontalPadding_ = padding;
}

void Button::setLeftIconSpace(float iconSpace)
{
    leftIconSpace_ = iconSpace;
}

sf::FloatRect Button::getBounds() const
{
    return bounds_;
}

const std::string& Button::getLabel() const
{
    return label_;
}

bool Button::isEnabled() const
{
    return enabled_;
}

bool Button::isHovered() const
{
    return hovered_;
}

bool Button::isPressed() const
{
    return pressed_;
}

bool Button::handleEvent(const sf::Event& event)
{
    if (!enabled_)
    {
        hovered_ = false;
        pressed_ = false;
        return false;
    }

    if (const auto* moved = event.getIf<sf::Event::MouseMoved>())
    {
        const sf::Vector2f pos(static_cast<float>(moved->position.x),
                               static_cast<float>(moved->position.y));
        hovered_ = bounds_.contains(pos);
        if (!hovered_)
        {
            pressed_ = false;
        }
        return false;
    }

    if (const auto* btnPressed = event.getIf<sf::Event::MouseButtonPressed>())
    {
        if (btnPressed->button == sf::Mouse::Button::Left)
        {
            const sf::Vector2f pos(static_cast<float>(btnPressed->position.x),
                                   static_cast<float>(btnPressed->position.y));
            if (bounds_.contains(pos))
            {
                pressed_ = true;
            }
        }
        return false;
    }

    if (const auto* btnReleased = event.getIf<sf::Event::MouseButtonReleased>())
    {
        if (btnReleased->button == sf::Mouse::Button::Left)
        {
            const sf::Vector2f pos(static_cast<float>(btnReleased->position.x),
                                   static_cast<float>(btnReleased->position.y));
            const bool clicked = pressed_ && bounds_.contains(pos);
            pressed_ = false;
            hovered_ = bounds_.contains(pos);
            return clicked;
        }
    }

    return false;
}

void Button::resolveColors(sf::Color& fill, sf::Color& border, sf::Color& text, bool hovered) const
{
    if (!enabled_)
    {
        fill = theme::DisabledBackground;
        border = theme::Border;
        text = theme::DisabledText;
        return;
    }

    switch (variant_)
    {
    case ButtonVariant::Primary:
        fill = pressed_ ? theme::PrimaryButtonPressed
                        : (hovered ? theme::PrimaryButtonHover : theme::PrimaryButton);
        border = fill;
        text = theme::WhiteText;
        break;

    case ButtonVariant::Secondary:
        fill = hovered ? theme::SoftActionHover : theme::SoftActionBackground;
        border = theme::CardBorderHover;
        text = theme::SoftActionIcon;
        break;

    case ButtonVariant::Outline:
        fill = pressed_ ? theme::NeutralBackground
                        : (hovered ? theme::OutlineHover : theme::CardBackground);
        border = hovered ? theme::CardBorderHover : theme::Border;
        text = theme::PrimaryText;
        break;

    case ButtonVariant::Danger:
        fill = pressed_ ? theme::DangerPressed
                        : (hovered ? theme::DangerHover : theme::DangerButton);
        border = fill;
        text = theme::WhiteText;
        break;

    case ButtonVariant::Neutral:
        fill = hovered ? theme::NeutralHover : theme::NeutralBackground;
        border = hovered ? theme::CardBorderHover : theme::Border;
        text = theme::PrimaryText;
        break;

    case ButtonVariant::SoftAction:
        fill = pressed_ ? theme::SoftActionPressed
                        : (hovered ? theme::SoftActionHover : theme::SoftActionBackground);
        border = hovered ? theme::SoftActionBorderHover : theme::SoftActionBorder;
        text = theme::PrimaryText;
        break;
    }
}

void Button::render(sf::RenderTarget& target, const sf::Font& font) const
{
    sf::Color fill;
    sf::Color border;
    sf::Color textColor;
    const bool hovered = enabled_ && draw_utils::pointerOver(target, bounds_, hovered_);
    const bool highlighted = hovered && !pressed_;
    resolveColors(fill, border, textColor, hovered);
    if (highlighted) draw_utils::drawHoverHalo(target, bounds_, layout::SmallRadius);

    if (enabled_ && !pressed_)
    {
        draw_utils::drawSoftShadow(target, bounds_, layout::SmallRadius, highlighted);
    }

    const float borderWidth = (variant_ == ButtonVariant::SoftAction) ? (highlighted ? 1.8f : 1.5f) : 1.0f;
    if (enabled_ && !pressed_ && (variant_ == ButtonVariant::Primary || variant_ == ButtonVariant::Danger))
    {
        // Keep a brighter top edge when the mouse is over the button.
        const sf::Color highlight = highlighted ? theme::AccentRose :
            (variant_ == ButtonVariant::Primary ? theme::PrimaryButtonHover : theme::DangerHover);
        border = highlighted ? theme::SoftActionIcon : highlight;
        draw_utils::drawRoundedRect(target, bounds_, layout::SmallRadius, highlight,
                                    borderWidth, border, fill);
    }
    else draw_utils::drawRoundedRect(target, bounds_, layout::SmallRadius, fill, borderWidth,
                                     highlighted ? theme::SoftActionIcon : border);
    if (enabled_ && !pressed_)
        draw_utils::drawGlassSheen(target, bounds_, layout::SmallRadius);

    if (!label_.empty())
    {
        const float maxTextWidth = bounds_.size.x - (2.0f * horizontalPadding_) - leftIconSpace_;
        const string clipped = draw_utils::fitTextToWidth(font, label_, fontSize_, maxTextWidth);
        sf::Text text(font, sf::String::fromUtf8(clipped.begin(), clipped.end()), fontSize_);
        text.setFillColor(textColor);

        const sf::FloatRect tb = text.getLocalBounds();
        float tx = bounds_.position.x + horizontalPadding_ + leftIconSpace_ - tb.position.x;
        if (contentAlign_ == TextAlign::Center)
        {
            tx = bounds_.position.x + leftIconSpace_ +
                 (bounds_.size.x - leftIconSpace_ - tb.size.x) * 0.5f - tb.position.x;
        }
        else if (contentAlign_ == TextAlign::Right)
        {
            tx = bounds_.position.x + bounds_.size.x - horizontalPadding_ - tb.size.x - tb.position.x;
        }

        const float ty = bounds_.position.y + (bounds_.size.y - tb.size.y) * 0.5f - tb.position.y;
        text.setPosition({tx, ty});
        draw_utils::drawText(target, text);
    }
}

} // namespace medicore::gui
