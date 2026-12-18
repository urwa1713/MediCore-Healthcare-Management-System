#include "gui/components/Dropdown.hpp"

#include "gui/components/DrawUtils.hpp"
#include "gui/theme/Theme.hpp"
#include "gui/theme/UIConstants.hpp"

#include <SFML/Graphics/ConvexShape.hpp>
#include <SFML/Graphics/RectangleShape.hpp>
#include <SFML/Graphics/Text.hpp>

using namespace std;

namespace medicore::gui
{

Dropdown::Dropdown(sf::FloatRect bounds,
                   const std::string& label,
                   const std::string& placeholder)
    : bounds_(bounds),
      label_(label),
      placeholder_(placeholder)
{
}

void Dropdown::setBounds(sf::FloatRect bounds)
{
    bounds_ = bounds;
}

void Dropdown::setLabel(const std::string& label)
{
    label_ = label;
}

void Dropdown::setPlaceholder(const std::string& placeholder)
{
    placeholder_ = placeholder;
}

void Dropdown::setEnabled(bool enabled)
{
    enabled_ = enabled;
    if (!enabled_)
    {
        open_ = false;
        hoveredOption_ = -1;
    }
}

void Dropdown::clearOptions()
{
    optionCount_ = 0;
    selectedIndex_ = -1;
    hoveredOption_ = -1;
    open_ = false;
}

bool Dropdown::addOption(const std::string& option)
{
    if (optionCount_ >= MAX_OPTIONS)
    {
        return false;
    }
    options_[optionCount_++] = option;
    return true;
}

bool Dropdown::setSelectedIndex(int index)
{
    if (index < -1 || index >= optionCount_)
    {
        return false;
    }
    selectedIndex_ = index;
    return true;
}

int Dropdown::getSelectedIndex() const
{
    return selectedIndex_;
}

std::string Dropdown::getSelectedText() const
{
    if (selectedIndex_ >= 0 && selectedIndex_ < optionCount_)
    {
        return options_[selectedIndex_];
    }
    return "";
}

int Dropdown::getOptionCount() const
{
    return optionCount_;
}

bool Dropdown::isOpen() const
{
    return open_;
}

bool Dropdown::isEnabled() const
{
    return enabled_;
}

void Dropdown::close()
{
    open_ = false;
    hoveredOption_ = -1;
}

sf::FloatRect Dropdown::getMenuBounds() const
{
    const float itemH = 36.0f;
    return sf::FloatRect(
        {bounds_.position.x, bounds_.position.y + bounds_.size.y + 4.0f},
        {bounds_.size.x, static_cast<float>(optionCount_) * itemH}
    );
}

sf::FloatRect Dropdown::getOptionRect(int index) const
{
    const float itemH = 36.0f;
    return sf::FloatRect(
        {bounds_.position.x, bounds_.position.y + bounds_.size.y + 4.0f + static_cast<float>(index) * itemH},
        {bounds_.size.x, itemH}
    );
}

bool Dropdown::handleEvent(const sf::Event& event)
{
    if (!enabled_)
    {
        open_ = false;
        return false;
    }

    if (const auto* moved = event.getIf<sf::Event::MouseMoved>())
    {
        if (!open_)
        {
            return false;
        }
        const sf::Vector2f pos(static_cast<float>(moved->position.x),
                               static_cast<float>(moved->position.y));
        hoveredOption_ = -1;
        for (int i = 0; i < optionCount_; ++i)
        {
            if (getOptionRect(i).contains(pos))
            {
                hoveredOption_ = i;
                break;
            }
        }
        return false;
    }

    if (const auto* pressed = event.getIf<sf::Event::MouseButtonPressed>())
    {
        if (pressed->button == sf::Mouse::Button::Left)
        {
            const sf::Vector2f pos(static_cast<float>(pressed->position.x),
                                   static_cast<float>(pressed->position.y));
            if (bounds_.contains(pos))
            {
                open_ = (optionCount_ > 0) ? !open_ : false;
                hoveredOption_ = selectedIndex_;
                return false;
            }

            if (open_)
            {
                for (int i = 0; i < optionCount_; ++i)
                {
                    if (getOptionRect(i).contains(pos))
                    {
                        const bool changed = (selectedIndex_ != i);
                        selectedIndex_ = i;
                        open_ = false;
                        hoveredOption_ = -1;
                        return changed;
                    }
                }
                open_ = false;
                hoveredOption_ = -1;
            }
        }
        return false;
    }

    if (open_)
    {
        if (const auto* key = event.getIf<sf::Event::KeyPressed>())
        {
            if (key->code == sf::Keyboard::Key::Escape)
            {
                close();
                return false;
            }
            if (key->code == sf::Keyboard::Key::Down && optionCount_ > 0)
            {
                hoveredOption_ = (hoveredOption_ + 1) % optionCount_;
                return false;
            }
            if (key->code == sf::Keyboard::Key::Up && optionCount_ > 0)
            {
                hoveredOption_ = (hoveredOption_ <= 0) ? (optionCount_ - 1) : (hoveredOption_ - 1);
                return false;
            }
            if (key->code == sf::Keyboard::Key::Enter && hoveredOption_ >= 0 && hoveredOption_ < optionCount_)
            {
                const bool changed = (selectedIndex_ != hoveredOption_);
                selectedIndex_ = hoveredOption_;
                close();
                return changed;
            }
        }
    }

    return false;
}

void Dropdown::render(sf::RenderTarget& target, const sf::Font& font) const
{
    if (!label_.empty())
    {
        sf::Text labelText(font, label_, layout::FontSmall);
        labelText.setFillColor(theme::PrimaryText);
        labelText.setPosition({bounds_.position.x, bounds_.position.y - layout::FieldLabelSpace});
        draw_utils::drawText(target, labelText);
    }

    const bool hovered = enabled_ && draw_utils::pointerOver(target, bounds_);
    if (hovered && !open_) draw_utils::drawHoverHalo(target, bounds_, layout::SmallRadius);
    const sf::Color bg = !enabled_ ? theme::DisabledBackground :
        hovered ? theme::InputHoverBackground : theme::CardBackground;
    const sf::Color border = open_ ? theme::ActiveNavigation :
        hovered ? theme::InputBorderHover : theme::Border;
    draw_utils::drawRoundedRect(target, bounds_, layout::SmallRadius, bg, open_ ? 1.5f : 1.0f, border);

    const std::string display = (selectedIndex_ >= 0 && selectedIndex_ < optionCount_)
        ? options_[selectedIndex_]
        : placeholder_;
    const std::string clipped = draw_utils::fitTextToWidth(
        font, display, layout::FontBody, bounds_.size.x - 40.0f
    );
    sf::Text val(font, clipped, layout::FontBody);
    val.setFillColor(
        !enabled_ ? theme::DisabledText
                  : ((selectedIndex_ >= 0) ? theme::PrimaryText : theme::SecondaryText)
    );
    const float textY = bounds_.position.y + (bounds_.size.y - static_cast<float>(layout::FontBody)) * 0.5f - 2.0f;
    val.setPosition({bounds_.position.x + 12.0f, textY});
    draw_utils::drawText(target, val);

    // Simple downward/upward triangle indicator
    sf::ConvexShape chevron(3);
    const float cx = bounds_.position.x + bounds_.size.x - 18.0f;
    const float cy = bounds_.position.y + bounds_.size.y * 0.5f;
    if (open_)
    {
        chevron.setPoint(0, {cx - 5.0f, cy + 3.0f});
        chevron.setPoint(1, {cx + 5.0f, cy + 3.0f});
        chevron.setPoint(2, {cx, cy - 3.0f});
    }
    else
    {
        chevron.setPoint(0, {cx - 5.0f, cy - 3.0f});
        chevron.setPoint(1, {cx + 5.0f, cy - 3.0f});
        chevron.setPoint(2, {cx, cy + 3.0f});
    }
    chevron.setFillColor(enabled_ ? theme::SecondaryText : theme::DisabledText);
    target.draw(chevron);

    if (open_ && optionCount_ > 0)
    {
        const sf::FloatRect menu = getMenuBounds();
        draw_utils::drawSoftShadow(target, menu, layout::SmallRadius, true);
        draw_utils::drawRoundedRect(
            target,
            menu,
            layout::SmallRadius,
            theme::CardBackground,
            1.0f,
            theme::Border
        );

        for (int i = 0; i < optionCount_; ++i)
        {
            const sf::FloatRect rowRect = getOptionRect(i);
            if (i == selectedIndex_ || i == hoveredOption_)
            {
                sf::RectangleShape highlight({rowRect.size.x - 4.0f, rowRect.size.y - 2.0f});
                highlight.setPosition({rowRect.position.x + 2.0f, rowRect.position.y + 1.0f});
                highlight.setFillColor(
                    (i == selectedIndex_) ? theme::StatusBadgeBackground : theme::TableRowHover
                );
                target.draw(highlight);
            }

            const std::string optClipped = draw_utils::fitTextToWidth(
                font, options_[i], layout::FontBody, rowRect.size.x - 24.0f
            );
            sf::Text optText(font, optClipped, layout::FontBody);
            optText.setFillColor(
                (i == selectedIndex_) ? theme::WarmBrownBadgeText : theme::PrimaryText
            );
            optText.setPosition({rowRect.position.x + 12.0f, rowRect.position.y + 9.0f});
            draw_utils::drawText(target, optText);
        }
    }
}

} // namespace medicore::gui
