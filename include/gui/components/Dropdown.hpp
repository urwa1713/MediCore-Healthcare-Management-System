#pragma once

#include <SFML/Graphics/Font.hpp>
#include <SFML/Graphics/Rect.hpp>
#include <SFML/Graphics/RenderTarget.hpp>
#include <SFML/Window/Event.hpp>
#include <string>

namespace medicore::gui
{

/**
 * @brief Reusable single-select dropdown component backed by a fixed-capacity array
 *        (zero STL containers).
 */
class Dropdown
{
public:
    static constexpr int MAX_OPTIONS = 16;

    Dropdown() = default;
    Dropdown(sf::FloatRect bounds,
             const std::string& label,
             const std::string& placeholder = "Select an option...");

    void setBounds(sf::FloatRect bounds);
    void setLabel(const std::string& label);
    void setPlaceholder(const std::string& placeholder);
    void setEnabled(bool enabled);

    void clearOptions();
    bool addOption(const std::string& option);
    bool setSelectedIndex(int index);

    int getSelectedIndex() const;
    std::string getSelectedText() const;
    int getOptionCount() const;
    bool isOpen() const;
    bool isEnabled() const;
    void close();

    /**
     * @brief Processes mouse clicks, hover, and keyboard Up/Down/Enter/Escape.
     * @return true if the selected index changed.
     */
    bool handleEvent(const sf::Event& event);

    void render(sf::RenderTarget& target, const sf::Font& font) const;

private:
    sf::FloatRect bounds_ = {{0.0f, 0.0f}, {260.0f, 42.0f}};
    std::string label_;
    std::string placeholder_ = "Select an option...";
    std::string options_[MAX_OPTIONS];
    int optionCount_ = 0;
    int selectedIndex_ = -1;
    int hoveredOption_ = -1;
    bool open_ = false;
    bool enabled_ = true;

    sf::FloatRect getMenuBounds() const;
    sf::FloatRect getOptionRect(int index) const;
};

} // namespace medicore::gui
