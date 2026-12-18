#pragma once

#include "controllers/ScreenManager.hpp"

#include <SFML/Graphics.hpp>
#include <optional>

namespace medicore
{

/**
 * @brief Shared SFML screen interface for the nine MediCore pages.
 *
 * GUI Phase 1/2 Contract:
 * - Decoupled from `AppController` until backend managers and DSA structures are
 *   implemented in later phases.
 * - `consumeRequestedNavigation()` provides an optional screen-to-Application navigation
 *   request hook without duplicating window or ScreenManager ownership.
 */
class IScreen
{
public:
    virtual ~IScreen() = default;

    virtual void onEnter() = 0;
    virtual void onExit() = 0;
    virtual void handleEvent(const sf::Event& event) = 0;
    virtual void update(float deltaSeconds) = 0;
    virtual bool blocksNavigation() const { return false; }
    virtual void render(sf::RenderWindow& window,
                        const sf::Font& regularFont,
                        const sf::Font& boldFont) const = 0;

    virtual std::optional<ScreenId> consumeRequestedNavigation()
    {
        return std::nullopt;
    }

    virtual const char* getTitle() const = 0;
    virtual const char* getSubtitle() const = 0;
    virtual const char* getModuleBadge() const = 0;
};

} // namespace medicore
