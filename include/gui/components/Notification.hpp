#pragma once

#include "gui/components/Button.hpp"

#include <SFML/Graphics/Font.hpp>
#include <SFML/Graphics/Rect.hpp>
#include <SFML/Graphics/RenderTarget.hpp>
#include <SFML/Window/Event.hpp>
#include <string>

namespace medicore::gui
{

enum class NotificationType
{
    Success = 0,
    Error = 1,
    Info = 2,
    Warning = 3
};

/**
 * @brief Lightweight notification banner supporting Success, Error, Info, and Warning states
 *        with readable duration and dismiss button.
 */
class Notification
{
public:
    static constexpr float DEFAULT_DURATION_SECONDS = 5.5f;

    Notification();

    void setBounds(sf::FloatRect bounds);
    void show(NotificationType type,
              const std::string& message,
              float durationSeconds = DEFAULT_DURATION_SECONDS);
    void dismiss();

    bool isVisible() const;
    NotificationType getType() const;
    const std::string& getMessage() const;

    bool handleEvent(const sf::Event& event);
    void update(float deltaSeconds);
    void render(sf::RenderTarget& target, const sf::Font& font) const;

private:
    sf::FloatRect bounds_ = {{820.0f, 676.0f}, {494.0f, 62.0f}};
    NotificationType type_ = NotificationType::Info;
    std::string message_;
    bool visible_ = false;
    float remainingSeconds_ = 0.0f;
    Button dismissButton_;
};

} // namespace medicore::gui
