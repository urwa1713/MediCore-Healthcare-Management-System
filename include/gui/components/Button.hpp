#pragma once

#include "gui/components/Label.hpp"

#include <SFML/Graphics/Color.hpp>
#include <SFML/Graphics/Font.hpp>
#include <SFML/Graphics/Rect.hpp>
#include <SFML/Graphics/RenderTarget.hpp>
#include <SFML/Window/Event.hpp>
#include <string>

namespace medicore::gui
{

enum class ButtonVariant
{
    Primary = 0,
    Secondary = 1,
    Outline = 2,
    Danger = 3,
    Neutral = 4,
    SoftAction = 5
};

/**
 * @brief Reusable rounded button supporting 6 theme variants, alignment, left icon space,
 *        hover, press, and disabled states.
 */
class Button
{
public:
    Button() = default;
    Button(sf::FloatRect bounds,
           const std::string& label,
           ButtonVariant variant = ButtonVariant::Primary);

    void setBounds(sf::FloatRect bounds);
    void setLabel(const std::string& label);
    void setVariant(ButtonVariant variant);
    void setEnabled(bool enabled);
    void setFontSize(unsigned int fontSize);
    void setContentAlignment(TextAlign align);
    void setHorizontalPadding(float padding);
    void setLeftIconSpace(float iconSpace);

    sf::FloatRect getBounds() const;
    const std::string& getLabel() const;
    bool isEnabled() const;
    bool isHovered() const;
    bool isPressed() const;

    /**
     * @brief Processes SFML mouse move/press/release events.
     * @return true only once per valid left-click release inside bounds while enabled.
     */
    bool handleEvent(const sf::Event& event);

    void render(sf::RenderTarget& target, const sf::Font& font) const;

private:
    sf::FloatRect bounds_ = {{0.0f, 0.0f}, {160.0f, 44.0f}};
    std::string label_;
    ButtonVariant variant_ = ButtonVariant::Primary;
    unsigned int fontSize_ = 14;
    TextAlign contentAlign_ = TextAlign::Center;
    float horizontalPadding_ = 16.0f;
    float leftIconSpace_ = 0.0f;
    bool enabled_ = true;
    bool hovered_ = false;
    bool pressed_ = false;

    void resolveColors(sf::Color& fill, sf::Color& border, sf::Color& text, bool hovered) const;
};

} // namespace medicore::gui
