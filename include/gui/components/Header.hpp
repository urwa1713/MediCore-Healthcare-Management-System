#pragma once

#include "gui/components/Button.hpp"
#include "gui/components/StatusBadge.hpp"

#include <SFML/Graphics/Font.hpp>
#include <SFML/Graphics/RenderTarget.hpp>
#include <SFML/Window/Event.hpp>
#include <string>

namespace medicore::gui
{

/**
 * @brief Shared application header displayed consistently across all 7 screens.
 */
class Header
{
public:
    Header();

    void setScreenInfo(const std::string& title,
                       const std::string& subtitle,
                       const std::string& moduleBadge = "");
    void setRefreshVisible(bool visible);

    /**
     * @brief Processes hover/click events for the header Refresh button.
     * @return true if the Refresh button was clicked.
     */
    bool handleEvent(const sf::Event& event);

    void render(sf::RenderTarget& target, const sf::Font& regularFont, const sf::Font& boldFont) const;

private:
    std::string title_;
    std::string subtitle_;
    std::string moduleBadge_;
    Button refreshButton_;
    bool showRefresh_ = false;

    void updateControlBounds(const sf::Font* fontForBadge = nullptr);
    void drawRefreshIcon(sf::RenderTarget& target, float x, float y, sf::Color color) const;
};

} // namespace medicore::gui
