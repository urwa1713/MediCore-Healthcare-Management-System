#include "controllers/ScreenManager.hpp"

using namespace std;

namespace medicore
{

ScreenManager::ScreenManager() = default;
ScreenManager::~ScreenManager() = default;

bool ScreenManager::isValidScreen(ScreenId screen)
{
    const int idx = static_cast<int>(screen);
    return idx >= 0 && idx < SCREEN_COUNT;
}

int ScreenManager::toIndex(ScreenId screen)
{
    return isValidScreen(screen) ? static_cast<int>(screen) : 0;
}

bool ScreenManager::navigateTo(ScreenId screen)
{
    if (!isValidScreen(screen))
    {
        return false;
    }

    if (screen != currentScreen_)
    {
        previousScreen_ = currentScreen_;
        currentScreen_ = screen;
    }
    return true;
}

ScreenId ScreenManager::getCurrentScreen() const
{
    return currentScreen_;
}

ScreenId ScreenManager::getPreviousScreen() const
{
    return previousScreen_;
}

const char* ScreenManager::getScreenTitle(ScreenId screen)
{
    switch (screen)
    {
    case ScreenId::Dashboard:         return "Dashboard";
    case ScreenId::Patients:          return "Patient Management";
    case ScreenId::Doctors:           return "Doctor Management";
    case ScreenId::Appointments:      return "Appointment Management";
    case ScreenId::EmergencyDesk:     return "Emergency Simulation Desk";
    case ScreenId::DepartmentRouting: return "Department Routing";
    case ScreenId::DsaMonitor:         return "DSA Monitor";
    case ScreenId::Reports:           return "Reports & Analytics";
    case ScreenId::DataAndSettings:   return "Data & Settings";
    }
    return "Dashboard";
}

const char* ScreenManager::getScreenSubtitle(ScreenId screen)
{
    switch (screen)
    {
    case ScreenId::Dashboard:
        return "Hospital Management Overview";
    case ScreenId::Patients:
        return "Register, search and manage patient records";
    case ScreenId::Doctors:
        return "Manage doctor records and department assignments";
    case ScreenId::Appointments:
        return "Routine patient check-in and waiting queue";
    case ScreenId::EmergencyDesk:
        return "Priority scheduling demonstration using Max Heap";
    case ScreenId::DepartmentRouting:
        return "Find the shortest route between hospital departments";
    case ScreenId::DsaMonitor:
        return "Explore the data structures behind MediCore";
    case ScreenId::Reports:
        return "Review activity and workload from current records";
    case ScreenId::DataAndSettings:
        return "Manage application data and demonstration environment";
    }
    return "Hospital Management Overview";
}

} // namespace medicore
