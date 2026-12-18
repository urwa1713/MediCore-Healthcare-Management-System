#pragma once

#include <SFML/Graphics/Font.hpp>
#include <SFML/Graphics/Rect.hpp>
#include <SFML/Graphics/RenderTarget.hpp>
#include <SFML/Window/Event.hpp>
#include <string>

namespace medicore::gui
{

/**
 * @brief Reusable single-line text input component for future MediCore forms.
 *
 * Supports:
 * - Visible field label above/beside the box (never placeholder-only).
 * - Focus/unfocus via mouse click or programmatic setter.
 * - Printable ASCII text entry, backspace, maxLength, numericOnly mode, disabled, error state.
 * - Safe handling of unexpected/control characters without crashing.
 */
class TextInput
{
public:
    static constexpr std::size_t DEFAULT_MAX_LENGTH = 64;

    TextInput() = default;
    TextInput(sf::FloatRect bounds,
              const std::string& label,
              const std::string& placeholder = "");

    void setBounds(sf::FloatRect bounds);
    void setLabel(const std::string& label);
    void setPlaceholder(const std::string& placeholder);
    void setText(const std::string& text);
    void clear();

    void setMaxLength(std::size_t maxLength);
    void setNumericOnly(bool numericOnly);
    void setEnabled(bool enabled);
    void setFocused(bool focused);
    void setError(bool hasError, const std::string& errorMessage = "");

    const std::string& getText() const;
    bool isEnabled() const;
    bool isFocused() const;
    bool hasError() const;
    const std::string& getErrorMessage() const;
    sf::FloatRect getBounds() const;

    /**
     * @brief Processes mouse clicks, text entry, and backspace/escape keys.
     * @return true if text content changed or focus changed.
     */
    bool handleEvent(const sf::Event& event);

    void update(float deltaSeconds);
    void render(sf::RenderTarget& target, const sf::Font& font) const;

private:
    sf::FloatRect bounds_ = {{0.0f, 0.0f}, {260.0f, 42.0f}};
    std::string label_;
    std::string placeholder_;
    std::string text_;
    std::string errorMessage_;
    std::size_t maxLength_ = DEFAULT_MAX_LENGTH;
    bool numericOnly_ = false;
    bool enabled_ = true;
    bool hovered_ = false;
    bool focused_ = false;
    bool hasError_ = false;
    float blinkTimer_ = 0.0f;
    bool showCursor_ = true;
};

} // namespace medicore::gui
