#pragma once

namespace medicore
{

/**
 * @brief Identifiers for the 9 SFML GUI screens.
 */
enum class ScreenId
{
    Dashboard = 0,
    Patients = 1,
    Doctors = 2,
    Appointments = 3,
    EmergencyDesk = 4,
    DepartmentRouting = 5,
    DsaMonitor = 6,
    Reports = 7,
    DataAndSettings = 8
};

/**
 * @brief Manages active GUI screen navigation and screen history state.
 */
class ScreenManager
{
public:
    static constexpr int SCREEN_COUNT = 9;

    ScreenManager();
    ~ScreenManager();

    bool navigateTo(ScreenId screen);
    ScreenId getCurrentScreen() const;
    ScreenId getPreviousScreen() const;

    static bool isValidScreen(ScreenId screen);
    static int toIndex(ScreenId screen);
    static const char* getScreenTitle(ScreenId screen);
    static const char* getScreenSubtitle(ScreenId screen);

private:
    ScreenId currentScreen_ = ScreenId::Dashboard;
    ScreenId previousScreen_ = ScreenId::Dashboard;
};

} // namespace medicore
