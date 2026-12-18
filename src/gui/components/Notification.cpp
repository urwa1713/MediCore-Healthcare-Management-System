#include "gui/components/Notification.hpp"

#include "gui/components/DrawUtils.hpp"
#include "gui/theme/Theme.hpp"
#include "gui/theme/UIConstants.hpp"

#include <SFML/Graphics/Text.hpp>

using namespace std;

namespace medicore::gui
{

Notification::Notification()
    : dismissButton_({{0.0f, 0.0f}, {74.0f, 30.0f}}, "Dismiss", ButtonVariant::Outline)
{
    dismissButton_.setFontSize(layout::FontSmall);
    setBounds(bounds_);
}

void Notification::setBounds(sf::FloatRect bounds)
{
    bounds_ = bounds;
    dismissButton_.setBounds({
        {bounds_.position.x + bounds_.size.x - 88.0f, bounds_.position.y + (bounds_.size.y - 30.0f) * 0.5f},
        {74.0f, 30.0f}
    });
}

void Notification::show(NotificationType type, const std::string& message, float durationSeconds)
{
    type_ = type;
    message_ = message;
    remainingSeconds_ = (durationSeconds > 0.0f) ? durationSeconds : DEFAULT_DURATION_SECONDS;
    visible_ = true;
}

void Notification::dismiss()
{
    visible_ = false;
    remainingSeconds_ = 0.0f;
}

bool Notification::isVisible() const
{
    return visible_;
}

NotificationType Notification::getType() const
{
    return type_;
}

const std::string& Notification::getMessage() const
{
    return message_;
}

bool Notification::handleEvent(const sf::Event& event)
{
    if (!visible_)
    {
        return false;
    }

    if (dismissButton_.handleEvent(event))
    {
        dismiss();
        return true;
    }

    return false;
}

void Notification::update(float deltaSeconds)
{
    if (!visible_)
    {
        return;
    }

    remainingSeconds_ -= deltaSeconds;
    if (remainingSeconds_ <= 0.0f)
    {
        dismiss();
    }
}

void Notification::render(sf::RenderTarget& target, const sf::Font& font) const
{
    if (!visible_)
    {
        return;
    }

    sf::Color bg = theme::InfoBackground;
    sf::Color border = theme::InfoBorder;
    sf::Color fg = theme::InfoText;
    const char* prefix = "[INFO] ";

    switch (type_)
    {
    case NotificationType::Success:
        bg = theme::SuccessBackground;
        border = theme::SuccessBorder;
        fg = theme::SuccessText;
        prefix = "[OK] ";
        break;
    case NotificationType::Error:
        bg = theme::ErrorBackground;
        border = theme::ErrorBorder;
        fg = theme::ErrorText;
        prefix = "[ERROR] ";
        break;
    case NotificationType::Warning:
        bg = theme::WarningBackground;
        border = theme::WarningBorder;
        fg = theme::WarningText;
        prefix = "[WARN] ";
        break;
    case NotificationType::Info:
        break;
    }

    draw_utils::drawSoftShadow(target, bounds_, layout::SmallRadius, true);
    draw_utils::drawRoundedRect(target, bounds_, layout::SmallRadius, bg, 1.5f, border);

    const string fullText = string(prefix) + message_;
    const float maxTextWidth = bounds_.size.x - 118.0f;
    const string clipped = draw_utils::fitTextToWidth(
        font, fullText, layout::FontBody, maxTextWidth
    );
    sf::Text text(font, sf::String::fromUtf8(clipped.begin(), clipped.end()), layout::FontBody);
    text.setFillColor(fg);
    const float textY = bounds_.position.y + (bounds_.size.y - static_cast<float>(layout::FontBody)) * 0.5f - 2.0f;
    text.setPosition({bounds_.position.x + 16.0f, textY});
    draw_utils::drawText(target, text);

    dismissButton_.render(target, font);
}

} // namespace medicore::gui
