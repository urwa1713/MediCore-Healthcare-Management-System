#pragma once

#include "gui/IScreen.hpp"
#include "gui/components/Button.hpp"
#include "gui/components/ConfirmDialog.hpp"
#include "gui/components/Table.hpp"
#include "gui/components/TextInput.hpp"
#include "managers/DoctorManager.hpp"

#include <memory>

namespace medicore
{

/**
 * @brief Doctor directory screen shell backed by HashTable (Member A GUI ownership).
 */
class FileManager;

class DoctorScreen : public IScreen, private gui::ITableDataSource
{
public:
    DoctorScreen();
    ~DoctorScreen() override;
    void bindBackend(DoctorManager& doctors, const DepartmentGraph& graph, FileManager& files);

    void onEnter() override;
    void onExit() override;
    bool blocksNavigation() const override { return editorOpen_ || confirm_.isOpen(); }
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
    enum Field { DoctorId, Name, Specialty, DepartmentId, FieldCount };
    enum Action { Add, Search, Update, Delete, Clear, AllDoctors, ViewBucket, ActionCount };

    DoctorManager* doctors_ = nullptr;
    const DepartmentGraph* graph_ = nullptr;
    FileManager* files_ = nullptr;
    gui::TextInput fields_[FieldCount];
    gui::TextInput bucketInput_;
    gui::TextInput doctorLookup_;
    gui::TextInput specialtyInput_;
    gui::Button buttons_[ActionCount];
    gui::Button addDoctor_;
    gui::Button editDoctor_;
    gui::Button closeEditor_;
    gui::Button filterSpecialty_;
    bool editorOpen_ = false;
    bool editingDoctor_ = false;
    std::string specialtyFilter_;
    gui::Table directory_;
    gui::ConfirmDialog confirm_;
    std::unique_ptr<DoctorRecord[]> rows_;
    int rowCount_ = 0;
    int shownBucket_ = -1;
    int pendingDeleteId_ = -1;
    int selectedDoctorId_ = -1;
    int bucketSizes_[HashTable::MAX_BUCKET_COUNT] = {};
    std::string feedback_;
    bool feedbackIsError_ = false;

    int getRowCount() const override;
    std::string getCellText(int row, int column) const override;
    void refreshDirectory();
    void showRecord(const DoctorRecord& doctor);
    void clearForm();
    void runAction(Action action);
    void removeDoctor();
    void setFeedback(const std::string& message, bool isError = false);
};

} // namespace medicore
