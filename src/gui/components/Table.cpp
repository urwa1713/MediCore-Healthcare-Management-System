#include "gui/components/Table.hpp"

#include "gui/components/DrawUtils.hpp"
#include "gui/theme/Theme.hpp"
#include "gui/theme/UIConstants.hpp"

#include <SFML/Graphics/RectangleShape.hpp>
#include <SFML/Graphics/Text.hpp>

using namespace std;

namespace medicore::gui
{

Table::Table(sf::FloatRect bounds, const std::string& emptyMessage)
    : bounds_(bounds),
      emptyMessage_(emptyMessage)
{
}

void Table::setBounds(sf::FloatRect bounds)
{
    bounds_ = bounds;
    clampScroll();
}

sf::FloatRect Table::getBounds() const
{
    return bounds_;
}

void Table::setRowHeight(float height)
{
    rowHeight_ = height < 25.0f ? 25.0f : height;
    clampScroll();
}

void Table::setEmptyMessage(const std::string& emptyMessage)
{
    emptyMessage_ = emptyMessage;
}

void Table::setEmptySubtitle(const std::string& emptySubtitle)
{
    emptySubtitle_ = emptySubtitle;
}

void Table::clearColumns()
{
    columnCount_ = 0;
}

bool Table::addColumn(const std::string& header, float widthFraction)
{
    if (columnCount_ >= MAX_COLUMNS || widthFraction <= 0.0f)
    {
        return false;
    }
    headers_[columnCount_] = header;
    columnFractions_[columnCount_] = widthFraction;
    ++columnCount_;
    return true;
}

void Table::setDataSource(const ITableDataSource* dataSource)
{
    dataSource_ = dataSource;
    selectedRow_ = -1;
    hoveredRow_ = -1;
    clampScroll();
}

int Table::getSelectedRow() const
{
    return selectedRow_;
}

void Table::setSelectedRow(int rowIndex)
{
    const int total = getTotalRows();
    if (rowIndex < 0 || rowIndex >= total)
    {
        selectedRow_ = -1;
    }
    else
    {
        selectedRow_ = rowIndex;
    }
}

int Table::getScrollOffset() const
{
    return scrollOffset_;
}

void Table::resetScroll()
{
    scrollOffset_ = 0;
}

int Table::getVisibleRowCapacity() const
{
    const float bodyHeight = bounds_.size.y - headerHeight_;
    if (bodyHeight <= 0.0f || rowHeight_ <= 0.0f)
    {
        return 0;
    }
    return static_cast<int>(bodyHeight / rowHeight_);
}

int Table::getTotalRows() const
{
    return dataSource_ ? dataSource_->getRowCount() : 0;
}

void Table::clampScroll()
{
    const int total = getTotalRows();
    const int visible = getVisibleRowCapacity();
    const int maxScroll = (total > visible) ? (total - visible) : 0;
    if (scrollOffset_ < 0)
    {
        scrollOffset_ = 0;
    }
    if (scrollOffset_ > maxScroll)
    {
        scrollOffset_ = maxScroll;
    }
}

bool Table::handleEvent(const sf::Event& event)
{
    const int total = getTotalRows();
    const int visible = getVisibleRowCapacity();
    if (total <= 0 || visible <= 0)
    {
        hoveredRow_ = -1;
        return false;
    }

    if (const auto* wheel = event.getIf<sf::Event::MouseWheelScrolled>())
    {
        if (wheel->wheel == sf::Mouse::Wheel::Vertical)
        {
            const sf::Vector2f pos(static_cast<float>(wheel->position.x),
                                   static_cast<float>(wheel->position.y));
            if (bounds_.contains(pos))
            {
                scrollOffset_ -= static_cast<int>(wheel->delta);
                clampScroll();
            }
        }
        return false;
    }

    if (const auto* moved = event.getIf<sf::Event::MouseMoved>())
    {
        const sf::Vector2f pos(static_cast<float>(moved->position.x),
                               static_cast<float>(moved->position.y));
        hoveredRow_ = -1;
        const float bodyTop = bounds_.position.y + headerHeight_;
        if (bounds_.contains(pos) && pos.y >= bodyTop)
        {
            const int localRow = static_cast<int>((pos.y - bodyTop) / rowHeight_);
            const int candidate = scrollOffset_ + localRow;
            if (localRow < visible && candidate < total)
            {
                hoveredRow_ = candidate;
            }
        }
        return false;
    }

    if (const auto* pressed = event.getIf<sf::Event::MouseButtonPressed>())
    {
        if (pressed->button == sf::Mouse::Button::Left)
        {
            const sf::Vector2f pos(static_cast<float>(pressed->position.x),
                                   static_cast<float>(pressed->position.y));
            const float bodyTop = bounds_.position.y + headerHeight_;
            if (bounds_.contains(pos) && pos.y >= bodyTop)
            {
                const int localRow = static_cast<int>((pos.y - bodyTop) / rowHeight_);
                const int candidate = scrollOffset_ + localRow;
                if (localRow < visible && candidate < total)
                {
                    const bool changed = (selectedRow_ != candidate);
                    selectedRow_ = candidate;
                    return changed;
                }
            }
        }
    }

    return false;
}

void Table::render(sf::RenderTarget& target, const sf::Font& font) const
{
    draw_utils::drawSoftShadow(target, bounds_, layout::SmallRadius, false);
    draw_utils::drawRoundedRect(
        target, bounds_, layout::SmallRadius, theme::CardBackground, 1.0f, theme::Border
    );

    if (columnCount_ <= 0)
    {
        return;
    }

    // Header bar
    sf::RectangleShape headerBg({bounds_.size.x - 2.0f, headerHeight_});
    headerBg.setPosition({bounds_.position.x + 1.0f, bounds_.position.y + 1.0f});
    headerBg.setFillColor(theme::TableHeaderBackground);
    target.draw(headerBg);

    sf::RectangleShape headerSep({bounds_.size.x, 1.0f});
    headerSep.setPosition({bounds_.position.x, bounds_.position.y + headerHeight_});
    headerSep.setFillColor(theme::Border);
    target.draw(headerSep);

    float totalFraction = 0.0f;
    for (int c = 0; c < columnCount_; ++c)
    {
        totalFraction += columnFractions_[c];
    }
    if (totalFraction <= 0.0f)
    {
        totalFraction = 1.0f;
    }

    float colX = bounds_.position.x;
    for (int c = 0; c < columnCount_; ++c)
    {
        const float colW = (bounds_.size.x - 16.0f) * (columnFractions_[c] / totalFraction);
        const std::string headerClipped = draw_utils::fitTextToWidth(
            font, headers_[c], layout::FontSmall, colW - 16.0f
        );
        sf::Text hText(font, headerClipped, layout::FontSmall);
        hText.setFillColor(theme::PrimaryText);
        hText.setPosition({colX + 12.0f, bounds_.position.y + 12.0f});
        draw_utils::drawText(target, hText);
        colX += colW;
    }

    const int totalRows = getTotalRows();
    if (totalRows <= 0)
    {
        const std::string clippedEmpty = draw_utils::fitTextToWidth(
            font, emptyMessage_, layout::FontSubheading, bounds_.size.x - 40.0f
        );
        sf::Text emptyText(font, clippedEmpty, layout::FontSubheading);
        emptyText.setFillColor(emptySubtitle_.empty() ? theme::SecondaryText : theme::PrimaryText);
        const sf::FloatRect eb = emptyText.getLocalBounds();
        const float ex = bounds_.position.x + (bounds_.size.x - eb.size.x) * 0.5f - eb.position.x;
        const float centerY = bounds_.position.y + headerHeight_ + (bounds_.size.y - headerHeight_) * 0.5f;
        const float ey = emptySubtitle_.empty()
            ? (centerY - eb.size.y * 0.5f - eb.position.y)
            : (centerY - eb.size.y - 6.0f - eb.position.y);
        emptyText.setPosition({ex, ey});
        draw_utils::drawText(target, emptyText);

        if (!emptySubtitle_.empty())
        {
            const std::string clippedSub = draw_utils::fitTextToWidth(
                font, emptySubtitle_, layout::FontSmall, bounds_.size.x - 48.0f
            );
            sf::Text subText(font, clippedSub, layout::FontSmall);
            subText.setFillColor(theme::SecondaryText);
            const sf::FloatRect sb = subText.getLocalBounds();
            const float sx = bounds_.position.x + (bounds_.size.x - sb.size.x) * 0.5f - sb.position.x;
            subText.setPosition({sx, centerY + 6.0f});
            draw_utils::drawText(target, subText);
        }
        return;
    }

    const int visible = getVisibleRowCapacity();
    // Short directory rows and full-size records use the same centred baseline.
    const auto sample = sf::Text(font, "Ag", layout::FontBody).getLocalBounds();
    const float textOffset = (rowHeight_ - sample.size.y) / 2 - sample.position.y;
    for (int v = 0; v < visible; ++v)
    {
        const int rowIndex = scrollOffset_ + v;
        if (rowIndex >= totalRows)
        {
            break;
        }

        const float rowY = bounds_.position.y + headerHeight_ + static_cast<float>(v) * rowHeight_;
        const sf::FloatRect rowBounds({bounds_.position.x + 1.0f, rowY}, {bounds_.size.x - 2.0f, rowHeight_ - 1.0f});
        const bool hovered = draw_utils::pointerOver(target, rowBounds, rowIndex == hoveredRow_);
        if (rowIndex == selectedRow_ || hovered)
        {
            sf::RectangleShape rowBg({bounds_.size.x - 2.0f, rowHeight_ - 1.0f});
            rowBg.setPosition({bounds_.position.x + 1.0f, rowY});
            rowBg.setFillColor(
                (rowIndex == selectedRow_) ? theme::TableRowSelected : theme::TableRowHover
            );
            target.draw(rowBg);
            if (hovered)
            {
                sf::RectangleShape stripe({2.0f, rowBounds.size.y});
                stripe.setPosition(rowBounds.position);
                stripe.setFillColor(theme::AccentRose);
                target.draw(stripe);
            }
        }

        float cellX = bounds_.position.x;
        for (int c = 0; c < columnCount_; ++c)
        {
            const float colW = (bounds_.size.x - 16.0f) * (columnFractions_[c] / totalFraction);
            const std::string rawCell = dataSource_->getCellText(rowIndex, c);
            if (const auto state = dataSource_->getCellBadge(rowIndex, c))
            {
                StatusBadge badge(*state, rawCell, {cellX + 12, rowY + (rowHeight_ - 27) / 2});
                if (badge.computeSize(font).x <= colW - 12 && rowHeight_ >= 27)
                {
                    badge.render(target, font);
                    cellX += colW;
                    continue;
                }
            }
            const std::string clipped = draw_utils::fitTextToWidth(
                font, rawCell, layout::FontBody, colW - 16.0f
            );
            sf::Text cText(font, sf::String::fromUtf8(clipped.begin(), clipped.end()), layout::FontBody);
            cText.setFillColor(theme::PrimaryText);
            cText.setPosition({cellX + 12.0f, rowY + textOffset});
            draw_utils::drawText(target, cText);
            cellX += colW;
        }

        sf::RectangleShape rowSep({bounds_.size.x - 2.0f, 1.0f});
        rowSep.setPosition({bounds_.position.x + 1.0f, rowY + rowHeight_ - 1.0f});
        rowSep.setFillColor(theme::Border);
        target.draw(rowSep);
    }

    // Subtle vertical scrollbar indicator when overflowed
    if (totalRows > visible)
    {
        const float trackX = bounds_.position.x + bounds_.size.x - 10.0f;
        const float trackY = bounds_.position.y + headerHeight_ + 4.0f;
        const float trackH = bounds_.size.y - headerHeight_ - 8.0f;
        const float ratio = static_cast<float>(visible) / static_cast<float>(totalRows);
        const float thumbH = (trackH * ratio < 24.0f) ? 24.0f : (trackH * ratio);
        const float maxScroll = static_cast<float>(totalRows - visible);
        const float scrollProgress = (maxScroll > 0.0f) ? (static_cast<float>(scrollOffset_) / maxScroll) : 0.0f;
        const float thumbY = trackY + scrollProgress * (trackH - thumbH);

        draw_utils::drawRoundedRect(
            target,
            {{trackX, thumbY}, {5.0f, thumbH}},
            2.5f,
            theme::Border
        );
    }
}

} // namespace medicore::gui
