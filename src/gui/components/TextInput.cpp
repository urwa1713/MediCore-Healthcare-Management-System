#include "gui/components/TextInput.hpp"

#include "gui/components/DrawUtils.hpp"
#include "gui/theme/Theme.hpp"
#include "gui/theme/UIConstants.hpp"

#include <SFML/Graphics/RectangleShape.hpp>
#include <SFML/Graphics/Text.hpp>
#include <SFML/System/String.hpp>
#include <cstdint>

using namespace std;

namespace medicore::gui
{

namespace
{

std::size_t utf8CodepointCount(const std::string& utf8)
{
    std::size_t count = 0;
    for (unsigned char ch : utf8)
    {
        if ((ch & 0xC0u) != 0x80u)
        {
            ++count;
        }
    }
    return count;
}

void popLastUtf8Codepoint(std::string& utf8)
{
    while (!utf8.empty())
    {
        const unsigned char last = static_cast<unsigned char>(utf8.back());
        utf8.pop_back();
        if ((last & 0xC0u) != 0x80u)
        {
            break;
        }
    }
}

void popFirstUtf8Codepoint(std::string& utf8)
{
    if (utf8.empty())
    {
        return;
    }
    utf8.erase(utf8.begin());
    while (!utf8.empty() && (static_cast<unsigned char>(utf8.front()) & 0xC0u) == 0x80u)
    {
        utf8.erase(utf8.begin());
    }
}

} // namespace

TextInput::TextInput(sf::FloatRect bounds,
                     const std::string& label,
                     const std::string& placeholder)
    : bounds_(bounds),
      label_(label),
      placeholder_(placeholder)
{
}

void TextInput::setBounds(sf::FloatRect bounds)
{
    bounds_ = bounds;
}

void TextInput::setLabel(const std::string& label)
{
    label_ = label;
}

void TextInput::setPlaceholder(const std::string& placeholder)
{
    placeholder_ = placeholder;
}

void TextInput::setText(const std::string& text)
{
    text_ = (text.size() > maxLength_) ? text.substr(0, maxLength_) : text;
}

void TextInput::clear()
{
    text_.clear();
}

void TextInput::setMaxLength(std::size_t maxLength)
{
    maxLength_ = (maxLength == 0) ? 1 : maxLength;
    if (text_.size() > maxLength_)
    {
        text_.resize(maxLength_);
    }
}

void TextInput::setNumericOnly(bool numericOnly)
{
    numericOnly_ = numericOnly;
}

void TextInput::setEnabled(bool enabled)
{
    enabled_ = enabled;
    if (!enabled_)
    {
        hovered_ = false;
        focused_ = false;
    }
}

void TextInput::setFocused(bool focused)
{
    focused_ = enabled_ && focused;
    if (focused_)
    {
        blinkTimer_ = 0.0f;
        showCursor_ = true;
    }
}

void TextInput::setError(bool hasError, const std::string& errorMessage)
{
    hasError_ = hasError;
    errorMessage_ = errorMessage;
}

const std::string& TextInput::getText() const
{
    return text_;
}

bool TextInput::isEnabled() const
{
    return enabled_;
}

bool TextInput::isFocused() const
{
    return focused_;
}

bool TextInput::hasError() const
{
    return hasError_;
}

const std::string& TextInput::getErrorMessage() const
{
    return errorMessage_;
}

sf::FloatRect TextInput::getBounds() const
{
    return bounds_;
}

bool TextInput::handleEvent(const sf::Event& event)
{
    if (!enabled_)
    {
        hovered_ = false;
        focused_ = false;
        return false;
    }

    if (const auto* moved = event.getIf<sf::Event::MouseMoved>())
    {
        const sf::Vector2f pos(static_cast<float>(moved->position.x),
                               static_cast<float>(moved->position.y));
        hovered_ = bounds_.contains(pos);
        return false;
    }

    if (const auto* pressed = event.getIf<sf::Event::MouseButtonPressed>())
    {
        if (pressed->button == sf::Mouse::Button::Left)
        {
            const sf::Vector2f pos(static_cast<float>(pressed->position.x),
                                   static_cast<float>(pressed->position.y));
            const bool inside = bounds_.contains(pos);
            if (inside)
            {
                setFocused(true);
                return true;
            }
            if (focused_)
            {
                setFocused(false);
            }
        }
        return false;
    }

    if (!focused_)
    {
        return false;
    }

    if (const auto* keyPressed = event.getIf<sf::Event::KeyPressed>())
    {
        if (keyPressed->code == sf::Keyboard::Key::Backspace)
        {
            if (!text_.empty())
            {
                popLastUtf8Codepoint(text_);
                blinkTimer_ = 0.0f;
                showCursor_ = true;
                return true;
            }
            return false;
        }
        if (keyPressed->code == sf::Keyboard::Key::Escape)
        {
            focused_ = false;
            return true;
        }
    }

    if (const auto* entered = event.getIf<sf::Event::TextEntered>())
    {
        const char32_t code = entered->unicode;
        // Ignore ASCII/C1 control characters and invalid Unicode codepoints
        if (code < 32 || code == 127 || (code >= 0x80 && code <= 0x9F) || code > 0x10FFFF)
        {
            return false;
        }

        if (numericOnly_ && (code < U'0' || code > U'9'))
        {
            return false;
        }

        if (utf8CodepointCount(text_) < maxLength_)
        {
            const auto encoded = sf::String(code).toUtf8();
            text_.append(reinterpret_cast<const char*>(encoded.data()), encoded.size());
            blinkTimer_ = 0.0f;
            showCursor_ = true;
            return true;
        }
    }

    return false;
}

void TextInput::update(float deltaSeconds)
{
    if (!focused_)
    {
        showCursor_ = false;
        return;
    }

    blinkTimer_ += deltaSeconds;
    if (blinkTimer_ >= 0.5f)
    {
        blinkTimer_ = 0.0f;
        showCursor_ = !showCursor_;
    }
}

void TextInput::render(sf::RenderTarget& target, const sf::Font& font) const
{
    if (!label_.empty())
    {
        sf::Text labelText(font, label_, layout::FontSmall);
        labelText.setFillColor(hasError_ ? theme::EmergencyAccent : theme::PrimaryText);
        labelText.setPosition({bounds_.position.x, bounds_.position.y - layout::FieldLabelSpace});
        draw_utils::drawText(target, labelText);
    }

    const bool hovered = enabled_ && draw_utils::pointerOver(target, bounds_, hovered_);
    if (hovered && !focused_ && !hasError_) draw_utils::drawHoverHalo(target, bounds_, layout::SmallRadius);
    const sf::Color bg = !enabled_
        ? theme::DisabledBackground
        : ((hovered && !focused_) ? theme::InputHoverBackground : theme::CardBackground);
    const sf::Color border = hasError_
        ? theme::EmergencyAccent
        : (focused_ ? theme::ActiveNavigation : (hovered ? theme::InputBorderHover : theme::Border));
    const float outlineWidth = (focused_ || hasError_) ? 1.75f : 1.0f;

    if (focused_ && !hasError_)
    {
        const sf::FloatRect halo(
            {bounds_.position.x - 2.0f, bounds_.position.y - 2.0f},
            {bounds_.size.x + 4.0f, bounds_.size.y + 4.0f}
        );
        draw_utils::drawRoundedRect(target, halo, layout::SmallRadius + 2.0f, theme::FocusHalo);
    }

    draw_utils::drawRoundedRect(target, bounds_, layout::SmallRadius, bg, outlineWidth, border);

    const float paddingX = 12.0f;
    const float maxTextWidth = bounds_.size.x - (2.0f * paddingX) - 6.0f;
    const bool showingPlaceholder = text_.empty() && !placeholder_.empty() && !focused_;
    const std::string& rawDisplay = showingPlaceholder ? placeholder_ : text_;

    // Keep tail visible if typed text exceeds input box width
    std::string displayText = rawDisplay;
    sf::Text probe(font, sf::String::fromUtf8(displayText.begin(), displayText.end()), layout::FontBody);
    while (!displayText.empty() && probe.getLocalBounds().size.x > maxTextWidth)
    {
        if (showingPlaceholder)
        {
            displayText = draw_utils::fitTextToWidth(font, rawDisplay, layout::FontBody, maxTextWidth);
            break;
        }
        popFirstUtf8Codepoint(displayText);
        probe.setString(sf::String::fromUtf8(displayText.begin(), displayText.end()));
    }

    sf::Text valueText(font, sf::String::fromUtf8(displayText.begin(), displayText.end()), layout::FontBody);
    valueText.setFillColor(
        !enabled_ ? theme::DisabledText
                  : (showingPlaceholder ? theme::SecondaryText : theme::PrimaryText)
    );
    const float textY = bounds_.position.y + (bounds_.size.y - static_cast<float>(layout::FontBody)) * 0.5f - 2.0f;
    valueText.setPosition({bounds_.position.x + paddingX, textY});
    draw_utils::drawText(target, valueText);

    if (focused_ && showCursor_)
    {
        float cursorX = bounds_.position.x + paddingX;
        if (!displayText.empty())
        {
            std::size_t trailingSpaces = 0;
            for (std::size_t idx = displayText.size(); idx > 0 && displayText[idx - 1] == ' '; --idx)
            {
                ++trailingSpaces;
            }
            const sf::FloatRect vb = valueText.getLocalBounds();
            if (vb.size.x > 0.0f)
            {
                cursorX = valueText.getPosition().x + vb.position.x + vb.size.x + 2.0f;
            }
            if (trailingSpaces > 0)
            {
                const float spaceAdv = font.getGlyph(U' ', layout::FontBody, false).advance;
                cursorX += static_cast<float>(trailingSpaces) * spaceAdv;
            }
        }
        sf::RectangleShape cursor({1.5f, 18.0f});
        cursor.setPosition({cursorX, bounds_.position.y + (bounds_.size.y - 18.0f) * 0.5f});
        cursor.setFillColor(theme::ActiveNavigation);
        target.draw(cursor);
    }

    if (hasError_ && !errorMessage_.empty())
    {
        const std::string clippedErr = draw_utils::fitTextToWidth(
            font, errorMessage_, layout::FontMicro, bounds_.size.x
        );
        sf::Text errText(font, clippedErr, layout::FontMicro);
        errText.setFillColor(theme::EmergencyAccent);
        errText.setPosition({bounds_.position.x, bounds_.position.y + bounds_.size.y + 4.0f});
        draw_utils::drawText(target, errText);
    }
}

} // namespace medicore::gui
