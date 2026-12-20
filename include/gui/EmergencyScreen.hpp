#pragma once

#include "gui/IScreen.hpp"
#include "gui/components/Button.hpp"
#include "gui/components/Dropdown.hpp"
#include "gui/components/Table.hpp"
#include "gui/components/TextInput.hpp"
#include "managers/EmergencyManager.hpp"

#include <memory>
#include <optional>
#include <vector>

namespace medicore
{

/**
 * @brief Simulated emergency intake & dispatch screen shell (Member B ownership).
 *
 * Always displays: "Simulation only — not a clinical triage tool."
 */
class FileManager;

class EmergencyScreen : public IScreen, private gui::ITableDataSource
{
public:
    struct RecordedRoute
    {
        int departments[DepartmentGraph::MAX_DEPARTMENTS] = {};
        int length = 0;
    };

    EmergencyScreen();
    ~EmergencyScreen() override;
    void bindBackend(EmergencyManager& emergencies, const DepartmentGraph& graph, FileManager& files);
    std::optional<int> consumeRouteDestination();
    std::optional<RecordedRoute> consumeHistoryRoute();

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
    EmergencyManager* emergencies_ = nullptr;
    const DepartmentGraph* departments_ = nullptr;
    FileManager* files_ = nullptr;
    gui::TextInput patientId_;
    gui::TextInput destinationId_;
    gui::Dropdown category_;
    gui::Button register_;
    gui::Button preview_;
    gui::Button dispatch_;
    gui::Button route_;
    gui::Button pendingTab_;
    gui::Button historyTab_;
    gui::Button viewRoute_;
    gui::Table cases_;
    gui::Table historyTable_;
    bool showingHistory_ = false;
    std::unique_ptr<EmergencyCase[]> rows_;
    int count_ = 0;
    std::optional<EmergencyCase> lastDispatched_;
    std::optional<int> requestedRoute_;
    std::optional<RecordedRoute> requestedHistoryRoute_;
    std::string message_;
    bool isError_ = false;

    struct DispatchRecord
    {
        EmergencyCase item;
        RecordedRoute route;
        std::string destination;
        std::string routeText;
    };

    // History belongs to this screen for the lifetime of the application.
    std::vector<DispatchRecord> history_;

    class HistoryRows : public gui::ITableDataSource
    {
    public:
        explicit HistoryRows(const EmergencyScreen& desk) : desk_(desk) {}
        int getRowCount() const override;
        std::string getCellText(int row, int column) const override;

    private:
        const EmergencyScreen& desk_;
    };

    HistoryRows historyRows_{*this};

    void registerCase();
    void dispatchCase();
    void recordDispatch(const EmergencyCase& item);
    void showHistory(bool show);
    const DispatchRecord& historyRecord(int row) const;
    const DispatchRecord* selectedDispatch() const;
    void renderHistory(sf::RenderTarget& target, const sf::Font& regular, const sf::Font& bold) const;
    void renderPending(sf::RenderTarget& target, const sf::Font& regular, const sf::Font& bold) const;
    void refresh();
    void report(const std::string& message, bool isError = false);
    std::string departmentName(int id) const;
    int getRowCount() const override;
    std::string getCellText(int row, int column) const override;
    std::optional<gui::BadgeState> getCellBadge(int row, int column) const override;
};

} // namespace medicore
