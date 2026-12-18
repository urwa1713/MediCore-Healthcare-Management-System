#pragma once

#include "gui/IScreen.hpp"
#include "gui/components/Button.hpp"
#include "gui/components/StatusBadge.hpp"
#include "gui/components/Table.hpp"
#include "gui/components/TextInput.hpp"
#include "managers/AppointmentManager.hpp"
#include "managers/PatientManager.hpp"
#include "models/Appointment.hpp"
#include "persistence/FileManager.hpp"

#include <string>

namespace medicore
{

/**
 * @brief Routine appointment FIFO queue screen backed by AppointmentManager -> CircularQueue
 *        and FileManager appointments.csv persistence (Member B ownership).
 */
class AppointmentScreen : public IScreen
{
public:
    static constexpr int FORM_FIELD_COUNT = 2; // Appointment ID, Patient ID

    AppointmentScreen();
    ~AppointmentScreen() override;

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

    const char* getTitle() const override;
    const char* getSubtitle() const override;
    const char* getModuleBadge() const override;

    void bindBackend(AppointmentManager* appointmentManager,
                     const PatientManager* patientManager,
                     FileManager* fileManager = nullptr);
    void refreshQueueView();
    void clearForm();
    bool consumeStateChanged();

    void setOperationFeedback(gui::BadgeState state,
                              const std::string& badgeLabel,
                              const std::string& message);

    // Read-only accessors for unit & GUI integration testing
    bool isBackendConnected() const;
    const gui::TextInput& getAppointmentIdInput() const;
    const gui::TextInput& getPatientIdInput() const;
    const gui::Button& getCheckInButton() const;
    const gui::Button& getPreviewNextButton() const;
    const gui::Button& getServeNextButton() const;
    const gui::Button& getCancelButton() const;
    const gui::Button& getClearButton() const;
    const gui::Table& getQueueTable() const;
    const std::string& getPreviewMessage() const;
    const std::string& getFeedbackMessage() const;
    int getDisplayedQueueCount() const;

private:
    class WaitingTableDataSource : public gui::ITableDataSource
    {
    public:
        void setView(const Appointment* appointments,
                     int count,
                     const PatientManager* patientManager);
        int getRowCount() const override;
        std::string getCellText(int rowIndex, int columnIndex) const override;

    private:
        const Appointment* appointments_ = nullptr;   ///< Non-owning snapshot view
        int count_ = 0;
        const PatientManager* patientManager_ = nullptr; ///< Non-owning patient directory
    };

    gui::TextInput formInputs_[FORM_FIELD_COUNT];
    gui::Button checkInButton_;
    gui::Button previewNextButton_;
    gui::Button serveNextButton_;
    gui::Button cancelButton_;
    gui::Button clearButton_;
    gui::Table queueTable_;
    WaitingTableDataSource tableDataSource_;

    AppointmentManager* appointmentManager_ = nullptr; ///< Non-owning pointer owned by Application
    const PatientManager* patientManager_ = nullptr; ///< Non-owning pointer owned by Application
    FileManager* fileManager_ = nullptr;             ///< Non-owning pointer owned by Application

    Appointment* cachedQueue_ = nullptr;
    int cachedCapacity_ = 0;
    int cachedCount_ = 0;
    bool backendConnected_ = false;
    bool stateChanged_ = false;

    std::string previewMessage_ = "No appointments waiting.";
    gui::BadgeState feedbackBadgeState_ = gui::BadgeState::Disabled;
    std::string feedbackBadgeLabel_ = "Not Connected";
    std::string feedbackMessage_ =
        "AppointmentManager not connected. Connect backend to manage queue.";

    void initializeLayout();
    void updateButtonStates();
    void clearAllFocus();
    void advanceFocus(bool reverse);
    int getFocusedInputIndex() const;
    gui::TextInput* inputAt(int index);

    void handleCheckIn();
    void handlePreviewNext();
    void handleServeNext();
    void handleCancelAppointment();
    bool persistAppointments(AppointmentManager::Snapshot& before);
    std::string resolvePatientDisplay(int patientID) const;

    static std::string trimCopy(const std::string& text);
    static bool parsePositiveInt(const std::string& raw,
                                 const std::string& fieldLabel,
                                 int& outValue,
                                 std::string& outError);
};

} // namespace medicore
