#include "gui/DoctorScreen.hpp"

#include "gui/components/Card.hpp"
#include "gui/components/DrawUtils.hpp"
#include "gui/components/IconRenderer.hpp"
#include "gui/components/Label.hpp"
#include "gui/theme/Theme.hpp"
#include "gui/theme/UIConstants.hpp"
#include "persistence/FileManager.hpp"

#include <charconv>

using namespace std;

namespace medicore
{
namespace
{

constexpr float directoryWidth = 650.0f;
constexpr float panelGap = gui::layout::CardSpacing;
// The button rows follow the final input when the field gap changes.
constexpr float fieldStep = 36.0f + gui::layout::FieldLabelSpace + gui::layout::FieldGap;
constexpr float actionTop = 109.0f + 3 * fieldStep + 36.0f + 16.0f;
constexpr float mainHeight = actionTop + 110.0f;

sf::FloatRect doctorEditorBounds()
{
    const auto c = gui::layout::getContentAreaRect();
    return {{c.position.x + (c.size.x - 480) / 2, c.position.y + 34}, {480, 518}};
}

bool readId(const string& text, int& value)
{
    const char* end = text.data() + text.size();
    const auto result = std::from_chars(text.data(), end, value);
    return result.ec == std::errc{} && result.ptr == end && value >= 0;
}

} // namespace

DoctorScreen::DoctorScreen()
{
    const auto content = gui::layout::getContentAreaRect();
    const float x = content.position.x;
    const float y = content.position.y;
    const auto box = doctorEditorBounds();
    const float formX = box.position.x + 24.0f;
    const float formWidth = box.size.x - 48.0f;
    const char* fieldLabels[] = {"Doctor ID", "Full name", "Specialty", "Department ID"};
    for (int i = 0; i < FieldCount; ++i)
    {
        fields_[i].setBounds({{formX, box.position.y + 109.0f + i * fieldStep}, {formWidth, 36.0f}});
        fields_[i].setLabel(fieldLabels[i]);
        fields_[i].setMaxLength(128);
    }
    fields_[DoctorId].setNumericOnly(true);
    fields_[DoctorId].setMaxLength(10);
    fields_[DepartmentId].setNumericOnly(true);
    fields_[DepartmentId].setMaxLength(2);
    fields_[DepartmentId].setPlaceholder("See IDs in Department Routing");

    const char* buttonLabels[] = {"Add Doctor", "Search ID", "Update", "Delete", "Clear", "All Doctors", "View Bucket"};
    for (int i = 0; i < ActionCount; ++i) buttons_[i].setLabel(buttonLabels[i]);
    const float half = (formWidth - 10.0f) / 2.0f;
    buttons_[Add].setBounds({{formX, box.position.y + actionTop}, {half, 39.0f}});
    buttons_[Update].setBounds(buttons_[Add].getBounds());
    buttons_[Search].setBounds({{x + 195, y + 96}, {103, 37}});
    buttons_[Delete].setBounds({{x + 832, y + 395}, {184, 39}});
    buttons_[Clear].setBounds({{formX + half + 10.0f, box.position.y + actionTop}, {half, 39.0f}});
    addDoctor_ = gui::Button({{x + directoryWidth + panelGap + 24, y + 95}, {176, 40}}, "+ Add Doctor");
    editDoctor_ = gui::Button({{x + 690, y + 395}, {130, 39}}, "Edit Doctor");
    closeEditor_ = gui::Button({box.position + sf::Vector2f{348, 20}, {108, 38}}, "Close", gui::ButtonVariant::Outline);
    doctorLookup_ = gui::TextInput({{x + 24, y + 96}, {159, 37}}, "Doctor ID", "Search by ID");
    doctorLookup_.setNumericOnly(true);
    doctorLookup_.setMaxLength(10);
    specialtyInput_ = gui::TextInput({{x + 314, y + 96}, {188, 37}}, "Specialty", "Exact specialty");
    specialtyInput_.setMaxLength(128);
    filterSpecialty_ = gui::Button({{x + 514, y + 96}, {112, 37}}, "Filter", gui::ButtonVariant::Outline);
    buttons_[Search].setVariant(gui::ButtonVariant::Outline);
    buttons_[Delete].setVariant(gui::ButtonVariant::Danger);
    buttons_[Clear].setVariant(gui::ButtonVariant::Outline);
    buttons_[Update].setVariant(gui::ButtonVariant::SoftAction);
    bucketInput_.setBounds({{x + 24, y + 171}, {159, 37}});
    bucketInput_.setLabel("Bucket number");
    bucketInput_.setNumericOnly(true);
    bucketInput_.setMaxLength(4);
    bucketInput_.setPlaceholder("0 to 9");
    buttons_[ViewBucket].setBounds({{x + 195, y + 171}, {125, 37}});
    buttons_[AllDoctors].setBounds({{x + 332, y + 171}, {132, 37}});
    buttons_[AllDoctors].setVariant(gui::ButtonVariant::Outline);

    directory_.setBounds({{x + 24, y + 242}, {directoryWidth - 48, mainHeight - 260}});
    directory_.setEmptyMessage("No doctors in this view.");
    directory_.addColumn("ID", 0.14f);
    directory_.addColumn("Name", 0.29f);
    directory_.addColumn("Specialty", 0.26f);
    directory_.addColumn("Department", 0.31f);
    directory_.setDataSource(this);
}

DoctorScreen::~DoctorScreen() = default;

void DoctorScreen::bindBackend(DoctorManager& doctors, const DepartmentGraph& graph, FileManager& files)
{
    doctors_ = &doctors;
    graph_ = &graph;
    files_ = &files;
    for (auto& field : fields_) field.clear();
    bucketInput_.clear();
    doctorLookup_.clear();
    specialtyInput_.clear();
    specialtyFilter_.clear();
    editorOpen_ = false;
    shownBucket_ = selectedDoctorId_ = -1;
    feedback_.clear();
    refreshDirectory();
    bucketInput_.setPlaceholder("0 to " + to_string(doctors.getBucketCount() - 1));
}

void DoctorScreen::onEnter()
{
    refreshDirectory();
}

void DoctorScreen::onExit()
{
    for (auto& field : fields_) field.setFocused(false);
    bucketInput_.setFocused(false);
    doctorLookup_.setFocused(false);
    specialtyInput_.setFocused(false);
    editorOpen_ = false;
    confirm_.close();
    pendingDeleteId_ = -1;
}

void DoctorScreen::handleEvent(const sf::Event& event)
{
    if (!doctors_) return;
    if (confirm_.isOpen())
    {
        const auto result = confirm_.handleEvent(event);
        if (result == gui::DialogResult::Confirmed) removeDoctor();
        if (result == gui::DialogResult::Cancelled) pendingDeleteId_ = -1;
        return;
    }

    if (editorOpen_)
    {
        const auto* key = event.getIf<sf::Event::KeyPressed>();
        if (closeEditor_.handleEvent(event) || (key && key->code == sf::Keyboard::Key::Escape))
        {
            DoctorRecord selected;
            if (doctors_->findDoctor(selectedDoctorId_, selected)) showRecord(selected);
            editorOpen_ = false;
            return;
        }
        for (int i = editingDoctor_ ? 1 : 0; i < FieldCount; ++i) fields_[i].handleEvent(event);
        const Action action = editingDoctor_ ? Update : Add;
        if (buttons_[action].handleEvent(event)) runAction(action);
        if (!editingDoctor_ && buttons_[Clear].handleEvent(event)) runAction(Clear);
        return;
    }
    DoctorRecord selected;
    const bool hasDoctor = doctors_->findDoctor(selectedDoctorId_, selected);
    const bool adding = addDoctor_.handleEvent(event);
    const bool editing = hasDoctor && editDoctor_.handleEvent(event);
    if (adding || editing)
    {
        if (adding) clearForm();
        else showRecord(selected);
        editingDoctor_ = editing;
        editorOpen_ = true;
        feedback_.clear();
        return;
    }
    doctorLookup_.handleEvent(event);
    specialtyInput_.handleEvent(event);
    bucketInput_.handleEvent(event);
    if (filterSpecialty_.handleEvent(event))
    {
        specialtyFilter_ = specialtyInput_.getText();
        shownBucket_ = -1;
        refreshDirectory();
        return;
    }
    if (buttons_[Search].handleEvent(event))
    {
        fields_[DoctorId].setText(doctorLookup_.getText());
        runAction(Search);
        return;
    }
    if (hasDoctor && buttons_[Delete].handleEvent(event)) { showRecord(selected); runAction(Delete); return; }
    if (buttons_[AllDoctors].handleEvent(event)) { runAction(AllDoctors); return; }
    if (buttons_[ViewBucket].handleEvent(event)) { runAction(ViewBucket); return; }
    if (directory_.handleEvent(event))
    {
        const int row = directory_.getSelectedRow();
        if (row >= 0 && row < rowCount_) showRecord(rows_[row]);
    }
}

void DoctorScreen::update(float delta)
{
    for (auto& field : fields_) field.update(delta);
    bucketInput_.update(delta);
    doctorLookup_.update(delta);
    specialtyInput_.update(delta);
}

void DoctorScreen::refreshDirectory()
{
    if (!doctors_) return;
    const int count = doctors_->getDoctorCount();
    rows_.reset(count > 0 ? new DoctorRecord[count] : nullptr);
    const int total = doctors_->listDoctors(rows_.get(), count);
    for (int& size : bucketSizes_) size = 0;
    for (int i = 0; i < total; ++i) ++bucketSizes_[rows_[i].doctorID % doctors_->getBucketCount()];
    rowCount_ = shownBucket_ < 0 ? total : doctors_->getBucketEntries(shownBucket_, rows_.get(), count);
    if (!specialtyFilter_.empty())
    {
        int matches = 0;
        for (int i = 0; i < rowCount_; ++i)
            if (rows_[i].specialty == specialtyFilter_) rows_[matches++] = rows_[i];
        rowCount_ = matches;
    }
    directory_.resetScroll();
    directory_.setSelectedRow(-1);
}

void DoctorScreen::showRecord(const DoctorRecord& record)
{
    fields_[DoctorId].setText(to_string(record.doctorID));
    fields_[Name].setText(record.name);
    fields_[Specialty].setText(record.specialty);
    fields_[DepartmentId].setText(to_string(record.departmentID));
    selectedDoctorId_ = record.doctorID;
}

void DoctorScreen::runAction(Action action)
{
    if (action == Clear)
    {
        clearForm();
        setFeedback("Doctor form cleared.");
        return;
    }
    if (action == AllDoctors)
    {
        specialtyFilter_.clear();
        specialtyInput_.clear();
        shownBucket_ = -1;
        refreshDirectory();
        setFeedback("Showing all doctors.");
        return;
    }
    if (action == ViewBucket)
    {
        int index = 0;
        if (!readId(bucketInput_.getText(), index) || index >= doctors_->getBucketCount())
        {
            setFeedback("Enter a bucket number from 0 to " + to_string(doctors_->getBucketCount() - 1) + ".", true);
            return;
        }
        shownBucket_ = index;
        specialtyFilter_.clear();
        specialtyInput_.clear();
        refreshDirectory();
        setFeedback("Bucket " + to_string(index) + " contains " + to_string(rowCount_) + " doctor(s).");
        return;
    }

    int id = 0;
    if (!readId(fields_[DoctorId].getText(), id))
    {
        setFeedback("Enter a valid doctor ID (0 or higher).", true);
        return;
    }
    DoctorRecord previous;
    const bool exists = doctors_->findDoctor(id, previous);
    if (action == Search)
    {
        if (exists)
        {
            showRecord(previous);
            setFeedback("Found Doctor ID " + to_string(id) + ".");
        }
        else
        {
            selectedDoctorId_ = -1;
            fields_[Name].clear();
            fields_[Specialty].clear();
            fields_[DepartmentId].clear();
            setFeedback("Doctor ID was not found.", true);
        }
        return;
    }
    if (action == Delete)
    {
        if (!exists)
        {
            setFeedback("Doctor ID was not found.", true);
            return;
        }
        pendingDeleteId_ = id;
        confirm_.open("Delete Doctor?", "Remove Doctor ID " + to_string(id) + " from the directory?", "Delete");
        return;
    }
    if (action == Update && selectedDoctorId_ >= 0 && selectedDoctorId_ != id)
    {
        setFeedback("Search for the doctor first. Update keeps the original doctor ID.", true);
        return;
    }
    int department = 0;
    if (!readId(fields_[DepartmentId].getText(), department))
    {
        setFeedback("Enter a valid department ID.", true);
        return;
    }

    const DoctorRecord record{id, fields_[Name].getText(), fields_[Specialty].getText(), department};
    const bool changed = action == Add ? doctors_->addDoctor(record) : doctors_->updateDoctor(record);
    if (!changed)
    {
        setFeedback(doctors_->getLastError(), true);
        return;
    }
    PersistenceReport report;
    if (!files_->saveDoctors(*doctors_, report))
    {
        if (action == Add) doctors_->removeDoctor(id);
        else doctors_->updateDoctor(previous);
        setFeedback(report.summaryMessage + " Change reverted.", true);
        return;
    }
    showRecord(record);
    editorOpen_ = false;
    refreshDirectory();
    const string bucket = to_string(id % doctors_->getBucketCount());
    setFeedback(action == Add ? "Doctor added and saved in bucket " + bucket + "." : "Doctor updated and saved.");
}

void DoctorScreen::removeDoctor()
{
    const int id = pendingDeleteId_;
    pendingDeleteId_ = -1;
    DoctorRecord previous;
    if (!doctors_->findDoctor(id, previous) || !doctors_->removeDoctor(id)) return;
    PersistenceReport report;
    if (!files_->saveDoctors(*doctors_, report))
    {
        doctors_->addDoctor(previous);
        refreshDirectory();
        setFeedback(report.summaryMessage + " Deletion reverted.", true);
        return;
    }
    clearForm();
    refreshDirectory();
    setFeedback("Doctor removed and directory saved.");
}

void DoctorScreen::clearForm()
{
    for (auto& field : fields_)
    {
        field.clear();
        field.setFocused(false);
    }
    selectedDoctorId_ = -1;
    directory_.setSelectedRow(-1);
}

void DoctorScreen::setFeedback(const string& message, bool isError)
{
    feedback_ = message;
    feedbackIsError_ = isError;
}

int DoctorScreen::getRowCount() const { return rowCount_; }

string DoctorScreen::getCellText(int row, int column) const
{
    const DoctorRecord& doctor = rows_[row];
    switch (column)
    {
    case 0: return to_string(doctor.doctorID);
    case 1: return doctor.name;
    case 2: return doctor.specialty;
    default:
        Department department;
        return graph_->getDepartment(doctor.departmentID, department)
            ? department.name : to_string(doctor.departmentID);
    }
}

void DoctorScreen::render(sf::RenderWindow& window, const sf::Font& regular, const sf::Font& bold) const
{
    renderToTarget(window, regular, bold);
}

void DoctorScreen::renderToTarget(sf::RenderTarget& window, const sf::Font& regular, const sf::Font& bold) const
{
    const auto content = gui::layout::getContentAreaRect();
    const auto p = content.position;
    gui::Card({p, {directoryWidth, mainHeight}}, "Doctor Directory", "Search by ID or select a record below.")
        .render(window, bold, regular);
    using namespace gui;
    const auto profile = p + sf::Vector2f{directoryWidth + panelGap, 0};
    const float profileWidth = content.size.x - directoryWidth - panelGap;
    Card({profile, {profileWidth, mainHeight}}, "Doctor Profile").render(window, bold, regular);
    if (!doctors_) return;
    addDoctor_.render(window, bold);
    doctorLookup_.render(window, regular);
    buttons_[Search].render(window, regular);
    specialtyInput_.render(window, regular);
    filterSpecialty_.render(window, regular);
    bucketInput_.render(window, regular);
    buttons_[ViewBucket].render(window, regular);
    buttons_[AllDoctors].render(window, regular);
    directory_.render(window, regular);
    const string stats = to_string(rowCount_) + " shown / " + to_string(doctors_->getDoctorCount()) + " total";
    Label(stats, 13, theme::SecondaryText, {p.x + 24, p.y + 214}).render(window, regular);

    DoctorRecord doctor;
    if (doctors_->findDoctor(selectedDoctorId_, doctor))
    {
        icons::drawDoctorProfile(window, profile + sf::Vector2f{24, 157}, 36, theme::SoftActionIcon);
        const string name = draw_utils::fitTextToWidth(bold, doctor.name, 19, profileWidth - 103);
        Label(name, 19, theme::WhiteText, profile + sf::Vector2f{72, 155}).render(window, bold);
        Label("Doctor #" + to_string(doctor.doctorID), 14, theme::SecondaryText,
              profile + sf::Vector2f{72, 185}).render(window, regular);
        Department department;
        const string details[] = {"Specialty  " + doctor.specialty,
            "Department  " + (graph_->getDepartment(doctor.departmentID, department)
                              ? department.name : to_string(doctor.departmentID))};
        for (int i = 0; i < 2; ++i)
            Label(draw_utils::fitTextToWidth(regular, details[i], 15, profileWidth - 48), 15, theme::PrimaryText,
                  profile + sf::Vector2f{24, 239.0f + 42 * i}).render(window, regular);
        editDoctor_.render(window, bold);
        buttons_[Delete].render(window, regular);
    }
    else Label("Select a doctor or search by ID.", 15, theme::SecondaryText,
               profile + sf::Vector2f{24, 165}).render(window, regular);

    const auto bottom = p + sf::Vector2f{0, mainHeight + panelGap};
    Card({bottom, {content.size.x, content.size.y - mainHeight - panelGap}}, "Hash Table · Separate Chaining")
        .render(window, bold, regular);
    int bucket = shownBucket_;
    if (bucket < 0)
    {
        bucket = 0;
        for (int i = 1; i < doctors_->getBucketCount(); ++i)
            if (bucketSizes_[i] > bucketSizes_[bucket]) bucket = i;
    }
    DoctorRecord chain[7];
    const int count = doctors_->getBucketEntries(bucket, chain, 7);
    Label("Bucket " + to_string(bucket), 15, theme::PrimaryText, bottom + sf::Vector2f{24, 69}).render(window, bold);
    if (count <= 0)
        Label("Empty", 14, theme::SecondaryText, bottom + sf::Vector2f{128, 69}).render(window, regular);
    for (int i = 0; i < count; ++i)
    {
        const auto pos = bottom + sf::Vector2f{132.0f + 107 * i, 62};
        draw_utils::drawSegment(window, pos + sf::Vector2f{-24, 16}, pos + sf::Vector2f{0, 16}, 2, theme::AccentRose);
        draw_utils::drawRoundedRect(window, {pos, {83, 32}}, 8, theme::TableRowSelected, 1, theme::Border);
        Label(to_string(chain[i].doctorID), 14, theme::WhiteText, pos + sf::Vector2f{41, 6}, TextAlign::Center)
            .render(window, bold);
    }
    if (bucketSizes_[bucket] > count)
        Label("+" + to_string(bucketSizes_[bucket] - count) + " more", 13, theme::SecondaryText,
              bottom + sf::Vector2f{883, 70}).render(window, regular);
    Label(draw_utils::fitTextToWidth(regular, feedback_, 13, content.size.x - 465), 13,
          feedbackIsError_ ? theme::ErrorText : theme::SecondaryText,
          bottom + sf::Vector2f{content.size.x - 24, 23}, TextAlign::Right).render(window, regular);

    if (editorOpen_)
    {
        sf::RectangleShape shade({static_cast<float>(layout::WindowWidth), static_cast<float>(layout::WindowHeight)});
        shade.setFillColor(theme::ModalBackdrop);
        window.draw(shade);
        const auto box = doctorEditorBounds();
        Card(box, editingDoctor_ ? "Edit Doctor" : "Add Doctor", "Enter the directory details.").render(window, bold, regular);
        for (const auto& field : fields_) field.render(window, regular);
        closeEditor_.render(window, regular);
        buttons_[editingDoctor_ ? Update : Add].render(window, bold);
        if (!editingDoctor_) buttons_[Clear].render(window, regular);
        if (feedbackIsError_) Label(draw_utils::fitTextToWidth(regular, feedback_, 13, box.size.x - 48),
             13, theme::ErrorText, box.position + sf::Vector2f{24, 449}).render(window, regular);
    }
    confirm_.render(window, regular);
}

const char* DoctorScreen::getTitle() const { return "Doctor Management"; }
const char* DoctorScreen::getSubtitle() const { return "Manage doctor records and department assignments"; }
const char* DoctorScreen::getModuleBadge() const { return "Hash Table"; }

} // namespace medicore
