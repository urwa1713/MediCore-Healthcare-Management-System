#include "gui/components/ConfirmDialog.hpp"

#include "gui/components/DrawUtils.hpp"
#include "gui/theme/Theme.hpp"
#include "gui/theme/UIConstants.hpp"

#include <SFML/Graphics/RectangleShape.hpp>
#include <SFML/Graphics/Text.hpp>

using namespace std;

namespace medicore::gui
{

ConfirmDialog::ConfirmDialog()
    : dialogBounds_(
          {(static_cast<float>(layout::WindowWidth) - 480.0f) * 0.5f,
           (static_cast<float>(layout::WindowHeight) - 230.0f) * 0.5f},
          {480.0f, 230.0f}
      ),
      confirmButton_({{0.0f, 0.0f}, {120.0f, 42.0f}}, "Confirm", ButtonVariant::Danger),
      cancelButton_({{0.0f, 0.0f}, {120.0f, 42.0f}}, "Cancel", ButtonVariant::Outline)
{
    const float btnY = dialogBounds_.position.y + dialogBounds_.size.y - 62.0f;
    const float rightEdge = dialogBounds_.position.x + dialogBounds_.size.x - 24.0f;
    confirmButton_.setBounds({{rightEdge - 120.0f, btnY}, {120.0f, 42.0f}});
    cancelButton_.setBounds({{rightEdge - 252.0f, btnY}, {120.0f, 42.0f}});
}

void ConfirmDialog::open(const std::string& title,
                         const std::string& message,
                         const std::string& confirmLabel,
                         const std::string& cancelLabel,
                         bool destructive)
{
    title_ = title;
    message_ = message;
    confirmButton_.setLabel(confirmLabel);
    confirmButton_.setVariant(destructive ? ButtonVariant::Danger : ButtonVariant::Primary);
    cancelButton_.setLabel(cancelLabel);
    open_ = true;
}

void ConfirmDialog::close()
{
    open_ = false;
}

bool ConfirmDialog::isOpen() const
{
    return open_;
}

const std::string& ConfirmDialog::getTitle() const
{
    return title_;
}

const std::string& ConfirmDialog::getMessage() const
{
    return message_;
}

DialogResult ConfirmDialog::handleEvent(const sf::Event& event)
{
    if (!open_)
    {
        return DialogResult::None;
    }

    if (const auto* key = event.getIf<sf::Event::KeyPressed>())
    {
        if (key->code == sf::Keyboard::Key::Escape)
        {
            close();
            return DialogResult::Cancelled;
        }
    }

    if (confirmButton_.handleEvent(event))
    {
        close();
        return DialogResult::Confirmed;
    }

    if (cancelButton_.handleEvent(event))
    {
        close();
        return DialogResult::Cancelled;
    }

    return DialogResult::None;
}

void ConfirmDialog::render(sf::RenderTarget& target, const sf::Font& font) const
{
    if (!open_)
    {
        return;
    }

    sf::RectangleShape backdrop({
        static_cast<float>(layout::WindowWidth),
        static_cast<float>(layout::WindowHeight)
    });
    backdrop.setFillColor(theme::ModalBackdrop);
    target.draw(backdrop);

    draw_utils::drawSoftShadow(target, dialogBounds_, layout::BorderRadius, true);
    draw_utils::drawGlassPanel(
        target,
        dialogBounds_,
        layout::BorderRadius,
        theme::CardBackground,
        theme::CardBottom,
        theme::Border
    );

    const float pad = 24.0f;
    const float maxW = dialogBounds_.size.x - (2.0f * pad);

    const auto& heading = draw_utils::headingFont(font);
    const std::string titleClipped = draw_utils::fitTextToWidth(
        heading, title_, layout::FontHeading, maxW
    );
    sf::Text titleText(heading, titleClipped, layout::FontHeading);
    titleText.setFillColor(theme::PrimaryText);
    titleText.setPosition({dialogBounds_.position.x + pad, dialogBounds_.position.y + pad});
    draw_utils::drawText(target, titleText);

    sf::RectangleShape divider({maxW, 1.0f});
    divider.setPosition({dialogBounds_.position.x + pad, dialogBounds_.position.y + 58.0f});
    divider.setFillColor(theme::Border);
    target.draw(divider);

    const std::string msgClipped = draw_utils::fitTextToWidth(
        font, message_, layout::FontBody, maxW
    );
    sf::Text msgText(font, msgClipped, layout::FontBody);
    msgText.setFillColor(theme::SecondaryText);
    msgText.setPosition({dialogBounds_.position.x + pad, dialogBounds_.position.y + 78.0f});
    draw_utils::drawText(target, msgText);

    cancelButton_.render(target, font);
    confirmButton_.render(target, font);
}

} // namespace medicore::gui
