#pragma once

#include "gui/IScreen.hpp"
#include "gui/components/Button.hpp"
#include "gui/components/ConfirmDialog.hpp"
#include "gui/components/StatusBadge.hpp"
#include "gui/components/Table.hpp"
#include "gui/components/TextInput.hpp"
#include "managers/PatientManager.hpp"
#include "models/PatientRecord.hpp"
#include "persistence/FileManager.hpp"

#include <optional>
#include <string>

namespace medicore
{

/**
 * @brief Patient management screen backed in future phases by PatientManager -> AVLTree
 *        (Member A ownership).
 *
 * GUI Phase 3 Scope:
 * - Implements the complete visual layout (Left: Patient Details form, Right: Registered
 *   Patients directory), UI-layer validation, Tab focus cycling, and working Clear Form.
 * - Backend-dependent actions (Add, Search, Update, Delete, Directory Search) remain
 *   disabled until PatientManager and AVLTree are connected.
 * - Notes uses single-line TextInput (multiline wrapping deferred).
 */
class PatientScreen : public IScreen
{
public:
    static constexpr int FORM_FIELD_COUNT = 5;
    static constexpr int TOTAL_INPUT_COUNT = 6; // 5 form inputs + 1 directory search input

    PatientScreen();
    ~PatientScreen() override;

    void onEnter() override;
    void onExit() override;
    bool blocksNavigation() const override { return editorOpen_; }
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

    // UI-layer interaction & future PatientManager integration contracts
    void clearForm();
    bool validateForm(std::string& outSummaryError);
    bool validateDirectorySearch(std::string& outError);
    void bindBackend(PatientManager* patientManager, FileManager* fileManager = nullptr);
    void refreshDirectoryFromManager();

    void requestDeleteConfirmation(gui::ConfirmDialog& dialog) const;
    std::optional<int> consumePendingDeletePrompt();
    bool confirmPendingDelete();
    void cancelPendingDelete();

    void setBackendConnected(bool connected);
    bool isBackendConnected() const;
    void setPatientsView(const PatientRecord* records, int count);
    void setOperationFeedback(gui::BadgeState state,
                              const std::string& badgeLabel,
                              const std::string& message);

    // Read-only accessors for testing & future controller integration
    const gui::TextInput& getField(int index) const;
    const gui::TextInput& getSearchInput() const;
    const gui::Button& getAddButton() const;
    const gui::Button& getFormSearchButton() const;
    const gui::Button& getUpdateButton() const;
    const gui::Button& getDeleteButton() const;
    const gui::Button& getClearButton() const;
    const gui::Button& getDirectorySearchButton() const;
    const gui::Button& getNewPatientButton() const { return newPatient_; }
    const gui::Button& getEditPatientButton() const { return editPatient_; }
    const std::string& getFeedbackMessage() const;

private:
    class DirectoryTableDataSource : public gui::ITableDataSource
    {
    public:
        void setView(const PatientRecord* records, int count);
        int getRowCount() const override;
        std::string getCellText(int rowIndex, int columnIndex) const override;

    private:
        const PatientRecord* records_ = nullptr; ///< Non-owning view pointer
        int count_ = 0;
    };

    gui::TextInput formInputs_[FORM_FIELD_COUNT];
    gui::TextInput searchInput_;
    gui::Button addButton_;
    gui::Button formSearchButton_;
    gui::Button updateButton_;
    gui::Button deleteButton_;
    gui::Button clearButton_;
    gui::Button directorySearchButton_;
    gui::Button newPatient_;
    gui::Button editPatient_;
    gui::Button closeEditor_;
    bool editorOpen_ = false;
    bool editingPatient_ = false;
    gui::Table directoryTable_;
    DirectoryTableDataSource tableDataSource_;

    PatientManager* patientManager_ = nullptr; ///< Non-owning pointer owned by Application
    FileManager* fileManager_ = nullptr;       ///< Non-owning pointer owned by Application
    PatientRecord* cachedRows_ = nullptr;
    int cachedCapacity_ = 0;
    int cachedCount_ = 0;
    int pendingDeletePatientId_ = 0;
    bool pendingDeletePromptRequested_ = false;

    bool backendConnected_ = false;
    gui::BadgeState feedbackBadgeState_ = gui::BadgeState::Disabled;
    std::string feedbackBadgeLabel_ = "Not Connected";
    std::string feedbackMessage_ =
        "PatientManager not connected. UI validation and Clear Form are active.";

    void initializeLayout();
    void renderDirectory(sf::RenderTarget& target, const sf::Font& regular, const sf::Font& bold) const;
    void updateButtonStates();
    void clearAllFocus();
    void advanceFocus(bool reverse);
    int getFocusedInputIndex() const;
    gui::TextInput* inputAt(int index);
    bool validateSingleField(int fieldIndex, std::string& outError);
    void populateFormFromRecord(const PatientRecord& rec);
    void clearFormFieldsOnly();
    void selectPatientRowById(int patientID);

    void handleAddPatient();
    void handleSearchById(bool fromDirectorySearch);
    void handleUpdatePatient();
    void handleDeleteRequest();
    bool persistPatients(std::string& outPersistSummary);

    static std::string trimCopy(const std::string& text);
    static bool parsePositiveInt(const std::string& raw, int& outValue, std::string& outError);
    static bool parseAge(const std::string& raw, int& outAge, std::string& outError);
};

} // namespace medicore
