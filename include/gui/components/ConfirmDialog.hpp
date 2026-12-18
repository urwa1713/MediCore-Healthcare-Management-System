#pragma once

#include "gui/components/Button.hpp"

#include <SFML/Graphics/Font.hpp>
#include <SFML/Graphics/Rect.hpp>
#include <SFML/Graphics/RenderTarget.hpp>
#include <SFML/Window/Event.hpp>
#include <string>

namespace medicore::gui
{

enum class DialogResult
{
    None = 0,
    Confirmed = 1,
    Cancelled = 2
};

/**
 * @brief Reusable modal confirmation dialog infrastructure (e.g., for future delete/reset prompts).
 */
class ConfirmDialog
{
public:
    ConfirmDialog();

    void open(const std::string& title,
              const std::string& message,
              const std::string& confirmLabel = "Confirm",
              const std::string& cancelLabel = "Cancel",
              bool destructive = true);
    void close();

    bool isOpen() const;
    const std::string& getTitle() const;
    const std::string& getMessage() const;

    /**
     * @brief Handles confirm/cancel clicks and Escape key while modal is open.
     */
    DialogResult handleEvent(const sf::Event& event);

    void render(sf::RenderTarget& target, const sf::Font& font) const;

private:
    sf::FloatRect dialogBounds_;
    std::string title_;
    std::string message_;
    bool open_ = false;
    Button confirmButton_;
    Button cancelButton_;
};

} // namespace medicore::gui
