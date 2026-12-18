#include "gui/components/Sidebar.hpp"

#include "gui/components/DrawUtils.hpp"
#include "gui/components/IconRenderer.hpp"
#include "gui/theme/Theme.hpp"
#include "gui/theme/UIConstants.hpp"

#include <SFML/Graphics/RectangleShape.hpp>
#include <SFML/Graphics/Sprite.hpp>
#include <SFML/Graphics/Text.hpp>

using namespace std;

namespace medicore::gui
{

namespace
{
constexpr const char* kNavLabels[Sidebar::NAV_ITEM_COUNT] = {
    "Dashboard",
    "Patients",
    "Doctors",
    "Appointments",
    "Emergency Desk",
    "Department Routing",
    "DSA Monitor",
    "Reports & Analytics",
    "Data & Settings"
};

constexpr ScreenId kNavScreens[Sidebar::NAV_ITEM_COUNT] = {
    ScreenId::Dashboard,
    ScreenId::Patients,
    ScreenId::Doctors,
    ScreenId::Appointments,
    ScreenId::EmergencyDesk,
    ScreenId::DepartmentRouting,
    ScreenId::DsaMonitor,
    ScreenId::Reports,
    ScreenId::DataAndSettings
};
} // namespace

Sidebar::Sidebar() = default;

void Sidebar::setBrandLogo(const sf::Texture* logoTexture)
{
    brandLogo_ = logoTexture;
}

void Sidebar::setActiveScreen(ScreenId screen)
{
    activeScreen_ = screen;
}

ScreenId Sidebar::getActiveScreen() const
{
    return activeScreen_;
}

sf::FloatRect Sidebar::getItemBounds(int index) const
{
    const float startY = 104.0f;
    const float marginX = 14.0f;
    const float itemW = layout::SidebarWidth - (2.0f * marginX);
    const float y = startY + static_cast<float>(index) * (layout::NavItemHeight + layout::NavItemSpacing);
    return sf::FloatRect({marginX, y}, {itemW, layout::NavItemHeight});
}

std::optional<ScreenId> Sidebar::handleEvent(const sf::Event& event)
{
    if (const auto* moved = event.getIf<sf::Event::MouseMoved>())
    {
        const sf::Vector2f pos(static_cast<float>(moved->position.x),
                               static_cast<float>(moved->position.y));
        hoveredIndex_ = -1;
        for (int i = 0; i < NAV_ITEM_COUNT; ++i)
        {
            if (getItemBounds(i).contains(pos))
            {
                hoveredIndex_ = i;
                break;
            }
        }
        return std::nullopt;
    }

    if (const auto* pressed = event.getIf<sf::Event::MouseButtonPressed>())
    {
        if (pressed->button == sf::Mouse::Button::Left)
        {
            const sf::Vector2f pos(static_cast<float>(pressed->position.x),
                                   static_cast<float>(pressed->position.y));
            pressedIndex_ = -1;
            for (int i = 0; i < NAV_ITEM_COUNT; ++i)
            {
                if (getItemBounds(i).contains(pos))
                {
                    pressedIndex_ = i;
                    break;
                }
            }
        }
        return std::nullopt;
    }

    if (const auto* released = event.getIf<sf::Event::MouseButtonReleased>())
    {
        if (released->button == sf::Mouse::Button::Left)
        {
            const sf::Vector2f pos(static_cast<float>(released->position.x),
                                   static_cast<float>(released->position.y));
            const int prevPressed = pressedIndex_;
            pressedIndex_ = -1;
            if (prevPressed >= 0 && prevPressed < NAV_ITEM_COUNT && getItemBounds(prevPressed).contains(pos))
            {
                return kNavScreens[prevPressed];
            }
        }
    }

    return std::nullopt;
}

void Sidebar::drawBrandLogo(sf::RenderTarget& target, float x, float y) const
{
    if (brandLogo_ == nullptr)
    {
        return;
    }

    const sf::Vector2u texSize = brandLogo_->getSize();
    if (texSize.x == 0 || texSize.y == 0)
    {
        return;
    }

    constexpr float kTargetBox = 44.0f;
    draw_utils::drawRoundedRect(target, {{x, y}, {kTargetBox, kTargetBox}}, kTargetBox / 2,
        theme::TableRowSelected, 1, theme::CardBorderHover, theme::SidebarBottom);
    const float maxDim = static_cast<float>(texSize.x > texSize.y ? texSize.x : texSize.y);
    const float scale = 34.0f / maxDim;

    sf::Sprite sprite(*brandLogo_);
    // Tint the gold source toward rose at draw time. The PNG keeps its transparency.
    sprite.setColor(theme::BrandLogoTint);
    sprite.setScale({scale, scale});
    const float drawW = static_cast<float>(texSize.x) * scale;
    const float drawH = static_cast<float>(texSize.y) * scale;
    sprite.setPosition({x + (kTargetBox - drawW) * 0.5f, y + (kTargetBox - drawH) * 0.5f});
    target.draw(sprite);
}

void Sidebar::drawNavIcon(sf::RenderTarget& target, int index, float x, float y, sf::Color color) const
{
    constexpr float kIconSize = 20.0f;
    constexpr float kStroke = 1.6f;

    switch (index)
    {
    case 0: // Dashboard: outlined house with roof and doorway
        icons::drawHouse(target, {x, y}, kIconSize, color, kStroke);
        break;
    case 1: // Patients: two-person outline
        icons::drawPatientsTwo(target, {x, y}, kIconSize, color, kStroke);
        break;
    case 2: // Doctors: stethoscope-style medical outline
        icons::drawStethoscope(target, {x, y}, kIconSize, color, kStroke);
        break;
    case 3: // Appointments: calendar outline with top binding rings
        icons::drawCalendar(target, {x, y}, kIconSize, color, kStroke);
        break;
    case 4: // Emergency Desk: emergency siren outline
        icons::drawSiren(target, {x, y}, kIconSize, color, kStroke);
        break;
    case 5: // Department Routing: branching route with three connected nodes
        icons::drawRouteBranch(target, {x, y}, kIconSize, color, kStroke);
        break;
    case 6:
        icons::drawTreeOutline(target, {x, y}, kIconSize, color, kStroke);
        break;
    case 7:
        icons::drawReportOutline(target, {x, y}, kIconSize, color, kStroke);
        break;
    default: // Data & Settings: gear outline
        icons::drawGear(target, {x, y}, kIconSize, color, kStroke);
        break;
    }
}

void Sidebar::render(sf::RenderTarget& target, const sf::Font& regularFont, const sf::Font& boldFont) const
{
    const sf::FloatRect sb = layout::getSidebarRect();
    draw_utils::drawGlassPanel(target, sb, 0.0f, theme::SidebarBackground,
                               theme::SidebarBottom, theme::SidebarDivider);
    sf::RectangleShape divider({1.0f, sb.size.y});
    divider.setPosition({sb.position.x + sb.size.x - 1.0f, sb.position.y});
    divider.setFillColor(theme::SubtleDivider);
    target.draw(divider);

    // Round badge and wordmark use the same colors as the active navigation.
    drawBrandLogo(target, 18.0f, 23.0f);

    sf::Text brandTitle(draw_utils::headingFont(boldFont), "MediCore", layout::FontBrand);
    brandTitle.setFillColor(theme::SidebarText);
    brandTitle.setPosition({72.0f, 20.0f});
    draw_utils::drawTitleGlow(target, brandTitle);

    sf::Text brandSubtitle(regularFont, "Intelligent Healthcare", layout::FontSmall);
    brandSubtitle.setFillColor(theme::SidebarMutedText);
    brandSubtitle.setPosition({72.0f, 49.0f});
    draw_utils::drawText(target, brandSubtitle);

    // Delicate divider under branding
    sf::RectangleShape topDivider({layout::SidebarWidth - 36.0f, 1.0f});
    topDivider.setPosition({18.0f, 88.0f});
    topDivider.setFillColor(theme::SidebarDivider);
    target.draw(topDivider);

    for (int i = 0; i < NAV_ITEM_COUNT; ++i)
    {
        const sf::FloatRect itemRect = getItemBounds(i);
        const bool isActive = (kNavScreens[i] == activeScreen_);
        const bool isHovered = draw_utils::pointerOver(target, itemRect, i == hoveredIndex_);
        if (isHovered) draw_utils::drawHoverHalo(target, itemRect, layout::SmallRadius);

        if (isActive)
        {
            draw_utils::drawRoundedRect(
                target, itemRect, layout::SmallRadius, theme::PrimaryButtonHover,
                1.0f, isHovered ? theme::SoftActionIcon : theme::CardBorderHover, theme::PrimaryButtonPressed
            );
            draw_utils::drawGlassSheen(target, itemRect, layout::SmallRadius);
        }
        else if (isHovered)
        {
            draw_utils::drawRoundedRect(
                target, itemRect, layout::SmallRadius, theme::SidebarHover, 1.0f, theme::CardBorderHover
            );
        }

        const sf::Color fg = (isActive || isHovered) ? theme::WhiteText : theme::SidebarText;
        drawNavIcon(target, i, itemRect.position.x + 15.0f, itemRect.position.y + 12.5f,
                    isHovered ? theme::SoftActionIcon : fg);

        const string clipped = draw_utils::fitTextToWidth(
            regularFont, kNavLabels[i], layout::FontBody + 1, itemRect.size.x - 54.0f
        );
        sf::Text label(isActive ? boldFont : regularFont, clipped, layout::FontBody + 1);
        label.setFillColor(fg);
        label.setPosition({itemRect.position.x + 46.0f, itemRect.position.y + 13.5f});
        draw_utils::drawText(target, label);
    }
}

} // namespace medicore::gui
