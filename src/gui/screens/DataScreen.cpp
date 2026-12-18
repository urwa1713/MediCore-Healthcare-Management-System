#include "gui/DataScreen.hpp"

#include "gui/components/Card.hpp"
#include "gui/components/DrawUtils.hpp"
#include "gui/components/Label.hpp"
#include "gui/theme/Theme.hpp"
#include "gui/theme/UIConstants.hpp"

#include <sstream>
#include <algorithm>

using namespace std;

namespace medicore
{

// Derive the table position from its card so it always clears the heading.
namespace
{
constexpr float storageHeight = 250.0f;
constexpr float storageWidth = 690.0f;
constexpr float previewTop = storageHeight + gui::layout::CardSpacing;

constexpr int visibleReportLines = 6;
}

DataScreen::DataScreen()
{
    const auto content = gui::layout::getContentAreaRect();
    const auto p = content.position;
    const float x = p.x + storageWidth + gui::layout::CardSpacing + 24;
    const float buttonWidth = content.size.x - storageWidth - gui::layout::CardSpacing - 48;
    save_ = gui::Button({{x, p.y + 79}, {buttonWidth, 43}}, "Save All");
    reload_ = gui::Button({{x, p.y + 134}, {buttonWidth, 43}}, "Reload All", gui::ButtonVariant::Outline);
    reset_ = gui::Button({{x, p.y + 189}, {buttonWidth, 43}}, "Reset Demo Data", gui::ButtonVariant::Danger);

    const float previewWidth = content.size.x - 48.0f;
    const float tabGap = 8.0f;
    const float tabWidth = (previewWidth - 300.0f - tabGap * 3.0f) / 4.0f;
    const float tabY = p.y + previewTop + 15.0f;
    const float tabX = p.x + 300.0f;
    const char* tabNames[] = {"Patients", "Doctors", "Appointments", "Emergency Cases"};
    for (int i = 0; i < 4; ++i)
    {
        previewTabs_[i] = gui::Button({{tabX + i * (tabWidth + tabGap), tabY}, {tabWidth, 32.0f}},
                                      tabNames[i], gui::ButtonVariant::Outline);
        previewTabs_[i].setFontSize(gui::layout::FontSmall);
    }
    previewTable_.setBounds({{p.x + 24.0f, tabY + 39.0f},
                             {previewWidth, content.size.y - (previewTop + 63.0f)}});
    previewTable_.setRowHeight(24.0f);
    previewTable_.addColumn("Record ID", 0.16f);
    previewTable_.addColumn("CSV Record Preview", 0.84f);
    previewTable_.setEmptyMessage("No records in this CSV yet.");
    previewTable_.setDataSource(this);
    selectPreview(PreviewType::Patients);
}

DataScreen::~DataScreen() = default;

void DataScreen::onEnter() { refreshPreviews(); }

void DataScreen::onExit()
{
    confirm_.close();
    requested_.reset();
}

void DataScreen::handleEvent(const sf::Event& event)
{
    if (confirm_.isOpen())
    {
        if (confirm_.handleEvent(event) == gui::DialogResult::Confirmed) requested_ = Action::Reset;
        return;
    }
    if (const auto* wheel = event.getIf<sf::Event::MouseWheelScrolled>())
    {
        const auto p = gui::layout::getContentAreaRect().position;
        const sf::FloatRect reportArea(p, {storageWidth, storageHeight});
        if (reportArea.contains(sf::Vector2f(wheel->position)))
        {
            const int maxScroll = max(0, static_cast<int>(reportLines_.size()) - visibleReportLines);
            if (wheel->delta != 0)
                reportScroll_ = clamp(reportScroll_ + (wheel->delta < 0 ? 1 : -1), 0, maxScroll);
            return;
        }
    }
    if (save_.handleEvent(event)) requested_ = Action::Save;
    if (reload_.handleEvent(event)) requested_ = Action::Reload;
    if (reset_.handleEvent(event))
    {
        confirm_.open("Reset Demo Data?", "Clear all saved records and restore default departments?", "Reset");
    }
    for (int i = 0; i < 4; ++i)
    {
        if (!previewTabs_[i].handleEvent(event)) continue;
        selectPreview(static_cast<PreviewType>(i));
    }
    previewTable_.handleEvent(event);
}

void DataScreen::update(float) {}

std::optional<DataScreen::Action> DataScreen::consumeAction()
{
    const auto result = requested_;
    requested_.reset();
    return result;
}

void DataScreen::setReport(const string& directory, const PersistenceReport& report, bool success)
{
    directory_ = directory;
    report_ = report;
    success_ = success;
    reportScroll_ = 0;
    reportLines_.clear();
    for (int i = 0; i < report.diagnosticCount; ++i)
    {
        const auto& entry = report.diagnostics[i];
        reportLines_.push_back(entry.filename + ", row " + to_string(entry.rowNumber) + ": " + entry.reason);
    }
    if (report.suppressedDiagnosticCount > 0)
        reportLines_.push_back(to_string(report.suppressedDiagnosticCount) + " additional issues were counted.");
    istringstream summary(report.summaryMessage);
    string line;
    while (getline(summary, line)) reportLines_.push_back(line);
    previewTable_.resetScroll();
    previewTable_.setSelectedRow(-1);
    refreshPreviews();
}

void DataScreen::selectPreview(PreviewType type)
{
    activePreview_ = type;
    for (int i = 0; i < 4; ++i)
    {
        previewTabs_[i].setVariant(i == static_cast<int>(type)
            ? gui::ButtonVariant::Primary : gui::ButtonVariant::Outline);
    }
    refreshPreviews();
}

void DataScreen::refreshPreviews()
{
    previewCount_ = 0;
    if (directory_.empty()) return;
    int total = 0;
    const bool read = FileManager(directory_).previewSavedCsv(activePreview_, previewRows_,
                                                               PreviewLimit, previewCount_, total);
    previewTable_.setEmptyMessage(read ? "No records in this CSV yet." : "Could not read this CSV.");
    previewTable_.resetScroll();
    previewTable_.setSelectedRow(-1);
}

int DataScreen::getRowCount() const { return previewCount_; }

string DataScreen::getCellText(int row, int column) const
{
    if (row < 0 || row >= previewCount_) return "";
    const auto& item = previewRows_[row];
    return column == 0 ? item.id : item.details;
}

void DataScreen::render(sf::RenderWindow& window, const sf::Font& regular, const sf::Font& bold) const
{
    renderToTarget(window, regular, bold);
}

void DataScreen::renderToTarget(sf::RenderTarget& window, const sf::Font& regular, const sf::Font& bold) const
{
    const auto content = gui::layout::getContentAreaRect();
    const auto p = content.position;
    const auto actions = p + sf::Vector2f{storageWidth + gui::layout::CardSpacing, 0};
    gui::Card({p, {storageWidth, storageHeight}}, "Data Storage",
        "Directory: " + gui::draw_utils::fitTextToWidth(regular, directory_, 14, storageWidth - 130)).render(window, bold, regular);
    gui::Card({actions, {content.size.x - storageWidth - gui::layout::CardSpacing, storageHeight}}, "Actions").render(window, bold, regular);
    save_.render(window, regular);
    reload_.render(window, regular);
    reset_.render(window, regular);
    const string counts = "Loaded: " + to_string(report_.recordsLoaded) + "   Saved: " +
        to_string(report_.recordsSaved) + "   Skipped: " +
        to_string(report_.skippedInvalidRows + report_.skippedDuplicateIDs + report_.skippedInvalidReferences);
    const sf::Color statusColor = success_ ? gui::theme::PrimaryText : gui::theme::ErrorText;
    gui::Label(counts, 16, statusColor, {p.x + 24.0f, p.y + 94.0f}).render(window, bold);
    for (int i = 0; i < visibleReportLines && reportScroll_ + i < static_cast<int>(reportLines_.size()); ++i)
    {
        const string& line = reportLines_[reportScroll_ + i];
        gui::Label(gui::draw_utils::fitTextToWidth(regular, line, 14, storageWidth - 48),
                   14, statusColor, {p.x + 24.0f, p.y + 130.0f + i * 18.0f}).render(window, regular);
    }
    gui::Card previewCard({{p.x, p.y + previewTop}, {content.size.x, content.size.y - previewTop}},
                          "Saved CSV Preview", "");
    previewCard.setShowHeaderDivider(false);
    previewCard.render(window, bold, regular);
    for (const auto& tab : previewTabs_) tab.render(window, regular);
    previewTable_.render(window, regular);
    confirm_.render(window, regular);
}

const char* DataScreen::getTitle() const { return "Data & Settings"; }
const char* DataScreen::getSubtitle() const { return "Save, reload and preview records from your CSV files"; }
const char* DataScreen::getModuleBadge() const { return "CSV Persistence"; }

} // namespace medicore
