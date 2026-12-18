#include "gui/PatientScreen.hpp"

#include "gui/components/Card.hpp"
#include "gui/components/DrawUtils.hpp"
#include "gui/components/IconRenderer.hpp"
#include "gui/components/Label.hpp"
#include "gui/theme/Theme.hpp"
#include "gui/theme/UIConstants.hpp"

#include <SFML/Graphics/Text.hpp>
#include <limits>

using namespace std;

namespace medicore
{

namespace
{

constexpr float kLeftCardRatio = 0.42f;
constexpr int kMaxNameLength = 80;
constexpr int kMaxContactLength = 48;
constexpr int kMaxNotesLength = 120;

sf::FloatRect getLeftCardBounds()
{
    const sf::FloatRect content = gui::layout::getContentAreaRect();
    const float usableW = content.size.x - gui::layout::CardSpacing;
    const float leftW = static_cast<float>(static_cast<int>(usableW * kLeftCardRatio));
    return sf::FloatRect(content.position, {leftW, content.size.y});
}

sf::FloatRect getRightCardBounds()
{
    const sf::FloatRect content = gui::layout::getContentAreaRect();
    const sf::FloatRect left = getLeftCardBounds();
    const float rightX = left.position.x + left.size.x + gui::layout::CardSpacing;
    const float rightW = content.size.x - left.size.x - gui::layout::CardSpacing;
    return sf::FloatRect({rightX, content.position.y}, {rightW, content.size.y});
}

sf::FloatRect editorBounds()
{
    const auto c = gui::layout::getContentAreaRect();
    return {{c.position.x + (c.size.x - 490) / 2, c.position.y}, {490, c.size.y}};
}

} // namespace

void PatientScreen::DirectoryTableDataSource::setView(const PatientRecord* records, int count)
{
    records_ = records;
    count_ = (records != nullptr && count > 0) ? count : 0;
}

int PatientScreen::DirectoryTableDataSource::getRowCount() const
{
    return count_;
}

std::string PatientScreen::DirectoryTableDataSource::getCellText(int rowIndex, int columnIndex) const
{
    if (records_ == nullptr || rowIndex < 0 || rowIndex >= count_)
    {
        return "";
    }

    const PatientRecord& rec = records_[rowIndex];
    switch (columnIndex)
    {
    case 0: return std::to_string(rec.patientID);
    case 1: return rec.name;
    case 2: return std::to_string(rec.age);
    case 3: return rec.contact.empty() ? "-" : rec.contact;
    default: return "";
    }
}

PatientScreen::PatientScreen()
{
    initializeLayout();
    updateButtonStates();
}

PatientScreen::~PatientScreen()
{
    delete[] cachedRows_;
    cachedRows_ = nullptr;
    cachedCapacity_ = 0;
    cachedCount_ = 0;
}

void PatientScreen::initializeLayout()
{
    const gui::Card leftCard(
        backendConnected_ ? editorBounds() : getLeftCardBounds(),
        "Patient Details",
        "Enter patient information"
    );
    const sf::FloatRect leftInner = leftCard.getInnerContentBounds();

    const char* labels[FORM_FIELD_COUNT] = {
        "Patient ID *",
        "Full Name *",
        "Age *",
        "Contact (Optional)",
        "Notes (Optional)"
    };
    const char* placeholders[FORM_FIELD_COUNT] = {
        "Positive integer (e.g. 2001)",
        "Enter patient full name",
        "0 - 150",
        "Fictional phone or contact",
        "Optional non-diagnostic notes"
    };
    const std::size_t maxLengths[FORM_FIELD_COUNT] = {
        9,
        static_cast<std::size_t>(kMaxNameLength),
        3,
        static_cast<std::size_t>(kMaxContactLength),
        static_cast<std::size_t>(kMaxNotesLength)
    };
    const bool numericFlags[FORM_FIELD_COUNT] = {
        true,
        false,
        true,
        false,
        false
    };

    const float fieldStartY = leftInner.position.y + gui::layout::FieldLabelSpace + 4.0f;
    const float fieldHeight = 36.0f;
    // Include extra space for a validation message below each input.
    const float fieldPitch = fieldHeight + gui::layout::FieldLabelSpace + 16.0f;

    for (int i = 0; i < FORM_FIELD_COUNT; ++i)
    {
        const float y = fieldStartY + static_cast<float>(i) * fieldPitch;
        formInputs_[i].setBounds({{leftInner.position.x, y}, {leftInner.size.x, fieldHeight}});
        formInputs_[i].setLabel(labels[i]);
        formInputs_[i].setPlaceholder(placeholders[i]);
        formInputs_[i].setMaxLength(maxLengths[i]);
        formInputs_[i].setNumericOnly(numericFlags[i]);
        formInputs_[i].setEnabled(true);
    }

    // Two rows of action buttons cleanly aligned inside Left Card
    const float btnGap = 12.0f;
    const float btnHeight = 40.0f;
    const float row1Y = fieldStartY + static_cast<float>(FORM_FIELD_COUNT) * fieldPitch + 12.0f;
    const float row2Y = row1Y + btnHeight + 12.0f;

    const float row1BtnW = (leftInner.size.x - btnGap) * 0.5f;
    addButton_.setBounds({{leftInner.position.x, row1Y}, {row1BtnW, btnHeight}});
    addButton_.setLabel("Add Patient");
    addButton_.setVariant(gui::ButtonVariant::Primary);

    formSearchButton_.setBounds({{leftInner.position.x + row1BtnW + btnGap, row1Y}, {row1BtnW, btnHeight}});
    formSearchButton_.setLabel("Search");
    formSearchButton_.setVariant(gui::ButtonVariant::Secondary);

    const float row2BtnW = (leftInner.size.x - (2.0f * btnGap)) / 3.0f;
    updateButton_.setBounds({{leftInner.position.x, row2Y}, {row2BtnW, btnHeight}});
    updateButton_.setLabel("Update");
    updateButton_.setVariant(gui::ButtonVariant::Secondary);

    deleteButton_.setBounds({{leftInner.position.x + row2BtnW + btnGap, row2Y}, {row2BtnW, btnHeight}});
    deleteButton_.setLabel("Delete");
    deleteButton_.setVariant(gui::ButtonVariant::Danger);

    clearButton_.setBounds({{leftInner.position.x + 2.0f * (row2BtnW + btnGap), row2Y}, {row2BtnW, btnHeight}});
    clearButton_.setLabel("Clear Form");
    clearButton_.setVariant(gui::ButtonVariant::Outline);

    // Right Card — Registered Patients Directory
    const gui::Card rightCard(
        backendConnected_ ? sf::FloatRect{gui::layout::getContentAreaRect().position, {670, 426}}
                          : getRightCardBounds(),
        "Registered Patients",
        "Patient records stored using AVL Tree"
    );
    const sf::FloatRect rightInner = rightCard.getInnerContentBounds();

    const float searchY = rightInner.position.y + 55.0f;
    const float searchBtnW = 136.0f;
    const float searchInputW = rightInner.size.x - searchBtnW - 12.0f;

    searchInput_.setBounds({{rightInner.position.x, searchY}, {searchInputW, 40.0f}});
    searchInput_.setLabel("Search by Patient ID");
    searchInput_.setPlaceholder("Enter positive Patient ID");
    searchInput_.setMaxLength(9);
    searchInput_.setNumericOnly(true);
    searchInput_.setEnabled(true);

    directorySearchButton_.setBounds({{rightInner.position.x + searchInputW + 12.0f, searchY}, {searchBtnW, 40.0f}});
    directorySearchButton_.setLabel("Search");
    directorySearchButton_.setVariant(gui::ButtonVariant::Primary);

    const float tableY = searchY + 58.0f;
    const float feedbackHeight = 88.0f;
    const float tableH = (rightInner.position.y + rightInner.size.y) - tableY - feedbackHeight - 14.0f;

    directoryTable_.setBounds({{rightInner.position.x, tableY}, {rightInner.size.x, tableH}});
    directoryTable_.setEmptyMessage("No patients registered");
    directoryTable_.setEmptySubtitle("Patient records will appear here once the AVL Tree module is connected.");
    directoryTable_.clearColumns();
    directoryTable_.addColumn("Patient ID", 0.19f);
    directoryTable_.addColumn("Full Name", 0.36f);
    directoryTable_.addColumn("Age", 0.13f);
    directoryTable_.addColumn("Contact", 0.32f);
    directoryTable_.setDataSource(&tableDataSource_);
    if (backendConnected_)
    {
        const auto p = gui::layout::getContentAreaRect().position;
        searchInput_.setBounds({p + sf::Vector2f{24, 104}, {362, 40}});
        directorySearchButton_.setBounds({p + sf::Vector2f{398, 104}, {124, 40}});
        directoryTable_.setBounds({p + sf::Vector2f{24, 164}, {622, 236}});
        newPatient_ = gui::Button({p + sf::Vector2f{488, 22}, {158, 40}}, "+ Add Patient");
        editPatient_ = gui::Button({p + sf::Vector2f{710, 360}, {134, 40}}, "Edit Patient");
        deleteButton_.setBounds({p + sf::Vector2f{856, 360}, {162, 40}});
        closeEditor_ = gui::Button({editorBounds().position + sf::Vector2f{360, 19}, {106, 38}},
                                   "Close", gui::ButtonVariant::Outline);
    }
}

void PatientScreen::updateButtonStates()
{
    addButton_.setEnabled(backendConnected_);
    formSearchButton_.setEnabled(backendConnected_);
    updateButton_.setEnabled(backendConnected_);
    deleteButton_.setEnabled(backendConnected_);
    directorySearchButton_.setEnabled(backendConnected_);
    clearButton_.setEnabled(true);
}

void PatientScreen::onEnter()
{
    clearAllFocus();
}

void PatientScreen::onExit()
{
    editorOpen_ = false;
    clearAllFocus();
}

void PatientScreen::clearAllFocus()
{
    for (int i = 0; i < FORM_FIELD_COUNT; ++i)
    {
        formInputs_[i].setFocused(false);
    }
    searchInput_.setFocused(false);
}

gui::TextInput* PatientScreen::inputAt(int index)
{
    if (index >= 0 && index < FORM_FIELD_COUNT)
    {
        return &formInputs_[index];
    }
    if (index == FORM_FIELD_COUNT)
    {
        return &searchInput_;
    }
    return nullptr;
}

int PatientScreen::getFocusedInputIndex() const
{
    for (int i = 0; i < FORM_FIELD_COUNT; ++i)
    {
        if (formInputs_[i].isFocused())
        {
            return i;
        }
    }
    if (searchInput_.isFocused())
    {
        return FORM_FIELD_COUNT;
    }
    return -1;
}

void PatientScreen::advanceFocus(bool reverse)
{
    if (backendConnected_ && !editorOpen_)
    {
        searchInput_.setFocused(true);
        return;
    }
    if (editorOpen_)
    {
        const int current = getFocusedInputIndex();
        const int first = editingPatient_ ? 1 : 0;
        int next = current + (reverse ? -1 : 1);
        if (next < first) next = FORM_FIELD_COUNT - 1;
        if (next >= FORM_FIELD_COUNT) next = first;
        clearAllFocus();
        formInputs_[next].setFocused(true);
        return;
    }
    const int current = getFocusedInputIndex();
    int next = 0;
    if (current >= 0)
    {
        next = reverse
            ? ((current - 1 + TOTAL_INPUT_COUNT) % TOTAL_INPUT_COUNT)
            : ((current + 1) % TOTAL_INPUT_COUNT);
    }
    else
    {
        next = reverse ? (TOTAL_INPUT_COUNT - 1) : 0;
    }

    clearAllFocus();
    if (gui::TextInput* target = inputAt(next))
    {
        target->setFocused(true);
    }
}

void PatientScreen::handleEvent(const sf::Event& event)
{
    if (backendConnected_)
    {
        const int row = directoryTable_.getSelectedRow();
        const auto* key = event.getIf<sf::Event::KeyPressed>();
        if (editorOpen_)
        {
            if (closeEditor_.handleEvent(event) || (key && key->code == sf::Keyboard::Key::Escape))
            {
                editorOpen_ = false;
                clearAllFocus();
                return;
            }
        }
        else
        {
            const bool adding = newPatient_.handleEvent(event);
            const bool editing = row >= 0 && editPatient_.handleEvent(event);
            if (adding || editing)
            {
                editorOpen_ = true;
                editingPatient_ = editing;
                if (editing) populateFormFromRecord(cachedRows_[row]);
                else clearFormFieldsOnly();
                clearAllFocus();
                formInputs_[editing ? 1 : 0].setFocused(true);
                return;
            }
        }
    }
    const bool formVisible = !backendConnected_ || editorOpen_;
    if (formVisible && (!editorOpen_ || !editingPatient_) && clearButton_.handleEvent(event))
    {
        clearForm();
        return;
    }

    if (formVisible && !editingPatient_ && addButton_.handleEvent(event))
    {
        handleAddPatient();
        return;
    }

    if (!backendConnected_ && formSearchButton_.handleEvent(event))
    {
        handleSearchById(false);
        return;
    }

    if (formVisible && (!backendConnected_ || editingPatient_) && updateButton_.handleEvent(event))
    {
        handleUpdatePatient();
        return;
    }

    if (!editorOpen_ && deleteButton_.handleEvent(event))
    {
        const int row = directoryTable_.getSelectedRow();
        if (backendConnected_ && row < 0) return;
        if (backendConnected_) populateFormFromRecord(cachedRows_[row]);
        handleDeleteRequest();
        return;
    }

    if (!editorOpen_ && directorySearchButton_.handleEvent(event))
    {
        handleSearchById(true);
        return;
    }

    if (!editorOpen_ && directoryTable_.handleEvent(event))
    {
        const int sel = directoryTable_.getSelectedRow();
        if (sel >= 0 && sel < cachedCount_ && cachedRows_ != nullptr)
        {
            populateFormFromRecord(cachedRows_[sel]);
            setOperationFeedback(
                gui::BadgeState::Ready,
                "Selected",
                "Loaded Patient ID " + std::to_string(cachedRows_[sel].patientID) + " from directory."
            );
        }
        return;
    }

    if (const auto* key = event.getIf<sf::Event::KeyPressed>())
    {
        if (key->code == sf::Keyboard::Key::Tab)
        {
            const int prevIdx = getFocusedInputIndex();
            std::string fieldErr;
            if (prevIdx >= 0 && prevIdx < FORM_FIELD_COUNT && !formInputs_[prevIdx].getText().empty())
            {
                validateSingleField(prevIdx, fieldErr);
            }
            advanceFocus(key->shift);
            return;
        }

        if (key->code == sf::Keyboard::Key::Enter)
        {
            const int focusedIdx = getFocusedInputIndex();
            if (focusedIdx == FORM_FIELD_COUNT)
            {
                if (backendConnected_ && patientManager_ != nullptr)
                {
                    handleSearchById(true);
                }
                else
                {
                    std::string searchErr;
                    if (!validateDirectorySearch(searchErr))
                    {
                        setOperationFeedback(gui::BadgeState::Error, "Validation Error", searchErr);
                    }
                    else
                    {
                        setOperationFeedback(
                            gui::BadgeState::Disabled,
                            "Not Connected",
                            "Patient ID format is valid; AVL lookup awaits PatientManager connection."
                        );
                    }
                }
            }
            else if (focusedIdx >= 0)
            {
                std::string summaryErr;
                if (!validateForm(summaryErr))
                {
                    setOperationFeedback(gui::BadgeState::Error, "Validation Error", summaryErr);
                }
                else
                {
                    setOperationFeedback(
                        backendConnected_ ? gui::BadgeState::Ready : gui::BadgeState::Disabled,
                        backendConnected_ ? "Validated" : "Not Connected",
                        backendConnected_
                            ? "Form fields valid. Click Add Patient or Update to save."
                            : "Form fields passed UI validation; saving awaits PatientManager connection."
                    );
                }
            }
            return;
        }
    }

    for (int i = 0; i < FORM_FIELD_COUNT; ++i)
    {
        if (formVisible && !(editorOpen_ && editingPatient_ && i == 0) && formInputs_[i].handleEvent(event))
        {
            if (formInputs_[i].hasError())
            {
                std::string dummyErr;
                validateSingleField(i, dummyErr);
            }
        }
    }

    if (!editorOpen_ && searchInput_.handleEvent(event))
    {
        if (searchInput_.hasError())
        {
            std::string dummyErr;
            validateDirectorySearch(dummyErr);
        }
    }
}

void PatientScreen::update(float deltaSeconds)
{
    for (int i = 0; i < FORM_FIELD_COUNT; ++i)
    {
        formInputs_[i].update(deltaSeconds);
    }
    searchInput_.update(deltaSeconds);
}

void PatientScreen::render(sf::RenderWindow& window,
                           const sf::Font& regularFont,
                           const sf::Font& boldFont) const
{
    renderToTarget(window, regularFont, boldFont);
}

void PatientScreen::renderToTarget(sf::RenderTarget& target,
                                   const sf::Font& regularFont,
                                   const sf::Font& boldFont) const
{
    if (backendConnected_ && patientManager_)
    {
        renderDirectory(target, regularFont, boldFont);
        return;
    }
    // Left Card: Patient Details Form
    gui::Card leftCard(
        getLeftCardBounds(),
        "Patient Details",
        "Enter patient information"
    );
    leftCard.render(target, boldFont, regularFont);

    for (int i = 0; i < FORM_FIELD_COUNT; ++i)
    {
        formInputs_[i].render(target, regularFont);
    }

    addButton_.render(target, regularFont);
    formSearchButton_.render(target, regularFont);
    updateButton_.render(target, regularFont);
    deleteButton_.render(target, regularFont);
    clearButton_.render(target, regularFont);

    // Right Card: Registered Patients Directory
    gui::Card rightCard(
        getRightCardBounds(),
        "Registered Patients",
        "Patient records stored using AVL Tree"
    );
    rightCard.render(target, boldFont, regularFont);

    const sf::FloatRect rightInner = rightCard.getInnerContentBounds();
    const string avlHint = gui::draw_utils::fitTextToWidth(
        regularFont,
        "Patient records are indexed by Patient ID using a self-balancing AVL Tree.",
        gui::layout::FontSmall,
        rightInner.size.x
    );
    gui::Label avlNote(
        avlHint,
        gui::layout::FontSmall,
        gui::theme::SecondaryText,
        {rightInner.position.x, rightInner.position.y + 4.0f}
    );
    avlNote.render(target, regularFont);

    searchInput_.render(target, regularFont);
    directorySearchButton_.render(target, regularFont);
    directoryTable_.render(target, regularFont);

    // Reserved result feedback region beneath the table
    const sf::FloatRect tb = directoryTable_.getBounds();
    const float fbY = tb.position.y + tb.size.y + 14.0f;
    const float fbH = (rightInner.position.y + rightInner.size.y) - fbY;
    const sf::FloatRect feedbackBounds({rightInner.position.x, fbY}, {rightInner.size.x, fbH});

    gui::draw_utils::drawRoundedRect(
        target,
        feedbackBounds,
        gui::layout::SmallRadius,
        gui::theme::StatusRowBackground,
        1.0f,
        gui::theme::Border
    );

    gui::StatusBadge statusBadge(feedbackBadgeState_, feedbackBadgeLabel_, {feedbackBounds.position.x + 14.0f, fbY + 12.0f});
    statusBadge.render(target, regularFont);

    gui::Label fbHeading(
        "Result & Status Feedback",
        gui::layout::FontSmall,
        gui::theme::SecondaryText,
        {feedbackBounds.position.x + statusBadge.computeSize(regularFont).x + 26.0f, fbY + 18.0f}
    );
    fbHeading.render(target, regularFont);

    const std::string clippedFeedback = gui::draw_utils::fitTextToWidth(
        regularFont, feedbackMessage_, gui::layout::FontBody, feedbackBounds.size.x - 28.0f
    );
    gui::Label fbBody(
        clippedFeedback,
        gui::layout::FontBody,
        (feedbackBadgeState_ == gui::BadgeState::Error) ? gui::theme::EmergencyAccent : gui::theme::PrimaryText,
        {feedbackBounds.position.x + 14.0f, fbY + 50.0f}
    );
    fbBody.render(target, regularFont);
}

void PatientScreen::clearForm()
{
    for (int i = 0; i < FORM_FIELD_COUNT; ++i)
    {
        formInputs_[i].clear();
        formInputs_[i].setError(false);
    }
    clearAllFocus();
    directoryTable_.setSelectedRow(-1);

    setOperationFeedback(
        gui::BadgeState::Pending,
        "Form Cleared",
        "All 5 form fields cleared. Directory search and table remain unchanged."
    );
}

void PatientScreen::renderDirectory(sf::RenderTarget& target, const sf::Font& regular, const sf::Font& bold) const
{
    using namespace gui;
    const auto c = layout::getContentAreaRect();
    const auto p = c.position;
    const auto renderBackground = [&]()
    {
        Card({p, {670, 426}}, "Registered Patients").render(target, bold, regular);
        const auto profile = p + sf::Vector2f{686, 0};
        const float profileWidth = c.size.x - 686;
        Card({profile, {profileWidth, 426}}, "Patient Profile").render(target, bold, regular);
        newPatient_.render(target, bold);
        searchInput_.render(target, regular);
        directorySearchButton_.render(target, regular);
        directoryTable_.render(target, regular);

        const int row = directoryTable_.getSelectedRow();
        if (row >= 0 && row < cachedCount_)
        {
            const auto& patient = cachedRows_[row];
            icons::drawPersonSingle(target, profile + sf::Vector2f{24, 82}, 36, theme::SoftActionIcon);
            const string name = draw_utils::fitTextToWidth(bold, patient.name, 19, profileWidth - 108);
            Label(name, 19, theme::WhiteText, profile + sf::Vector2f{76, 80}).render(target, bold);
            Label("Patient #" + to_string(patient.patientID), 14, theme::SecondaryText,
                  profile + sf::Vector2f{76, 108}).render(target, regular);
            const string details[] = {"Age  " + to_string(patient.age),
                "Contact  " + (patient.contact.empty() ? "—" : patient.contact),
                "Notes  " + (patient.notes.empty() ? "—" : patient.notes)};
            for (int i = 0; i < 3; ++i)
                Label(draw_utils::fitTextToWidth(regular, details[i], 15, profileWidth - 48), 15,
                      theme::PrimaryText, profile + sf::Vector2f{24, 165.0f + 46 * i}).render(target, regular);
            editPatient_.render(target, bold);
            deleteButton_.render(target, regular);
        }
        else Label("Select a patient to see their profile.", 15, theme::SecondaryText,
                   profile + sf::Vector2f{24, 100}).render(target, regular);

        const auto tree = p + sf::Vector2f{0, 442};
        Card({tree, {c.size.x, 174}}, "AVL Tree Preview").render(target, bold, regular);
        int ids[7];
        patientManager_->snapshotTree(ids, 7);
        sf::Vector2f points[] = {{365, 62}, {218, 100}, {512, 100}, {130, 141}, {276, 141}, {438, 141}, {584, 141}};
        for (int i = 1; i < 7; ++i)
            if (ids[i] > 0) draw_utils::drawSegment(target, tree + points[(i - 1) / 2], tree + points[i], 1.4f, theme::SoftActionIcon);
        for (int i = 0; i < 7; ++i)
        {
            if (ids[i] <= 0) continue;
            const auto point = tree + points[i];
            draw_utils::drawRoundedRect(target, {point - sf::Vector2f{38, 12}, {76, 24}},
                                        10, theme::ActiveNavigation, 1, theme::CardBorderHover);
            Label(to_string(ids[i]), 12, theme::WhiteText, point - sf::Vector2f{0, 9}, TextAlign::Center).render(target, bold);
        }
        Label("Tree height  " + to_string(patientManager_->getTreeHeight()), 15, theme::PrimaryText,
              tree + sf::Vector2f{690, 64}).render(target, bold);
        Label(draw_utils::fitTextToWidth(regular, feedbackMessage_, 14, c.size.x - 718), 14,
              feedbackBadgeState_ == BadgeState::Error ? theme::ErrorText : theme::SecondaryText,
              tree + sf::Vector2f{690, 98}).render(target, regular);
    };

    if (editorOpen_)
    {
        draw_utils::ScopedHoverSuppression suppressBackgroundHover;
        renderBackground();
    }
    else renderBackground();

    if (!editorOpen_) return;
    sf::RectangleShape shade({static_cast<float>(layout::WindowWidth), static_cast<float>(layout::WindowHeight)});
    shade.setFillColor(theme::ModalBackdrop);
    target.draw(shade);
    const auto box = editorBounds();
    Card(box, editingPatient_ ? "Edit Patient" : "Add Patient", "Patient records are stored by ID.").render(target, bold, regular);
    for (const auto& field : formInputs_) field.render(target, regular);
    closeEditor_.render(target, regular);
    if (editingPatient_) updateButton_.render(target, bold);
    else
    {
        addButton_.render(target, bold);
        clearButton_.render(target, regular);
    }
    if (feedbackBadgeState_ == BadgeState::Error)
        Label(draw_utils::fitTextToWidth(regular, feedbackMessage_, 13, box.size.x - 48), 13,
              theme::ErrorText, box.position + sf::Vector2f{24, 599}).render(target, regular);
}

std::string PatientScreen::trimCopy(const std::string& text)
{
    std::size_t start = 0;
    while (start < text.size() && (text[start] == ' ' || text[start] == '\t' || text[start] == '\r' || text[start] == '\n'))
    {
        ++start;
    }
    std::size_t end = text.size();
    while (end > start && (text[end - 1] == ' ' || text[end - 1] == '\t' || text[end - 1] == '\r' || text[end - 1] == '\n'))
    {
        --end;
    }
    return text.substr(start, end - start);
}

bool PatientScreen::parsePositiveInt(const std::string& raw, int& outValue, std::string& outError)
{
    const std::string trimmed = trimCopy(raw);
    if (trimmed.empty())
    {
        outError = "Patient ID is required.";
        return false;
    }

    long long acc = 0;
    for (char ch : trimmed)
    {
        if (ch < '0' || ch > '9')
        {
            outError = "Patient ID must be a positive integer.";
            return false;
        }
        acc = acc * 10 + (ch - '0');
        if (acc > std::numeric_limits<int>::max())
        {
            outError = "Patient ID exceeds supported integer range.";
            return false;
        }
    }

    if (acc <= 0)
    {
        outError = "Patient ID must be a positive integer.";
        return false;
    }

    outValue = static_cast<int>(acc);
    return true;
}

bool PatientScreen::parseAge(const std::string& raw, int& outAge, std::string& outError)
{
    const std::string trimmed = trimCopy(raw);
    if (trimmed.empty())
    {
        outError = "Age is required.";
        return false;
    }

    int acc = 0;
    for (char ch : trimmed)
    {
        if (ch < '0' || ch > '9')
        {
            outError = "Age must be a valid integer.";
            return false;
        }
        acc = acc * 10 + (ch - '0');
        if (acc > 150)
        {
            outError = "Age must be between 0 and 150.";
            return false;
        }
    }

    outAge = acc;
    return true;
}

bool PatientScreen::validateSingleField(int fieldIndex, std::string& outError)
{
    outError.clear();
    if (fieldIndex < 0 || fieldIndex >= FORM_FIELD_COUNT)
    {
        return false;
    }

    const std::string& raw = formInputs_[fieldIndex].getText();

    switch (fieldIndex)
    {
    case 0: // Patient ID
    {
        int idVal = 0;
        const bool ok = parsePositiveInt(raw, idVal, outError);
        formInputs_[0].setError(!ok, outError);
        return ok;
    }
    case 1: // Full Name
    {
        const std::string trimmed = trimCopy(raw);
        if (trimmed.empty())
        {
            outError = "Full Name is required.";
            formInputs_[1].setError(true, outError);
            return false;
        }
        if (trimmed.size() > static_cast<std::size_t>(kMaxNameLength))
        {
            outError = "Full Name exceeds maximum length.";
            formInputs_[1].setError(true, outError);
            return false;
        }
        formInputs_[1].setError(false);
        return true;
    }
    case 2: // Age
    {
        int ageVal = 0;
        const bool ok = parseAge(raw, ageVal, outError);
        formInputs_[2].setError(!ok, outError);
        return ok;
    }
    case 3: // Contact (Optional)
    {
        if (raw.size() > static_cast<std::size_t>(kMaxContactLength))
        {
            outError = "Contact exceeds maximum length.";
            formInputs_[3].setError(true, outError);
            return false;
        }
        formInputs_[3].setError(false);
        return true;
    }
    case 4: // Notes (Optional)
    default:
    {
        if (raw.size() > static_cast<std::size_t>(kMaxNotesLength))
        {
            outError = "Notes exceed maximum length.";
            formInputs_[4].setError(true, outError);
            return false;
        }
        formInputs_[4].setError(false);
        return true;
    }
    }
}

bool PatientScreen::validateForm(std::string& outSummaryError)
{
    outSummaryError.clear();
    bool allValid = true;
    for (int i = 0; i < FORM_FIELD_COUNT; ++i)
    {
        std::string fieldErr;
        if (!validateSingleField(i, fieldErr))
        {
            if (allValid)
            {
                outSummaryError = fieldErr;
            }
            allValid = false;
        }
    }
    return allValid;
}

bool PatientScreen::validateDirectorySearch(std::string& outError)
{
    int idVal = 0;
    const bool ok = parsePositiveInt(searchInput_.getText(), idVal, outError);
    searchInput_.setError(!ok, outError);
    return ok;
}

void PatientScreen::requestDeleteConfirmation(gui::ConfirmDialog& dialog) const
{
    dialog.open(
        "Delete Patient?",
        "Are you sure you want to delete this patient record?",
        "Delete",
        "Cancel",
        true
    );
}

void PatientScreen::bindBackend(PatientManager* patientManager, FileManager* fileManager)
{
    patientManager_ = patientManager;
    fileManager_ = fileManager;
    backendConnected_ = (patientManager_ != nullptr);
    editorOpen_ = false;
    editingPatient_ = false;
    initializeLayout();
    updateButtonStates();
    refreshDirectoryFromManager();

    if (backendConnected_)
    {
        setOperationFeedback(
            gui::BadgeState::Ready,
            "Connected",
            "AVL Tree ready (" + std::to_string(patientManager_->getPatientCount()) +
                " patient(s), height " + std::to_string(patientManager_->getTreeHeight()) + ")."
        );
    }
}

void PatientScreen::refreshDirectoryFromManager()
{
    if (patientManager_ == nullptr)
    {
        tableDataSource_.setView(nullptr, 0);
        directoryTable_.setDataSource(&tableDataSource_);
        return;
    }

    const int count = patientManager_->getPatientCount();
    if (count > cachedCapacity_)
    {
        delete[] cachedRows_;
        cachedCapacity_ = count + 16;
        cachedRows_ = new PatientRecord[cachedCapacity_];
    }

    if (count > 0 && cachedRows_ != nullptr)
    {
        cachedCount_ = patientManager_->listPatients(cachedRows_, cachedCapacity_);
    }
    else
    {
        cachedCount_ = 0;
    }

    tableDataSource_.setView(cachedRows_, cachedCount_);
    directoryTable_.setDataSource(&tableDataSource_);
}

void PatientScreen::populateFormFromRecord(const PatientRecord& rec)
{
    formInputs_[0].setText(std::to_string(rec.patientID));
    formInputs_[1].setText(rec.name);
    formInputs_[2].setText(std::to_string(rec.age));
    formInputs_[3].setText(rec.contact);
    formInputs_[4].setText(rec.notes);

    for (int i = 0; i < FORM_FIELD_COUNT; ++i)
    {
        formInputs_[i].setError(false);
    }
}

void PatientScreen::clearFormFieldsOnly()
{
    for (int i = 0; i < FORM_FIELD_COUNT; ++i)
    {
        formInputs_[i].clear();
        formInputs_[i].setError(false);
    }
}

void PatientScreen::selectPatientRowById(int patientID)
{
    for (int i = 0; i < cachedCount_; ++i)
    {
        if (cachedRows_[i].patientID == patientID)
        {
            directoryTable_.setSelectedRow(i);
            return;
        }
    }
    directoryTable_.setSelectedRow(-1);
}

bool PatientScreen::persistPatients(std::string& outPersistSummary)
{
    outPersistSummary.clear();
    if (fileManager_ == nullptr || patientManager_ == nullptr)
    {
        return true;
    }
    PersistenceReport report;
    const bool ok = fileManager_->savePatients(*patientManager_, report);
    outPersistSummary = report.summaryMessage;
    return ok;
}

void PatientScreen::handleAddPatient()
{
    if (!backendConnected_ || patientManager_ == nullptr)
    {
        return;
    }

    std::string summaryErr;
    if (!validateForm(summaryErr))
    {
        setOperationFeedback(gui::BadgeState::Error, "Validation Error", summaryErr);
        return;
    }

    int idVal = 0;
    int ageVal = 0;
    std::string dummyErr;
    parsePositiveInt(formInputs_[0].getText(), idVal, dummyErr);
    parseAge(formInputs_[2].getText(), ageVal, dummyErr);

    PatientRecord rec;
    rec.patientID = idVal;
    rec.name = trimCopy(formInputs_[1].getText());
    rec.age = ageVal;
    rec.contact = trimCopy(formInputs_[3].getText());
    rec.notes = trimCopy(formInputs_[4].getText());

    if (!patientManager_->addPatient(rec))
    {
        formInputs_[0].setError(true, patientManager_->getLastError());
        setOperationFeedback(gui::BadgeState::Error, "Add Failed", patientManager_->getLastError());
        return;
    }

    std::string persistMsg;
    if (!persistPatients(persistMsg))
    {
        patientManager_->removePatient(rec.patientID);
        refreshDirectoryFromManager();
        setOperationFeedback(gui::BadgeState::Error, "Save Failed", persistMsg + " Patient addition reverted.");
        return;
    }
    refreshDirectoryFromManager();
    clearFormFieldsOnly();
    clearAllFocus();
    selectPatientRowById(rec.patientID);
    editorOpen_ = false;

    setOperationFeedback(
        gui::BadgeState::Saved,
        "Patient Saved",
        "Saved ID " + std::to_string(rec.patientID) + " (" + rec.name + ") — " +
            std::to_string(patientManager_->getPatientCount()) + " total, AVL height " +
            std::to_string(patientManager_->getTreeHeight()) + "."
    );
}

void PatientScreen::handleSearchById(bool fromDirectorySearch)
{
    if (!backendConnected_ || patientManager_ == nullptr)
    {
        return;
    }

    std::string err;
    int idVal = 0;
    const std::string& raw = fromDirectorySearch ? searchInput_.getText() : formInputs_[0].getText();
    const bool valid = parsePositiveInt(raw, idVal, err);
    if (fromDirectorySearch)
    {
        searchInput_.setError(!valid, err);
    }
    else
    {
        formInputs_[0].setError(!valid, err);
    }

    if (!valid)
    {
        setOperationFeedback(gui::BadgeState::Error, "Validation Error", err);
        return;
    }

    PatientRecord found;
    if (!patientManager_->findPatient(idVal, found))
    {
        // SRS 9.2: clear stale patient details before displaying not-found feedback
        for (int i = 1; i < FORM_FIELD_COUNT; ++i)
        {
            formInputs_[i].clear();
            formInputs_[i].setError(false);
        }
        if (fromDirectorySearch)
        {
            formInputs_[0].clear();
            formInputs_[0].setError(false);
        }
        directoryTable_.setSelectedRow(-1);
        setOperationFeedback(
            gui::BadgeState::Pending,
            "Not Found",
            "No patient record found with ID " + std::to_string(idVal) + "."
        );
        return;
    }

    populateFormFromRecord(found);
    selectPatientRowById(found.patientID);
    setOperationFeedback(
        gui::BadgeState::Ready,
        "Patient Found",
        "Loaded ID " + std::to_string(found.patientID) + " (" + found.name + ") via AVL Tree lookup."
    );
}

void PatientScreen::handleUpdatePatient()
{
    if (!backendConnected_ || patientManager_ == nullptr)
    {
        return;
    }

    std::string summaryErr;
    if (!validateForm(summaryErr))
    {
        setOperationFeedback(gui::BadgeState::Error, "Validation Error", summaryErr);
        return;
    }

    int idVal = 0;
    int ageVal = 0;
    std::string dummyErr;
    parsePositiveInt(formInputs_[0].getText(), idVal, dummyErr);
    parseAge(formInputs_[2].getText(), ageVal, dummyErr);

    PatientRecord rec;
    rec.patientID = idVal;
    rec.name = trimCopy(formInputs_[1].getText());
    rec.age = ageVal;
    rec.contact = trimCopy(formInputs_[3].getText());
    rec.notes = trimCopy(formInputs_[4].getText());

    PatientRecord previous;
    if (!patientManager_->findPatient(rec.patientID, previous))
    {
        setOperationFeedback(gui::BadgeState::Error, "Update Failed", "Patient ID was not found.");
        return;
    }
    if (!patientManager_->updatePatient(rec))
    {
        formInputs_[0].setError(true, patientManager_->getLastError());
        setOperationFeedback(gui::BadgeState::Error, "Update Failed", patientManager_->getLastError());
        return;
    }

    std::string persistMsg;
    if (!persistPatients(persistMsg))
    {
        patientManager_->updatePatient(previous);
        setOperationFeedback(gui::BadgeState::Error, "Save Failed", persistMsg + " Patient update reverted.");
        return;
    }
    refreshDirectoryFromManager();
    selectPatientRowById(rec.patientID);
    editorOpen_ = false;
    clearAllFocus();

    setOperationFeedback(
        gui::BadgeState::Saved,
        "Updated",
        "Updated Patient ID " + std::to_string(rec.patientID) + " (" + rec.name + ")."
    );
}

void PatientScreen::handleDeleteRequest()
{
    if (!backendConnected_ || patientManager_ == nullptr)
    {
        return;
    }

    std::string err;
    int idVal = 0;
    if (!parsePositiveInt(formInputs_[0].getText(), idVal, err))
    {
        formInputs_[0].setError(true, err);
        setOperationFeedback(gui::BadgeState::Error, "Validation Error", err);
        return;
    }

    if (!patientManager_->patientExists(idVal))
    {
        formInputs_[0].setError(true, "Patient ID not found.");
        setOperationFeedback(
            gui::BadgeState::Pending,
            "Not Found",
            "Patient ID " + std::to_string(idVal) + " does not exist."
        );
        return;
    }

    pendingDeletePatientId_ = idVal;
    pendingDeletePromptRequested_ = true;
}

std::optional<int> PatientScreen::consumePendingDeletePrompt()
{
    if (!pendingDeletePromptRequested_ || pendingDeletePatientId_ <= 0)
    {
        return std::nullopt;
    }
    pendingDeletePromptRequested_ = false;
    return pendingDeletePatientId_;
}

bool PatientScreen::confirmPendingDelete()
{
    if (!backendConnected_ || patientManager_ == nullptr || pendingDeletePatientId_ <= 0)
    {
        pendingDeletePatientId_ = 0;
        return false;
    }

    const int targetId = pendingDeletePatientId_;
    pendingDeletePatientId_ = 0;

    PatientRecord previous;
    if (!patientManager_->findPatient(targetId, previous) || !patientManager_->removePatient(targetId))
    {
        setOperationFeedback(gui::BadgeState::Error, "Delete Failed", patientManager_->getLastError());
        return false;
    }

    std::string persistMsg;
    if (!persistPatients(persistMsg))
    {
        patientManager_->addPatient(previous);
        refreshDirectoryFromManager();
        setOperationFeedback(gui::BadgeState::Error, "Delete Failed", persistMsg + " Deletion reverted.");
        return false;
    }
    refreshDirectoryFromManager();
    clearFormFieldsOnly();
    clearAllFocus();
    directoryTable_.setSelectedRow(-1);

    setOperationFeedback(
        gui::BadgeState::Saved,
        "Deleted",
        "Removed Patient ID " + std::to_string(targetId) + " from AVL Tree & patients.csv."
    );
    return true;
}

void PatientScreen::cancelPendingDelete()
{
    pendingDeletePatientId_ = 0;
    pendingDeletePromptRequested_ = false;
    setOperationFeedback(
        gui::BadgeState::Pending,
        "Cancelled",
        "Patient deletion cancelled. Record unchanged."
    );
}

void PatientScreen::setBackendConnected(bool connected)
{
    backendConnected_ = connected;
    updateButtonStates();
}

bool PatientScreen::isBackendConnected() const
{
    return backendConnected_;
}

void PatientScreen::setPatientsView(const PatientRecord* records, int count)
{
    tableDataSource_.setView(records, count);
    directoryTable_.setDataSource(&tableDataSource_);
}

void PatientScreen::setOperationFeedback(gui::BadgeState state,
                                         const std::string& badgeLabel,
                                         const std::string& message)
{
    feedbackBadgeState_ = state;
    feedbackBadgeLabel_ = badgeLabel;
    feedbackMessage_ = message;
}

const gui::TextInput& PatientScreen::getField(int index) const
{
    return formInputs_[(index >= 0 && index < FORM_FIELD_COUNT) ? index : 0];
}

const gui::TextInput& PatientScreen::getSearchInput() const
{
    return searchInput_;
}

const gui::Button& PatientScreen::getAddButton() const
{
    return addButton_;
}

const gui::Button& PatientScreen::getFormSearchButton() const
{
    return formSearchButton_;
}

const gui::Button& PatientScreen::getUpdateButton() const
{
    return updateButton_;
}

const gui::Button& PatientScreen::getDeleteButton() const
{
    return deleteButton_;
}

const gui::Button& PatientScreen::getClearButton() const
{
    return clearButton_;
}

const gui::Button& PatientScreen::getDirectorySearchButton() const
{
    return directorySearchButton_;
}

const std::string& PatientScreen::getFeedbackMessage() const
{
    return feedbackMessage_;
}

const char* PatientScreen::getTitle() const
{
    return "Patient Management";
}

const char* PatientScreen::getSubtitle() const
{
    return "Register, search and manage patient records";
}

const char* PatientScreen::getModuleBadge() const
{
    return "AVL Tree Module";
}

} // namespace medicore
