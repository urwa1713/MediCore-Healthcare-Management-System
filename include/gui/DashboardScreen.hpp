#pragma once

#include "gui/IScreen.hpp"
#include "gui/components/Button.hpp"

#include <optional>
#include <string>

namespace medicore
{

/**
 * @brief Lightweight UI view-model passed into DashboardScreen once backend modules are integrated.
 *        All values default to 0 / false (unconnected UI state) with no secondary data storage.
 */
struct DashboardSummaryState
{
    // Three leading departments and one combined group for the rest.
    static constexpr int StaffingGroups = 4;
    std::string staffingLabels[StaffingGroups];
    int staffingCounts[StaffingGroups] = {};

    int totalPatients = 0;
    int registeredDoctors = 0;
    int waitingAppointments = 0;
    int pendingEmergencies = 0;
    int servedAppointments = 0;
    int cancelledAppointments = 0;

    bool patientModuleConnected = false;
    bool doctorModuleConnected = false;
    bool appointmentModuleConnected = false;
    bool emergencyModuleConnected = false;
    bool storageModuleConnected = false;
};

/**
 * @brief Dashboard with a cached hero texture and live summary from the application.
 */
class DashboardScreen : public IScreen
{
public:
    static constexpr int QUICK_ACTION_COUNT = 4;

    DashboardScreen();
    ~DashboardScreen() override;

    void setSummaryState(const DashboardSummaryState& state);
    const DashboardSummaryState& getSummaryState() const;
    bool hasHeroArtwork() const;
    void renderBackdrop(sf::RenderTarget& target) const;

    void onEnter() override;
    void onExit() override;
    void handleEvent(const sf::Event& event) override;
    void update(float deltaSeconds) override;
    void render(sf::RenderWindow& window,
                const sf::Font& regularFont,
                const sf::Font& boldFont) const override;
    void renderToTarget(sf::RenderTarget& target,
                        const sf::Font& regularFont,
                        const sf::Font& boldFont) const;

    std::optional<ScreenId> consumeRequestedNavigation() override;

    const char* getTitle() const override;
    const char* getSubtitle() const override;
    const char* getModuleBadge() const override;

private:
    DashboardSummaryState summaryState_;
    gui::Button quickActionButtons_[QUICK_ACTION_COUNT];
    sf::Texture heroArtwork_;
    sf::Texture blurredBackdrop_;
    std::optional<ScreenId> pendingNavigation_;

    void initializeLayout();
    void loadHeroArtwork();
    void renderHero(sf::RenderTarget& target, const sf::Font& regularFont, const sf::Font& boldFont) const;
    void renderActivity(sf::RenderTarget& target, const sf::Font& regularFont, const sf::Font& boldFont) const;
    void renderStaffing(sf::RenderTarget& target, const sf::Font& regularFont, const sf::Font& boldFont) const;
    void renderSummaryCards(sf::RenderTarget& target, const sf::Font& boldFont) const;
    void renderQuickActions(sf::RenderTarget& target, const sf::Font& regularFont) const;
    void renderSystemStatusPanel(sf::RenderTarget& target,
                                 const sf::Font& regularFont,
                                 const sf::Font& boldFont) const;

};

} // namespace medicore
