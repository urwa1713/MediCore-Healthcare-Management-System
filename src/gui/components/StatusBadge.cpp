#include "gui/components/StatusBadge.hpp"

#include "gui/components/DrawUtils.hpp"
#include "gui/theme/Theme.hpp"
#include "gui/theme/UIConstants.hpp"

#include <SFML/Graphics/CircleShape.hpp>
#include <SFML/Graphics/Text.hpp>

using namespace std;

namespace medicore::gui
{

StatusBadge::StatusBadge(BadgeState state, const std::string& label, sf::Vector2f position)
    : state_(state),
      label_(label),
      position_(position)
{
}

void StatusBadge::setState(BadgeState state)
{
    state_ = state;
}

void StatusBadge::setLabel(const std::string& label)
{
    label_ = label;
}

void StatusBadge::setPosition(sf::Vector2f position)
{
    position_ = position;
}

BadgeState StatusBadge::getState() const
{
    return state_;
}

const std::string& StatusBadge::getLabel() const
{
    return label_;
}

sf::Vector2f StatusBadge::computeSize(const sf::Font& font) const
{
    sf::Text text(font, sf::String::fromUtf8(label_.begin(), label_.end()), layout::FontSmall);
    const sf::FloatRect tb = text.getLocalBounds();
    return {tb.size.x + 36.0f, 27.0f};
}

void StatusBadge::render(sf::RenderTarget& target, const sf::Font& font) const
{
    sf::Color bg = theme::StatusBadgeBackground;
    sf::Color border = theme::InfoBorder;
    sf::Color fg = theme::WarmBrownBadgeText;
    sf::Color dotColor = theme::WarmBrownBadgeText;

    switch (state_)
    {
    case BadgeState::Ready:
        bg = theme::StatusBadgeBackground;
        border = theme::InfoBorder;
        fg = theme::WarmBrownBadgeText;
        dotColor = theme::ActiveNavigation;
        break;
    case BadgeState::Disabled:
        bg = theme::StatusRowBackground;
        border = theme::Border;
        fg = theme::SecondaryText;
        dotColor = theme::DisabledText;
        break;
    case BadgeState::Pending:
        bg = theme::WarningBackground;
        border = theme::WarningBorder;
        fg = theme::WarningText;
        dotColor = theme::WarmBrownBadgeText;
        break;
    case BadgeState::Saved:
        bg = theme::SuccessBackground;
        border = theme::SuccessBorder;
        fg = theme::SuccessText;
        dotColor = theme::SuccessDot;
        break;
    case BadgeState::Error:
        bg = theme::ErrorBackground;
        border = theme::ErrorBorder;
        fg = theme::ErrorText;
        dotColor = theme::EmergencyAccent;
        break;
    }

    const sf::Vector2f size = computeSize(font);
    const sf::FloatRect pillRect(position_, size);
    draw_utils::drawRoundedRect(target, pillRect, layout::PillRadius, bg, 1.0f, border);

    constexpr float kDotRadius = 3.5f;
    sf::CircleShape dot(kDotRadius, 16);
    dot.setOrigin({kDotRadius, kDotRadius});
    dot.setPosition({pillRect.position.x + 12.5f, pillRect.position.y + pillRect.size.y * 0.5f});
    dot.setFillColor(dotColor);
    target.draw(dot);

    sf::Text text(font, sf::String::fromUtf8(label_.begin(), label_.end()), layout::FontSmall);
    text.setFillColor(fg);
    const sf::FloatRect tb = text.getLocalBounds();
    const float tx = pillRect.position.x + 21.0f - tb.position.x;
    const float ty = pillRect.position.y + (pillRect.size.y - tb.size.y) * 0.5f - tb.position.y;
    text.setPosition({tx, ty});
    draw_utils::drawText(target, text);
}

} // namespace medicore::gui
