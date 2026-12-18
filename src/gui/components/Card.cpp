#include "gui/components/Card.hpp"

#include "gui/components/DrawUtils.hpp"
#include "gui/theme/Theme.hpp"
#include "gui/theme/UIConstants.hpp"

#include <SFML/Graphics/RectangleShape.hpp>
#include <SFML/Graphics/Text.hpp>

using namespace std;

namespace medicore::gui
{

Card::Card(sf::FloatRect bounds, const std::string& heading, const std::string& subtitle)
    : bounds_(bounds),
      heading_(heading),
      subtitle_(subtitle)
{
}

void Card::setBounds(sf::FloatRect bounds)
{
    bounds_ = bounds;
}

void Card::setHeading(const std::string& heading)
{
    heading_ = heading;
}

void Card::setSubtitle(const string& subtitle)
{
    subtitle_ = subtitle;
}

void Card::setHovered(bool hovered)
{
    hovered_ = hovered;
}

void Card::setShowHeaderDivider(bool showDivider)
{
    showHeaderDivider_ = showDivider;
}

sf::FloatRect Card::getBounds() const
{
    return bounds_;
}

sf::FloatRect Card::getInnerContentBounds() const
{
    float headerOffset = 0.0f;
    if (!heading_.empty() || !subtitle_.empty())
    {
        headerOffset = (!subtitle_.empty()) ? 60.0f : 38.0f;
    }

    return sf::FloatRect(
        {bounds_.position.x + layout::CardPadding, bounds_.position.y + layout::CardPadding + headerOffset},
        {
            bounds_.size.x - (2.0f * layout::CardPadding),
            bounds_.size.y - (2.0f * layout::CardPadding) - headerOffset
        }
    );
}

void Card::render(sf::RenderTarget& target, const sf::Font& font) const
{
    render(target, font, font);
}

void Card::render(sf::RenderTarget& target, const sf::Font& headingFont, const sf::Font& subtitleFont) const
{
    const bool hovered = draw_utils::pointerOver(target, bounds_, hovered_);
    draw_utils::drawSoftShadow(target, bounds_, layout::BorderRadius, hovered);
    if (hovered) draw_utils::drawHoverHalo(target, bounds_, layout::BorderRadius);

    draw_utils::drawGlassPanel(
        target,
        bounds_,
        layout::BorderRadius,
        hovered ? theme::CardHoverBackground : theme::CardTop,
        theme::CardBottom,
        hovered ? theme::CardBorderHover : theme::Border
    );

    float cursorY = bounds_.position.y + layout::CardPadding - 6.0f;
    const float maxWidth = bounds_.size.x - (2.0f * layout::CardPadding);

    if (!heading_.empty())
    {
        const auto& heading = draw_utils::headingFont(headingFont);
        const string clipped = draw_utils::fitTextToWidth(
            heading, heading_, layout::FontHeading, maxWidth
        );
        sf::Text titleText(heading, sf::String::fromUtf8(clipped.begin(), clipped.end()), layout::FontHeading);
        titleText.setFillColor(theme::PrimaryText);
        titleText.setPosition({bounds_.position.x + layout::CardPadding, cursorY});
        draw_utils::drawText(target, titleText);
        cursorY += 29.0f; // Leave room for descenders before the subtitle.
    }

    if (!subtitle_.empty())
    {
        const string clippedSub = draw_utils::fitTextToWidth(
            subtitleFont, subtitle_, layout::FontBody, maxWidth
        );
        sf::Text subText(subtitleFont, sf::String::fromUtf8(clippedSub.begin(), clippedSub.end()), layout::FontBody);
        subText.setFillColor(theme::SecondaryText);
        subText.setPosition({bounds_.position.x + layout::CardPadding, cursorY});
        draw_utils::drawText(target, subText);
        cursorY += 22.0f;
    }

    if (showHeaderDivider_ && (!heading_.empty() || !subtitle_.empty()))
    {
        sf::RectangleShape divider({maxWidth, 1.0f});
        divider.setPosition({bounds_.position.x + layout::CardPadding, cursorY + 4.0f});
        divider.setFillColor(theme::SubtleDivider);
        target.draw(divider);
    }
}

} // namespace medicore::gui
