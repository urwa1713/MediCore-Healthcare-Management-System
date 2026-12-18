#pragma once

#include "controllers/AppController.hpp"
#include "gui/IScreen.hpp"
#include "gui/components/ConfirmDialog.hpp"
#include "gui/components/Header.hpp"
#include "gui/components/Notification.hpp"
#include "gui/components/Sidebar.hpp"
#include "gui/resources/FontManager.hpp"
#include "gui/theme/UIConstants.hpp"
#include <SFML/Graphics.hpp>
#include <memory>
#include <string>

namespace medicore
{

class DataScreen;

/**
 * @brief SFML 3.1.0 GUI shell owning the main sf::RenderWindow, FontManager,
 *        ScreenManager, Sidebar, Header, Notification, ConfirmDialog, and the
 *        nine navigable screens.
 *
 * The resizable window keeps a 1344 x 768 logical layout.
 */
class Application
{
public:
    static constexpr unsigned int DEFAULT_WIDTH = gui::layout::WindowWidth;
    static constexpr unsigned int DEFAULT_HEIGHT = gui::layout::WindowHeight;
    static constexpr int SCREEN_COUNT = ScreenManager::SCREEN_COUNT;

    explicit Application(std::string dataDirectory = {});
    ~Application();

    Application(const Application&) = delete;
    Application& operator=(const Application&) = delete;

    bool initialize();
    int run();
    void shutdown();

    bool switchScreen(ScreenId target);
    const std::string& getLastError() const;
    const PatientManager& getPatientManager() const;
    const AppointmentManager& getAppointmentManager() const;
    bool isAppointmentScreenConnected() const;

private:
    sf::RenderWindow window_;
    gui::FontManager fontManager_;
    std::unique_ptr<AppController> controller_;
    gui::Sidebar sidebar_;
    gui::Header header_;
    gui::Notification notification_;
    gui::ConfirmDialog confirmDialog_;
    IScreen* screens_[SCREEN_COUNT] = {};
    bool pendingPatientDeleteConfirm_ = false;
    bool initialized_ = false;
    std::string lastError_;
    std::string dataDirectory_;

    void processEvents();
    void update(float deltaSeconds);
    void render();
    void syncDashboardSummary();
    void bindScreens();
    void processDataAction(DataScreen& screen);
};

} // namespace medicore
