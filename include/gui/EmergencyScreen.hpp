#pragma once

#include "gui/IScreen.hpp"
#include "gui/components/Button.hpp"
#include "gui/components/Dropdown.hpp"
#include "gui/components/Table.hpp"
#include "gui/components/TextInput.hpp"
#include "managers/EmergencyManager.hpp"

#include <memory>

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
    EmergencyScreen();
    ~EmergencyScreen() override;
    void bindBackend(EmergencyManager& emergencies, const DepartmentGraph& graph, FileManager& files);
    std::optional<int> consumeRouteDestination();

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
    gui::Table cases_;
    std::unique_ptr<EmergencyCase[]> rows_;
    int count_ = 0;
    std::optional<EmergencyCase> lastDispatched_;
    std::optional<int> requestedRoute_;
    std::string message_;
    bool isError_ = false;

    void registerCase();
    void dispatchCase();
    void refresh();
    void report(const std::string& message, bool isError = false);
    std::string departmentName(int id) const;
    int getRowCount() const override;
    std::string getCellText(int row, int column) const override;
    std::optional<gui::BadgeState> getCellBadge(int row, int column) const override;
};

} // namespace medicore
