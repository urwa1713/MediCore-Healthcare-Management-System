#include "gui/Application.hpp"

#include "gui/AppointmentScreen.hpp"
#include "gui/DashboardScreen.hpp"
#include "gui/DataScreen.hpp"
#include "gui/DoctorScreen.hpp"
#include "gui/DsaMonitorScreen.hpp"
#include "gui/EmergencyScreen.hpp"
#include "gui/PatientScreen.hpp"
#include "gui/ReportsScreen.hpp"
#include "gui/RoutingScreen.hpp"
#include "gui/RuntimePaths.hpp"
#include "gui/components/DrawUtils.hpp"
#include "gui/theme/Theme.hpp"

#include <SFML/System/Clock.hpp>
#include <SFML/Window/VideoMode.hpp>
#include <cmath>
#include <filesystem>
#include <memory>
#include <optional>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

using namespace std;

namespace medicore
{

std::filesystem::path executableDirectory()
{
#ifdef _WIN32
    // Windows module paths can exceed MAX_PATH and may contain Unicode.
    std::wstring buffer(MAX_PATH, L'\0');
    while (true)
    {
        const auto size = ::GetModuleFileNameW(nullptr, buffer.data(), static_cast<DWORD>(buffer.size()));
        if (size == 0) return {};
        if (size < buffer.size())
        {
            buffer.resize(size);
            return std::filesystem::path(buffer).parent_path();
        }
        buffer.resize(buffer.size() * 2);
    }
#elif defined(__linux__)
    std::error_code error;
    const auto executable = std::filesystem::read_symlink("/proc/self/exe", error);
    return error ? std::filesystem::path{} : executable.parent_path();
#else
    std::error_code error;
    return std::filesystem::current_path(error);
#endif
}

std::filesystem::path resolveDataDirectory(const std::filesystem::path& executableDir)
{
    const auto buildDir = executableDir.parent_path();
    const auto projectDir = buildDir.parent_path();
    std::error_code error;
    if (executableDir.filename() == "bin" && buildDir.filename() == "build" &&
        std::filesystem::is_regular_file(projectDir / "CMakeLists.txt", error))
    {
        return projectDir / "data";
    }
    return executableDir / "data";
}

namespace
{

sf::Vector2i mapToViewInt(const sf::RenderWindow& window, sf::Vector2i pixelPos)
{
    const sf::Vector2f coords = window.mapPixelToCoords(pixelPos);
    return {
        static_cast<int>(std::lround(coords.x)),
        static_cast<int>(std::lround(coords.y))
    };
}

sf::Event normalizeEvent(const sf::RenderWindow& window, const sf::Event& event)
{
    if (const auto* moved = event.getIf<sf::Event::MouseMoved>())
    {
        sf::Event::MouseMoved mapped = *moved;
        mapped.position = mapToViewInt(window, moved->position);
        return sf::Event(mapped);
    }
    if (const auto* pressed = event.getIf<sf::Event::MouseButtonPressed>())
    {
        sf::Event::MouseButtonPressed mapped = *pressed;
        mapped.position = mapToViewInt(window, pressed->position);
        return sf::Event(mapped);
    }
    if (const auto* released = event.getIf<sf::Event::MouseButtonReleased>())
    {
        sf::Event::MouseButtonReleased mapped = *released;
        mapped.position = mapToViewInt(window, released->position);
        return sf::Event(mapped);
    }
    if (const auto* scrolled = event.getIf<sf::Event::MouseWheelScrolled>())
    {
        sf::Event::MouseWheelScrolled mapped = *scrolled;
        mapped.position = mapToViewInt(window, scrolled->position);
        return sf::Event(mapped);
    }
    return event;
}

} // namespace

Application::Application(std::string dataDirectory)
    : controller_(std::make_unique<AppController>()), dataDirectory_(std::move(dataDirectory))
{
}

Application::~Application()
{
    shutdown();
}

bool Application::initialize()
{
    if (initialized_)
    {
        return true;
    }

    lastError_.clear();

    const auto executableDir = executableDirectory();
    if (executableDir.empty())
    {
        lastError_ = "Could not locate the MediCore executable directory.";
        return false;
    }
    const std::string dataDir = dataDirectory_.empty() ? resolveDataDirectory(executableDir).u8string() : dataDirectory_;

    if (!fontManager_.loadDefaultFonts() || !fontManager_.loadBrandLogo())
    {
        lastError_ = fontManager_.getLastError();
        return false;
    }

    const auto desktop = sf::VideoMode::getDesktopMode().size;
    const unsigned int width = desktop.x > DEFAULT_WIDTH + 32 ? DEFAULT_WIDTH : (desktop.x > 32 ? desktop.x - 32 : desktop.x);
    const unsigned int height = desktop.y > DEFAULT_HEIGHT + 88 ? DEFAULT_HEIGHT : (desktop.y > 88 ? desktop.y - 88 : desktop.y);
    // Smooth the edges of icons, rounded buttons and the route overlay.
    sf::ContextSettings settings;
    settings.antiAliasingLevel = 4;
    window_.create(
        sf::VideoMode({width, height}),
        sf::String(L"MediCore \u2014 Intelligent Healthcare Management & Emergency Dispatch System"),
        sf::Style::Default, sf::State::Windowed, settings
    );

    if (!window_.isOpen())
    {
        lastError_ = "Failed to create SFML RenderWindow.";
        return false;
    }

    window_.setPosition({static_cast<int>((desktop.x - width) / 2), static_cast<int>((desktop.y - height) / 2)});
    window_.setMinimumSize(sf::Vector2u{width < 900 ? width : 900, height < 520 ? height : 520});
#ifdef _WIN32
    ::ShowWindow(window_.getNativeHandle(), SW_MAXIMIZE);
#endif
    window_.setView(gui::layout::fitWindowView(window_.getSize()));

    window_.setFramerateLimit(gui::layout::FrameRateLimit);
    window_.requestFocus();

    sidebar_.setBrandLogo(&fontManager_.getBrandLogo());

    auto loaded = std::make_unique<AppController>(dataDir);
    PersistenceReport startupReport;
    if (!loaded->reloadState(startupReport))
    {
        lastError_ = loaded->getLastError();
        window_.close();
        return false;
    }
    controller_ = std::move(loaded);

    screens_[ScreenManager::toIndex(ScreenId::Dashboard)] = new DashboardScreen();
    screens_[ScreenManager::toIndex(ScreenId::Patients)] = new PatientScreen();
    screens_[ScreenManager::toIndex(ScreenId::Doctors)] = new DoctorScreen();
    screens_[ScreenManager::toIndex(ScreenId::Appointments)] = new AppointmentScreen();
    screens_[ScreenManager::toIndex(ScreenId::EmergencyDesk)] = new EmergencyScreen();
    screens_[ScreenManager::toIndex(ScreenId::DepartmentRouting)] = new RoutingScreen();
    screens_[ScreenManager::toIndex(ScreenId::DsaMonitor)] = new DsaMonitorScreen();
    screens_[ScreenManager::toIndex(ScreenId::Reports)] = new ReportsScreen();
    auto* dataScreen = new DataScreen();
    dataScreen->setReport(dataDir, startupReport, true);
    screens_[ScreenManager::toIndex(ScreenId::DataAndSettings)] = dataScreen;
    bindScreens();

    initialized_ = true;
    syncDashboardSummary();

    const int initialIdx = ScreenManager::toIndex(ScreenId::Dashboard);
    screens_[initialIdx]->onEnter();
    sidebar_.setActiveScreen(ScreenId::Dashboard);
    header_.setScreenInfo(
        screens_[initialIdx]->getTitle(),
        screens_[initialIdx]->getSubtitle(),
        ""
    );
    header_.setRefreshVisible(true);
    notification_.setBounds({{812.0f, 104.0f}, {504.0f, 54.0f}});

    return true;
}

void Application::bindScreens()
{
    auto& patients = controller_->patients();
    auto& graph = controller_->departments();
    auto& files = controller_->files();
    auto at = [this](ScreenId id) { return screens_[ScreenManager::toIndex(id)]; };
    auto* patientScreen = static_cast<PatientScreen*>(at(ScreenId::Patients));
    patientScreen->clearForm();
    patientScreen->bindBackend(&patients, &files);
    static_cast<DoctorScreen*>(at(ScreenId::Doctors))->bindBackend(controller_->doctors(), graph, files);
    auto* appointmentScreen = static_cast<AppointmentScreen*>(at(ScreenId::Appointments));
    appointmentScreen->clearForm();
    appointmentScreen->bindBackend(&controller_->appointments(), &patients, &files);
    static_cast<EmergencyScreen*>(at(ScreenId::EmergencyDesk))->bindBackend(controller_->emergencies(), graph, files);
    static_cast<RoutingScreen*>(at(ScreenId::DepartmentRouting))->bindBackend(graph);
    static_cast<DsaMonitorScreen*>(at(ScreenId::DsaMonitor))->bindBackend(*controller_);
    static_cast<ReportsScreen*>(at(ScreenId::Reports))->bindBackend(*controller_);
}

void Application::processDataAction(DataScreen& screen)
{
    const auto action = screen.consumeAction();
    if (!action) return;
    const std::string directory = controller_->files().getDataDirectory();
    PersistenceReport report;
    bool ok = false;
    if (*action == DataScreen::Action::Save)
    {
        ok = controller_->saveState(report);
    }
    else
    {
        auto replacement = std::make_unique<AppController>(directory);
        ok = *action == DataScreen::Action::Reload ? replacement->reloadState(report) : replacement->resetDemoData(report);
        if (ok)
        {
            replacement->screens().navigateTo(controller_->screens().getCurrentScreen());
            controller_.swap(replacement);
            bindScreens();
            syncDashboardSummary();
        }
    }
    screen.setReport(directory, report, ok);
}

bool Application::switchScreen(ScreenId target)
{
    if (!initialized_ || !ScreenManager::isValidScreen(target))
    {
        return false;
    }

    const ScreenId current = controller_->screens().getCurrentScreen();
    if (target == current)
    {
        return true;
    }

    const int oldIdx = ScreenManager::toIndex(current);
    const int newIdx = ScreenManager::toIndex(target);

    if (screens_[oldIdx] && screens_[oldIdx]->blocksNavigation())
    {
        notification_.show(gui::NotificationType::Info, "Save or close the open form before switching screens.");
        return false;
    }

    if (screens_[oldIdx])
    {
        screens_[oldIdx]->onExit();
    }

    controller_->screens().navigateTo(target);
    sidebar_.setActiveScreen(target);

    if (screens_[newIdx])
    {
        if (target == ScreenId::Dashboard)
        {
            syncDashboardSummary();
        }
        screens_[newIdx]->onEnter();
        const bool isDashboard = (target == ScreenId::Dashboard);
        header_.setScreenInfo(
            screens_[newIdx]->getTitle(),
            screens_[newIdx]->getSubtitle(),
            isDashboard ? "" : screens_[newIdx]->getModuleBadge()
        );
        header_.setRefreshVisible(isDashboard);
    }

    return true;
}

void Application::syncDashboardSummary()
{
    IScreen* dashBase = screens_[ScreenManager::toIndex(ScreenId::Dashboard)];
    DashboardScreen* dash = dynamic_cast<DashboardScreen*>(dashBase);
    if (dash == nullptr)
    {
        return;
    }

    DashboardSummaryState state = dash->getSummaryState();
    state.totalPatients = controller_->patients().getPatientCount();
    state.patientModuleConnected = true;
    state.waitingAppointments = controller_->appointments().getQueuedCount();
    state.servedAppointments = controller_->appointments().countHistory(AppointmentStatus::Served);
    state.cancelledAppointments = controller_->appointments().countHistory(AppointmentStatus::Cancelled);
    state.appointmentModuleConnected = true;
    state.registeredDoctors = controller_->doctors().getDoctorCount();
    // Read doctor assignments for the dashboard chart.
    int staffing[DepartmentGraph::MAX_DEPARTMENTS] = {};
    if (state.registeredDoctors > 0)
    {
        auto records = make_unique<DoctorRecord[]>(state.registeredDoctors);
        const int count = controller_->doctors().listDoctors(records.get(), state.registeredDoctors);
        for (int i = 0; i < count; ++i)
            if (controller_->departments().isValidDepartment(records[i].departmentID))
                ++staffing[records[i].departmentID];
    }
    int otherCount = 0;
    for (int count : staffing) otherCount += count;
    for (int group = 0; group < DashboardSummaryState::StaffingGroups - 1; ++group)
    {
        int highest = 0;
        for (int id = 1; id < DepartmentGraph::MAX_DEPARTMENTS; ++id)
            if (staffing[id] > staffing[highest]) highest = id;
        Department department;
        state.staffingLabels[group].clear();
        state.staffingCounts[group] = staffing[highest];
        if (staffing[highest] > 0 && controller_->departments().getDepartment(highest, department))
            state.staffingLabels[group] = department.name;
        otherCount -= staffing[highest];
        staffing[highest] = 0;
    }
    state.staffingLabels[DashboardSummaryState::StaffingGroups - 1] = "Other departments";
    state.staffingCounts[DashboardSummaryState::StaffingGroups - 1] = otherCount;
    state.doctorModuleConnected = true;
    state.pendingEmergencies = controller_->emergencies().getActiveCaseCount();
    state.emergencyModuleConnected = true;
    state.storageModuleConnected = true;
    dash->setSummaryState(state);
}

int Application::run()
{
    if (!initialized_ && !initialize())
    {
        return 1;
    }

    sf::Clock frameClock;
    while (window_.isOpen())
    {
        const float deltaSeconds = frameClock.restart().asSeconds();
        processEvents();
        update(deltaSeconds);
        render();
    }

    return 0;
}

void Application::processEvents()
{
    while (const std::optional event = window_.pollEvent())
    {
        if (event->is<sf::Event::Closed>())
        {
            window_.close();
            return;
        }

        if (const auto* resized = event->getIf<sf::Event::Resized>())
        {
            if (resized->size.x && resized->size.y) window_.setView(gui::layout::fitWindowView(resized->size));
            continue;
        }
        const sf::Event mappedEvent = normalizeEvent(window_, *event);

        // Modal confirmation dialog intercepts events while open
        if (confirmDialog_.isOpen())
        {
            const gui::DialogResult result = confirmDialog_.handleEvent(mappedEvent);
            if (pendingPatientDeleteConfirm_ && result != gui::DialogResult::None)
            {
                pendingPatientDeleteConfirm_ = false;
                PatientScreen* ps = dynamic_cast<PatientScreen*>(
                    screens_[ScreenManager::toIndex(ScreenId::Patients)]
                );
                if (ps != nullptr)
                {
                    if (result == gui::DialogResult::Confirmed)
                    {
                        ps->confirmPendingDelete();
                        syncDashboardSummary();
                    }
                    else
                    {
                        ps->cancelPendingDelete();
                    }
                }
            }
            continue;
        }

        if (notification_.handleEvent(mappedEvent))
        {
            continue;
        }

        if (const auto* key = mappedEvent.getIf<sf::Event::KeyPressed>())
        {
            if (key->code == sf::Keyboard::Key::Escape && notification_.isVisible())
            {
                notification_.dismiss();
                continue;
            }
        }

        if (header_.handleEvent(mappedEvent))
        {
            syncDashboardSummary();
            notification_.show(
                gui::NotificationType::Info,
                "Refreshed dashboard counts."
            );
            continue;
        }

        if (const std::optional<ScreenId> selected = sidebar_.handleEvent(mappedEvent))
        {
            switchScreen(*selected);
            continue;
        }

        const int activeIdx = ScreenManager::toIndex(controller_->screens().getCurrentScreen());
        if (screens_[activeIdx])
        {
            screens_[activeIdx]->handleEvent(mappedEvent);

            if (activeIdx == ScreenManager::toIndex(ScreenId::Patients))
            {
                PatientScreen* ps = dynamic_cast<PatientScreen*>(screens_[activeIdx]);
                if (ps != nullptr)
                {
                    if (const std::optional<int> delId = ps->consumePendingDeletePrompt())
                    {
                        if (controller_->patientHasPendingWork(*delId))
                        {
                            ps->cancelPendingDelete();
                            notification_.show(gui::NotificationType::Warning,
                                               "This patient has a waiting appointment or pending simulated case.");
                            continue;
                        }
                        pendingPatientDeleteConfirm_ = true;
                        confirmDialog_.open(
                            "Delete Patient?",
                            "Are you sure you want to delete patient ID " + std::to_string(*delId) + "?",
                            "Delete",
                            "Cancel",
                            true
                        );
                    }
                }
            }

            if (activeIdx == ScreenManager::toIndex(ScreenId::Appointments))
            {
                AppointmentScreen* as = dynamic_cast<AppointmentScreen*>(screens_[activeIdx]);
                if (as != nullptr && as->consumeStateChanged())
                {
                    syncDashboardSummary();
                }
            }

            if (activeIdx == ScreenManager::toIndex(ScreenId::EmergencyDesk))
            {
                auto* emergency = static_cast<EmergencyScreen*>(screens_[activeIdx]);
                if (const auto historyRoute = emergency->consumeHistoryRoute())
                {
                    switchScreen(ScreenId::DepartmentRouting);
                    auto* routing = static_cast<RoutingScreen*>(screens_[ScreenManager::toIndex(ScreenId::DepartmentRouting)]);
                    routing->showRecordedRoute(historyRoute->departments, historyRoute->length);
                }
                else if (const auto destination = emergency->consumeRouteDestination())
                {
                    switchScreen(ScreenId::DepartmentRouting);
                    auto* routing = static_cast<RoutingScreen*>(screens_[ScreenManager::toIndex(ScreenId::DepartmentRouting)]);
                    routing->findRoute(AppController::DEFAULT_EMERGENCY_START_DEPT_ID, *destination);
                }
            }
            if (activeIdx == ScreenManager::toIndex(ScreenId::DataAndSettings))
            {
                processDataAction(*static_cast<DataScreen*>(screens_[activeIdx]));
            }

            if (const std::optional<ScreenId> requested = screens_[activeIdx]->consumeRequestedNavigation())
            {
                switchScreen(*requested);
            }
        }
    }
}

void Application::update(float deltaSeconds)
{
    notification_.update(deltaSeconds);

    const int activeIdx = ScreenManager::toIndex(controller_->screens().getCurrentScreen());
    if (screens_[activeIdx])
    {
        screens_[activeIdx]->update(deltaSeconds);
    }
}

void Application::render()
{
    window_.clear(gui::theme::MainBackground);
    gui::draw_utils::drawGlassBackdrop(window_);
    const auto* dashboard = static_cast<const DashboardScreen*>(screens_[ScreenManager::toIndex(ScreenId::Dashboard)]);
    if (dashboard) dashboard->renderBackdrop(window_);
    const gui::draw_utils::ScopedHeadingFont typography(fontManager_.getHeading());

    const sf::Font& regular = fontManager_.getRegular();
    const sf::Font& bold = fontManager_.getBold();

    sidebar_.render(window_, regular, bold);
    header_.render(window_, regular, bold);

    const int activeIdx = ScreenManager::toIndex(controller_->screens().getCurrentScreen());
    if (screens_[activeIdx])
    {
        screens_[activeIdx]->render(window_, regular, bold);
    }

    notification_.render(window_, regular);
    confirmDialog_.render(window_, regular);

    window_.display();
}

void Application::shutdown()
{
    if (initialized_)
    {
        const int activeIdx = ScreenManager::toIndex(controller_->screens().getCurrentScreen());
        if (screens_[activeIdx])
        {
            screens_[activeIdx]->onExit();
        }
    }

    for (int i = 0; i < SCREEN_COUNT; ++i)
    {
        delete screens_[i];
        screens_[i] = nullptr;
    }

    if (window_.isOpen())
    {
        window_.close();
    }

    initialized_ = false;
}

const std::string& Application::getLastError() const
{
    return lastError_;
}

const PatientManager& Application::getPatientManager() const
{
    return controller_->patients();
}

const AppointmentManager& Application::getAppointmentManager() const
{
    return controller_->appointments();
}

bool Application::isAppointmentScreenConnected() const
{
    const IScreen* base = screens_[ScreenManager::toIndex(ScreenId::Appointments)];
    const AppointmentScreen* appt = dynamic_cast<const AppointmentScreen*>(base);
    return appt != nullptr && appt->isBackendConnected();
}

} // namespace medicore
