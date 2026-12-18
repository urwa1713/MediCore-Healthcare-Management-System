#pragma once

#include <SFML/Graphics/Font.hpp>
#include <SFML/Graphics/RenderTarget.hpp>
#include <SFML/System/Vector2.hpp>
#include <string>

namespace medicore::gui
{

enum class BadgeState
{
    Ready = 0,
    Disabled = 1,
    Pending = 2,
    Saved = 3,
    Error = 4
};

/**
 * @brief Reusable pill badge communicating status via both text and theme colors.
 */
class StatusBadge
{
public:
    StatusBadge() = default;
    StatusBadge(BadgeState state, const std::string& label, sf::Vector2f position = {0.0f, 0.0f});

    void setState(BadgeState state);
    void setLabel(const std::string& label);
    void setPosition(sf::Vector2f position);

    BadgeState getState() const;
    const std::string& getLabel() const;
    sf::Vector2f computeSize(const sf::Font& font) const;

    void render(sf::RenderTarget& target, const sf::Font& font) const;

private:
    BadgeState state_ = BadgeState::Ready;
    std::string label_ = "Ready";
    sf::Vector2f position_ = {0.0f, 0.0f};
};

} // namespace medicore::gui
