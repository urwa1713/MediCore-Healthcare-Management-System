#pragma once

#include "gui/IScreen.hpp"
#include "gui/components/Button.hpp"
#include "gui/components/ConfirmDialog.hpp"
#include "gui/components/Table.hpp"
#include "persistence/FileManager.hpp"
#include <vector>

namespace medicore
{

/**
 * @brief Persistence & demo data management screen shell (Shared ownership).
 */
class DataScreen : public IScreen, private gui::ITableDataSource
{
public:
    static constexpr int PreviewLimit = 10;

    DataScreen();
    ~DataScreen() override;
    enum class Action { Save, Reload, Reset };
    using PreviewType = FileManager::PreviewFile;
    std::optional<Action> consumeAction();
    void setReport(const std::string& directory, const PersistenceReport& report, bool success);

    void onEnter() override;
    void onExit() override;
    void handleEvent(const sf::Event& event) override;
    void update(float deltaSeconds) override;
    void render(sf::RenderWindow& window,
                const sf::Font& regularFont,
                const sf::Font& boldFont) const override;
    void renderToTarget(sf::RenderTarget& target, const sf::Font& regular, const sf::Font& bold) const;

    const char* getTitle() const override;
    const char* getSubtitle() const override;
    const char* getModuleBadge() const override;

private:
    gui::Button save_;
    gui::Button reload_;
    gui::Button reset_;
    gui::Button previewTabs_[4];
    gui::ConfirmDialog confirm_;
    gui::Table previewTable_;
    PersistenceReport report_;
    FileManager::PreviewRow previewRows_[PreviewLimit];
    int previewCount_ = 0;
    std::vector<std::string> reportLines_;
    int reportScroll_ = 0;
    PreviewType activePreview_ = PreviewType::Patients;
    std::optional<Action> requested_;
    std::string directory_;
    bool success_ = true;

    int getRowCount() const override;
    std::string getCellText(int row, int column) const override;
    void refreshPreviews();
    void selectPreview(PreviewType type);
};

} // namespace medicore
