#pragma once

#include "controllers/ScreenManager.hpp"

#include <SFML/Graphics/Font.hpp>
#include <SFML/Graphics/Rect.hpp>
#include <SFML/Graphics/RenderTarget.hpp>
#include <SFML/Graphics/Texture.hpp>
#include <SFML/Window/Event.hpp>
#include <optional>

namespace medicore::gui
{

/**
 * @brief Persistent left burgundy navigation sidebar (#3D161A) shared across all 7 screens.
 */
class Sidebar
{
public:
    static constexpr int NAV_ITEM_COUNT = ScreenManager::SCREEN_COUNT;

    Sidebar();

    void setBrandLogo(const sf::Texture* logoTexture);
    void setActiveScreen(ScreenId screen);
    ScreenId getActiveScreen() const;

    /**
     * @brief Handles hover and click events across the 7 navigation items.
     * @return Selected ScreenId if an item was clicked; std::nullopt otherwise.
     */
    std::optional<ScreenId> handleEvent(const sf::Event& event);

    void render(sf::RenderTarget& target, const sf::Font& regularFont, const sf::Font& boldFont) const;

private:
    const sf::Texture* brandLogo_ = nullptr; ///< Non-owning texture managed by FontManager
    ScreenId activeScreen_ = ScreenId::Dashboard;
    int hoveredIndex_ = -1;
    int pressedIndex_ = -1;

    sf::FloatRect getItemBounds(int index) const;
    void drawBrandLogo(sf::RenderTarget& target, float x, float y) const;
    void drawNavIcon(sf::RenderTarget& target, int index, float x, float y, sf::Color color) const;
};

} // namespace medicore::gui
