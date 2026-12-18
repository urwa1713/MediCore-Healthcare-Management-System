#pragma once

#include "gui/components/StatusBadge.hpp"

#include <SFML/Graphics/Font.hpp>
#include <SFML/Graphics/Rect.hpp>
#include <SFML/Graphics/RenderTarget.hpp>
#include <SFML/Window/Event.hpp>
#include <string>
#include <optional>

namespace medicore::gui
{

/**
 * @brief Lightweight caller-provided row data interface (no secondary database or STL vectors).
 */
struct ITableDataSource
{
    virtual ~ITableDataSource() = default;
    virtual int getRowCount() const = 0;
    virtual std::string getCellText(int rowIndex, int columnIndex) const = 0;
    virtual std::optional<BadgeState> getCellBadge(int, int) const { return std::nullopt; }
};

/**
 * @brief Reusable data table component supporting column headers, row separators,
 *        empty states, row highlighting, clipped long text, and vertical scrolling.
 */
class Table
{
public:
    static constexpr int MAX_COLUMNS = 8;

    Table() = default;
    explicit Table(sf::FloatRect bounds, const std::string& emptyMessage = "No records to display.");

    void setBounds(sf::FloatRect bounds);
    void setRowHeight(float height);
    sf::FloatRect getBounds() const;
    void setEmptyMessage(const std::string& emptyMessage);
    void setEmptySubtitle(const std::string& emptySubtitle);
    void clearColumns();
    bool addColumn(const std::string& header, float widthFraction);

    void setDataSource(const ITableDataSource* dataSource);
    int getSelectedRow() const;
    void setSelectedRow(int rowIndex);
    int getScrollOffset() const;
    void resetScroll();

    /**
     * @brief Handles row click selection and vertical mouse-wheel scrolling.
     * @return true if selected row changed.
     */
    bool handleEvent(const sf::Event& event);

    void render(sf::RenderTarget& target, const sf::Font& font) const;

private:
    sf::FloatRect bounds_ = {{0.0f, 0.0f}, {640.0f, 360.0f}};
    std::string headers_[MAX_COLUMNS];
    float columnFractions_[MAX_COLUMNS] = {};
    int columnCount_ = 0;
    std::string emptyMessage_ = "No records to display.";
    std::string emptySubtitle_;
    const ITableDataSource* dataSource_ = nullptr; ///< Non-owning pointer

    float headerHeight_ = 40.0f;
    float rowHeight_ = 38.0f;
    int scrollOffset_ = 0;
    int selectedRow_ = -1;
    int hoveredRow_ = -1;

    int getVisibleRowCapacity() const;
    int getTotalRows() const;
    void clampScroll();
};

} // namespace medicore::gui
