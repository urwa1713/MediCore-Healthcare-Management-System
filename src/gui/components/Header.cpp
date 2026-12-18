#include "gui/components/Header.hpp"

#include "gui/components/DrawUtils.hpp"
#include "gui/components/IconRenderer.hpp"
#include "gui/theme/Theme.hpp"
#include "gui/theme/UIConstants.hpp"

#include <SFML/Graphics/RectangleShape.hpp>
#include <SFML/Graphics/Text.hpp>

using namespace std;

namespace medicore::gui
{

Header::Header()
    : refreshButton_({{0.0f, 0.0f}, {108.0f, 38.0f}}, "Refresh", ButtonVariant::Outline)
{
    refreshButton_.setFontSize(layout::FontBody);
    refreshButton_.setContentAlignment(TextAlign::Left);
    refreshButton_.setHorizontalPadding(14.0f);
    refreshButton_.setLeftIconSpace(22.0f);
    updateControlBounds(nullptr);
}

void Header::setScreenInfo(const std::string& title,
                           const std::string& subtitle,
                           const std::string& moduleBadge)
{
    title_ = title;
    subtitle_ = subtitle;
    moduleBadge_ = moduleBadge;
}

void Header::setRefreshVisible(bool visible)
{
    showRefresh_ = visible;
}

void Header::updateControlBounds(const sf::Font* fontForBadge)
{
    const sf::FloatRect hb = layout::getHeaderRect();
    const float rightEdge = hb.position.x + hb.size.x - layout::ContentPadding;
    const float btnW = 108.0f;
    const float btnH = 38.0f;
    const float btnY = 24.0f;

    refreshButton_.setBounds({{rightEdge - btnW, btnY}, {btnW, btnH}});

    (void)fontForBadge;
}

bool Header::handleEvent(const sf::Event& event)
{
    if (!showRefresh_)
    {
        return false;
    }
    return refreshButton_.handleEvent(event);
}

void Header::drawRefreshIcon(sf::RenderTarget& target, float x, float y, sf::Color color) const
{
    icons::drawRefresh(target, {x - 2.0f, y - 2.0f}, 16.0f, color, 1.6f);
}

void Header::render(sf::RenderTarget& target, const sf::Font& regularFont, const sf::Font& boldFont) const
{
    const sf::FloatRect hb = layout::getHeaderRect();

    draw_utils::drawGlassPanel(target, hb, 0.0f, theme::HeaderBackground,
                               theme::HeaderBackground, theme::SubtleDivider);
    sf::RectangleShape divider({hb.size.x, 1.0f});
    divider.setPosition({hb.position.x, hb.position.y + hb.size.y - 1.0f});
    divider.setFillColor(theme::SubtleDivider);
    target.draw(divider);

    const float leftX = hb.position.x + layout::ContentPadding;
    const float maxTitleW = hb.size.x - 420.0f;

    const auto& heading = draw_utils::headingFont(boldFont);
    const string clippedTitle = draw_utils::fitTextToWidth(
        heading, title_, layout::FontTitle, maxTitleW
    );
    sf::Text titleText(heading, clippedTitle, layout::FontTitle);
    titleText.setFillColor(theme::PrimaryText);
    titleText.setPosition({leftX, 12.0f});
    draw_utils::drawTitleGlow(target, titleText);

    const string clippedSub = draw_utils::fitTextToWidth(
        regularFont, subtitle_, layout::FontBody + 1, maxTitleW
    );
    sf::Text subText(regularFont, clippedSub, layout::FontBody + 1);
    subText.setFillColor(theme::SecondaryText);
    subText.setPosition({leftX, 56.0f});
    draw_utils::drawText(target, subText);

    // Right-aligned controls: optional Refresh button + optional module badge
    float cursorRight = hb.position.x + hb.size.x - layout::ContentPadding;

    if (showRefresh_)
    {
        refreshButton_.render(target, boldFont);
        const sf::FloatRect rb = refreshButton_.getBounds();
        drawRefreshIcon(target, rb.position.x + 14.0f, rb.position.y + 13.0f, theme::PrimaryText);
        cursorRight = rb.position.x - 10.0f;
    }

    if (!moduleBadge_.empty())
    {
        StatusBadge modBadge(BadgeState::Pending, moduleBadge_);
        const sf::Vector2f modSize = modBadge.computeSize(boldFont);
        modBadge.setPosition({cursorRight - modSize.x, 28.0f});
        modBadge.render(target, boldFont);
    }
}

} // namespace medicore::gui
