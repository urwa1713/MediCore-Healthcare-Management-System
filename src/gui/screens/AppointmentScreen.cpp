#include "gui/AppointmentScreen.hpp"

#include "gui/components/Card.hpp"
#include "gui/components/DrawUtils.hpp"
#include "gui/components/IconRenderer.hpp"
#include "gui/components/Label.hpp"
#include "gui/theme/Theme.hpp"
#include "gui/theme/UIConstants.hpp"

#include <limits>

using namespace std;

namespace medicore
{

namespace
{

constexpr float kLeftCardRatio = 0.41f;

sf::FloatRect getLeftCardBounds()
{
    const sf::FloatRect content = gui::layout::getContentAreaRect();
    const float usableW = content.size.x - gui::layout::CardSpacing;
    const float leftW = static_cast<float>(static_cast<int>(usableW * kLeftCardRatio));
    return sf::FloatRect({content.position.x + content.size.x - leftW, content.position.y}, {leftW, content.size.y});
}

sf::FloatRect getRightCardBounds()
{
    const sf::FloatRect content = gui::layout::getContentAreaRect();
    const sf::FloatRect left = getLeftCardBounds();
    const float rightW = content.size.x - left.size.x - gui::layout::CardSpacing;
    return sf::FloatRect(content.position, {rightW, content.size.y});
}

} // namespace

void AppointmentScreen::WaitingTableDataSource::setView(const Appointment* appointments,
                                                        int count,
                                                        const PatientManager* patientManager)
{
    appointments_ = appointments;
    count_ = (appointments != nullptr && count > 0) ? count : 0;
    patientManager_ = patientManager;
}

int AppointmentScreen::WaitingTableDataSource::getRowCount() const
{
    return count_;
}

std::string AppointmentScreen::WaitingTableDataSource::getCellText(int rowIndex, int columnIndex) const
{
    if (appointments_ == nullptr || rowIndex < 0 || rowIndex >= count_)
    {
        return "";
    }

    const Appointment& appt = appointments_[rowIndex];
    switch (columnIndex)
    {
    case 0:
        return to_string(rowIndex + 1);
    case 1:
        return AppointmentManager::formatDisplayID(appt.appointmentID);
    case 2:
        return to_string(appt.patientID);
    case 3:
    {
        if (patientManager_ != nullptr)
        {
            PatientRecord rec;
            if (patientManager_->findPatient(appt.patientID, rec))
            {
                return rec.name;
            }
        }
        return "Patient #" + to_string(appt.patientID);
    }
    case 4:
        return (appt.status == AppointmentStatus::Waiting) ? "Waiting" : "Other";
    default:
        return "";
    }
}

AppointmentScreen::AppointmentScreen()
{
    initializeLayout();
    updateButtonStates();
}

AppointmentScreen::~AppointmentScreen()
{
    delete[] cachedQueue_;
    cachedQueue_ = nullptr;
    cachedCapacity_ = 0;
    cachedCount_ = 0;
}

void AppointmentScreen::initializeLayout()
{
    const gui::Card leftCard(
        getLeftCardBounds(),
        "Check In & Controls",
        "Enqueue, preview, or serve FIFO appointments"
    );
    const sf::FloatRect leftInner = leftCard.getInnerContentBounds();

    const float fieldStartY = leftInner.position.y + gui::layout::FieldLabelSpace + 4.0f;
    const float fieldHeight = 38.0f;
    // Include extra space for a validation message below each input.
    const float fieldPitch = fieldHeight + gui::layout::FieldLabelSpace + 16.0f;

    formInputs_[0].setBounds({{leftInner.position.x, fieldStartY}, {leftInner.size.x, fieldHeight}});
    formInputs_[0].setLabel("Appointment ID *");
    formInputs_[0].setPlaceholder("Positive integer (e.g. 1)");
    formInputs_[0].setNumericOnly(true);
    formInputs_[0].setEnabled(true);

    formInputs_[1].setBounds({{leftInner.position.x, fieldStartY + fieldPitch}, {leftInner.size.x, fieldHeight}});
    formInputs_[1].setLabel("Patient ID *");
    formInputs_[1].setPlaceholder("Registered Patient ID (e.g. 2001)");
    formInputs_[1].setNumericOnly(true);
    formInputs_[1].setEnabled(true);

    // Action buttons below the live patient & preview boxes
    const float btnGap = 12.0f;
    const float btnHeight = 40.0f;
    const float row1Y = leftInner.position.y + 340.0f;
    const float row2Y = row1Y + btnHeight + 12.0f;

    const float row1W = (leftInner.size.x - btnGap) * 0.5f;
    checkInButton_.setBounds({{leftInner.position.x, row1Y}, {row1W, btnHeight}});
    checkInButton_.setLabel("Check In");
    checkInButton_.setVariant(gui::ButtonVariant::Primary);

    previewNextButton_.setBounds({{leftInner.position.x + row1W + btnGap, row1Y}, {row1W, btnHeight}});
    previewNextButton_.setLabel("Preview Next");
    previewNextButton_.setVariant(gui::ButtonVariant::Secondary);

    const float row2W = (leftInner.size.x - (2.0f * btnGap)) / 3.0f;
    serveNextButton_.setBounds({{leftInner.position.x, row2Y}, {row2W, btnHeight}});
    serveNextButton_.setLabel("Serve Next");
    serveNextButton_.setVariant(gui::ButtonVariant::Secondary);

    cancelButton_.setBounds({{leftInner.position.x + row2W + btnGap, row2Y}, {row2W, btnHeight}});
    cancelButton_.setLabel("Cancel Appt");
    cancelButton_.setVariant(gui::ButtonVariant::Danger);

    clearButton_.setBounds({{leftInner.position.x + 2.0f * (row2W + btnGap), row2Y}, {row2W, btnHeight}});
    clearButton_.setLabel("Clear Form");
    clearButton_.setVariant(gui::ButtonVariant::Outline);

    // Right Card — Waiting Queue table + feedback panel
    const gui::Card rightCard(
        getRightCardBounds(),
        "Waiting Appointments",
        "FIFO order managed by Circular Queue (Capacity: 64)"
    );
    const sf::FloatRect rightInner = rightCard.getInnerContentBounds();

    const float tableY = rightInner.position.y + 46.0f;
    const float feedbackHeight = 88.0f;
    const float tableH = (rightInner.position.y + rightInner.size.y) - tableY - feedbackHeight - 134.0f;

    queueTable_.setBounds({{rightInner.position.x, tableY}, {rightInner.size.x, tableH}});
    queueTable_.setEmptyMessage("No appointments waiting.");
    queueTable_.setEmptySubtitle("Check in a registered patient using the form on the right.");
    queueTable_.clearColumns();
    queueTable_.addColumn("#", 0.10f);
    queueTable_.addColumn("Appt ID", 0.17f);
    queueTable_.addColumn("Patient ID", 0.17f);
    queueTable_.addColumn("Patient Name", 0.38f);
    queueTable_.addColumn("Status", 0.18f);
    queueTable_.setDataSource(&tableDataSource_);
}

void AppointmentScreen::updateButtonStates()
{
    checkInButton_.setEnabled(backendConnected_);
    previewNextButton_.setEnabled(backendConnected_);
    serveNextButton_.setEnabled(backendConnected_);
    cancelButton_.setEnabled(backendConnected_);
    clearButton_.setEnabled(true);
}

void AppointmentScreen::onEnter()
{
    clearAllFocus();
    if (backendConnected_)
    {
        refreshQueueView();
    }
}

void AppointmentScreen::onExit()
{
    clearAllFocus();
}

void AppointmentScreen::clearAllFocus()
{
    for (int i = 0; i < FORM_FIELD_COUNT; ++i)
    {
        formInputs_[i].setFocused(false);
    }
}

gui::TextInput* AppointmentScreen::inputAt(int index)
{
    if (index >= 0 && index < FORM_FIELD_COUNT)
    {
        return &formInputs_[index];
    }
    return nullptr;
}

int AppointmentScreen::getFocusedInputIndex() const
{
    for (int i = 0; i < FORM_FIELD_COUNT; ++i)
    {
        if (formInputs_[i].isFocused())
        {
            return i;
        }
    }
    return -1;
}

void AppointmentScreen::advanceFocus(bool reverse)
{
    const int current = getFocusedInputIndex();
    int next = 0;
    if (current >= 0)
    {
        next = reverse
            ? ((current - 1 + FORM_FIELD_COUNT) % FORM_FIELD_COUNT)
            : ((current + 1) % FORM_FIELD_COUNT);
    }
    else
    {
        next = reverse ? (FORM_FIELD_COUNT - 1) : 0;
    }

    clearAllFocus();
    if (gui::TextInput* target = inputAt(next))
    {
        target->setFocused(true);
    }
}

void AppointmentScreen::handleEvent(const sf::Event& event)
{
    if (clearButton_.handleEvent(event))
    {
        clearForm();
        return;
    }

    if (checkInButton_.handleEvent(event))
    {
        handleCheckIn();
        return;
    }

    if (previewNextButton_.handleEvent(event))
    {
        handlePreviewNext();
        return;
    }

    if (serveNextButton_.handleEvent(event))
    {
        handleServeNext();
        return;
    }

    if (cancelButton_.handleEvent(event))
    {
        handleCancelAppointment();
        return;
    }

    if (const auto* key = event.getIf<sf::Event::KeyPressed>())
    {
        if (key->code == sf::Keyboard::Key::Tab)
        {
            advanceFocus(key->shift);
            return;
        }
    }

    if (queueTable_.handleEvent(event))
    {
        const int row = queueTable_.getSelectedRow();
        if (row >= 0 && row < cachedCount_ && cachedQueue_ != nullptr)
        {
            formInputs_[0].setText(to_string(cachedQueue_[row].appointmentID));
            formInputs_[1].setText(to_string(cachedQueue_[row].patientID));
            formInputs_[0].setError(false);
            formInputs_[1].setError(false);
            setOperationFeedback(
                gui::BadgeState::Ready,
                "Selected",
                "Selected " + AppointmentManager::formatDisplayID(cachedQueue_[row].appointmentID) +
                    " (" + resolvePatientDisplay(cachedQueue_[row].patientID) + ")."
            );
        }
        return;
    }

    const string previousID = formInputs_[0].getText();
    formInputs_[0].handleEvent(event);
    if (formInputs_[0].getText() != previousID) queueTable_.setSelectedRow(-1);
    formInputs_[1].handleEvent(event);
}

void AppointmentScreen::update(float deltaSeconds)
{
    for (int i = 0; i < FORM_FIELD_COUNT; ++i)
    {
        formInputs_[i].update(deltaSeconds);
    }
}

void AppointmentScreen::render(sf::RenderWindow& window,
                               const sf::Font& regularFont,
                               const sf::Font& boldFont) const
{
    renderToTarget(window, regularFont, boldFont);
}

void AppointmentScreen::renderToTarget(sf::RenderTarget& target,
                                       const sf::Font& regularFont,
                                       const sf::Font& boldFont) const
{
    // Check-in controls sit to the right of the waiting list.
    gui::Card leftCard(
        getLeftCardBounds(),
        "Check In & Controls",
        "Enqueue, preview, or serve FIFO appointments"
    );
    leftCard.render(target, boldFont, regularFont);

    const sf::FloatRect leftInner = leftCard.getInnerContentBounds();
    for (int i = 0; i < FORM_FIELD_COUNT; ++i)
    {
        formInputs_[i].render(target, regularFont);
    }

    // Live patient lookup & queue occupancy box
    const sf::FloatRect contextBox({leftInner.position.x, leftInner.position.y + 162.0f},
                                   {leftInner.size.x, 70.0f});
    gui::draw_utils::drawRoundedRect(
        target, contextBox, gui::layout::SmallRadius, gui::theme::StatusRowBackground, 1.0f, gui::theme::Border
    );

    string patientStatusLine = "Patient Lookup: Enter a registered Patient ID";
    sf::Color patientStatusColor = gui::theme::SecondaryText;
    const string pidRaw = trimCopy(formInputs_[1].getText());
    if (!pidRaw.empty() && patientManager_ != nullptr)
    {
        int parsedPid = 0;
        string parseErr;
        if (parsePositiveInt(pidRaw, "Patient ID", parsedPid, parseErr))
        {
            PatientRecord rec;
            if (patientManager_->findPatient(parsedPid, rec))
            {
                patientStatusLine = "Patient Found: " + rec.name + " (Age " + to_string(rec.age) + ")";
                patientStatusColor = gui::theme::SuccessText;
            }
            else
            {
                patientStatusLine = "Patient ID " + to_string(parsedPid) + " not found in directory";
                patientStatusColor = gui::theme::EmergencyAccent;
            }
        }
        else
        {
            patientStatusLine = parseErr;
            patientStatusColor = gui::theme::EmergencyAccent;
        }
    }

    const string clippedPatientLine = gui::draw_utils::fitTextToWidth(
        regularFont, patientStatusLine, gui::layout::FontSmall + 1, contextBox.size.x - 24.0f
    );
    gui::Label patientStatusLabel(
        clippedPatientLine,
        gui::layout::FontSmall + 1,
        patientStatusColor,
        {contextBox.position.x + 12.0f, contextBox.position.y + 12.0f}
    );
    patientStatusLabel.render(target, regularFont);

    const int capacity = appointmentManager_ ? appointmentManager_->getQueueCapacity()
                                             : CircularQueue<Appointment>::DEFAULT_CAPACITY;
    const int waitingCount = appointmentManager_ ? appointmentManager_->getQueuedCount() : 0;
    const bool queueFull = (appointmentManager_ && appointmentManager_->isQueueFull());

    const int nextID = appointmentManager_ ? appointmentManager_->getNextSuggestedAppointmentID() : 1;
    const string queueSummaryLine = queueFull
        ? ("Circular Queue Full: " + to_string(waitingCount) + " / " + to_string(capacity) + " slots used")
        : ("Circular Queue Occupancy: " + to_string(waitingCount) + " / " + to_string(capacity) +
           " (Next Suggested ID: " +
           (nextID > 0 ? to_string(nextID) : "Unavailable") + ")");

    const string clippedSummaryLine = gui::draw_utils::fitTextToWidth(
        regularFont, queueSummaryLine, gui::layout::FontSmall, contextBox.size.x - 24.0f
    );
    gui::Label queueSummaryLabel(
        clippedSummaryLine,
        gui::layout::FontSmall,
        queueFull ? gui::theme::EmergencyAccent : gui::theme::SecondaryText,
        {contextBox.position.x + 12.0f, contextBox.position.y + 40.0f}
    );
    queueSummaryLabel.render(target, regularFont);

    // Front Appointment Preview box
    const sf::FloatRect previewBox({leftInner.position.x, leftInner.position.y + 244.0f},
                                   {leftInner.size.x, 78.0f});
    gui::draw_utils::drawRoundedRect(
        target, previewBox, gui::layout::SmallRadius, gui::theme::CardBackground, 1.0f, gui::theme::Border
    );

    gui::Label previewHeading(
        "Front Appointment Preview (Non-Destructive)",
        gui::layout::FontSmall,
        gui::theme::SecondaryText,
        {previewBox.position.x + 12.0f, previewBox.position.y + 11.0f}
    );
    previewHeading.render(target, boldFont);

    const string clippedPreview = gui::draw_utils::fitTextToWidth(
        regularFont, previewMessage_, gui::layout::FontBody, previewBox.size.x - 24.0f
    );
    gui::Label previewBody(
        clippedPreview,
        gui::layout::FontBody,
        (waitingCount > 0) ? gui::theme::PrimaryText : gui::theme::SecondaryText,
        {previewBox.position.x + 12.0f, previewBox.position.y + 39.0f}
    );
    previewBody.render(target, regularFont);

    checkInButton_.render(target, boldFont);
    previewNextButton_.render(target, regularFont);
    serveNextButton_.render(target, boldFont);
    cancelButton_.render(target, boldFont);
    clearButton_.render(target, regularFont);

    // The waiting table, queue diagram and result feedback share one panel.
    gui::Card rightCard(
        getRightCardBounds(),
        "Waiting Appointments",
        "FIFO order managed by Circular Queue (Capacity: 64)"
    );
    rightCard.render(target, boldFont, regularFont);

    const sf::FloatRect rightInner = rightCard.getInnerContentBounds();

    // Waiting count & state badge strip above table
    gui::icons::drawCalendarCheck(
        target,
        {rightInner.position.x + 2.0f, rightInner.position.y + 10.0f},
        20.0f,
        gui::theme::SoftActionIcon,
        1.8f
    );

    const string waitingCountText =
        "Waiting Count: " + to_string(waitingCount) + " / " + to_string(capacity);
    gui::Label countLabel(
        waitingCountText,
        gui::layout::FontSubheading,
        gui::theme::PrimaryText,
        {rightInner.position.x + 30.0f, rightInner.position.y + 11.0f}
    );
    countLabel.render(target, boldFont);

    gui::BadgeState queueStateBadge = gui::BadgeState::Disabled;
    string queueStateText = "Queue Empty";
    if (!backendConnected_)
    {
        queueStateBadge = gui::BadgeState::Disabled;
        queueStateText = "Not Connected";
    }
    else if (queueFull)
    {
        queueStateBadge = gui::BadgeState::Error;
        queueStateText = "Queue Full";
    }
    else if (waitingCount > 0)
    {
        queueStateBadge = gui::BadgeState::Saved;
        queueStateText = "FIFO Active";
    }

    gui::StatusBadge queueBadge(queueStateBadge, queueStateText);
    const sf::Vector2f badgeSize = queueBadge.computeSize(boldFont);
    queueBadge.setPosition({
        rightInner.position.x + rightInner.size.x - badgeSize.x,
        rightInner.position.y + 7.0f
    });
    queueBadge.render(target, boldFont);

    queueTable_.render(target, regularFont);

    // Draw the same FIFO order as the table, including the last record when it overflows.
    const auto table = queueTable_.getBounds();
    const auto strip = table.position + sf::Vector2f{0, table.size.y + 12};
    gui::draw_utils::drawRoundedRect(target, {strip, {table.size.x, 97}}, 10,
        gui::theme::StatusRowBackground, 1, gui::theme::Border);
    gui::Label("Circular Queue", 15, gui::theme::WhiteText, strip + sf::Vector2f{14, 9}).render(target, boldFont);
    if (cachedCount_ == 0)
        gui::Label("Queue is empty", 14, gui::theme::SecondaryText, strip + sf::Vector2f{14, 48}).render(target, regularFont);
    for (int i = 0; i < cachedCount_ && i < 6; ++i)
    {
        const bool overflow = cachedCount_ > 6;
        const int row = overflow && i == 5 ? cachedCount_ - 1 : i;
        const auto slot = strip + sf::Vector2f{14.0f + 82 * i, 37};
        if (i > 0)
            gui::draw_utils::drawSegment(target, slot + sf::Vector2f{-9, 15},
                slot + sf::Vector2f{0, 15}, 1.5f, gui::theme::AccentRose);
        const string id = overflow && i == 4 ? "..." : AppointmentManager::formatDisplayID(cachedQueue_[row].appointmentID);
        gui::draw_utils::drawRoundedRect(target, {slot, {73, 31}}, 7,
            i == 0 ? gui::theme::ActiveNavigation : gui::theme::CardBottom, 1, gui::theme::Border);
        gui::Label(gui::draw_utils::fitTextToWidth(regularFont, id, 13, 62), 13, gui::theme::WhiteText,
            slot + sf::Vector2f{36, 6}, gui::TextAlign::Center).render(target, regularFont);
        if (i == 0 || row == cachedCount_ - 1)
            gui::Label(cachedCount_ == 1 ? "Front / Rear" : i == 0 ? "Front" : "Rear", 12,
                gui::theme::SecondaryText, slot + sf::Vector2f{36, 34}, gui::TextAlign::Center).render(target, regularFont);
    }

    // Result & Status Feedback box
    const float fbY = (rightInner.position.y + rightInner.size.y) - 88.0f;
    const sf::FloatRect feedbackBounds({rightInner.position.x, fbY}, {rightInner.size.x, 88.0f});
    gui::draw_utils::drawRoundedRect(
        target, feedbackBounds, gui::layout::SmallRadius, gui::theme::StatusRowBackground, 1.0f, gui::theme::Border
    );

    gui::StatusBadge statusBadge(
        feedbackBadgeState_,
        feedbackBadgeLabel_,
        {feedbackBounds.position.x + 14.0f, fbY + 12.0f}
    );
    statusBadge.render(target, regularFont);

    gui::Label fbHeading(
        "Result & Status Feedback",
        gui::layout::FontSmall,
        gui::theme::SecondaryText,
        {feedbackBounds.position.x + statusBadge.computeSize(regularFont).x + 26.0f, fbY + 18.0f}
    );
    fbHeading.render(target, regularFont);

    const string clippedFeedback = gui::draw_utils::fitTextToWidth(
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

void AppointmentScreen::bindBackend(AppointmentManager* appointmentManager,
                                    const PatientManager* patientManager,
                                    FileManager* fileManager)
{
    appointmentManager_ = appointmentManager;
    patientManager_ = patientManager;
    fileManager_ = fileManager;
    backendConnected_ = (appointmentManager_ != nullptr && patientManager_ != nullptr);
    updateButtonStates();
    refreshQueueView();

    if (backendConnected_)
    {
        const int queued = appointmentManager_->getQueuedCount();
        setOperationFeedback(
            gui::BadgeState::Ready,
            "Connected",
            "Circular Queue ready (" + to_string(queued) + " / " +
                to_string(appointmentManager_->getQueueCapacity()) + " appointment(s) waiting)."
        );
    }
}

void AppointmentScreen::refreshQueueView()
{
    if (appointmentManager_ == nullptr)
    {
        cachedCount_ = 0;
        tableDataSource_.setView(nullptr, 0, patientManager_);
        queueTable_.setDataSource(&tableDataSource_);
        previewMessage_ = "No appointments waiting.";
        return;
    }

    const int cap = appointmentManager_->getQueueCapacity();
    if (cap > cachedCapacity_)
    {
        delete[] cachedQueue_;
        cachedCapacity_ = cap > 0 ? cap : CircularQueue<Appointment>::DEFAULT_CAPACITY;
        cachedQueue_ = new Appointment[cachedCapacity_];
    }

    const int queued = appointmentManager_->getQueuedCount();
    if (queued > 0 && cachedQueue_ != nullptr)
    {
        cachedCount_ = appointmentManager_->listQueuedAppointments(cachedQueue_, cachedCapacity_);
    }
    else
    {
        cachedCount_ = 0;
    }

    tableDataSource_.setView(cachedQueue_, cachedCount_, patientManager_);
    queueTable_.setDataSource(&tableDataSource_);

    Appointment frontAppt;
    if (appointmentManager_->peekNextAppointment(frontAppt))
    {
        previewMessage_ = AppointmentManager::formatDisplayID(frontAppt.appointmentID) +
                          " | " + resolvePatientDisplay(frontAppt.patientID) +
                          " | Seq #" + to_string(frontAppt.arrivalSequence);
    }
    else
    {
        previewMessage_ = "No appointments waiting.";
    }
}

void AppointmentScreen::clearForm()
{
    for (int i = 0; i < FORM_FIELD_COUNT; ++i)
    {
        formInputs_[i].clear();
        formInputs_[i].setError(false);
    }
    clearAllFocus();
    queueTable_.setSelectedRow(-1);

    setOperationFeedback(
        gui::BadgeState::Pending,
        "Form Cleared",
        "Check-in fields cleared. Waiting queue remains unchanged."
    );
}

bool AppointmentScreen::consumeStateChanged()
{
    const bool changed = stateChanged_;
    stateChanged_ = false;
    return changed;
}

void AppointmentScreen::setOperationFeedback(gui::BadgeState state,
                                             const std::string& badgeLabel,
                                             const std::string& message)
{
    feedbackBadgeState_ = state;
    feedbackBadgeLabel_ = badgeLabel;
    feedbackMessage_ = message;
}

bool AppointmentScreen::persistAppointments(AppointmentManager::Snapshot& before)
{
    if (!fileManager_) return true;

    PersistenceReport report;
    if (fileManager_->saveAppointments(*appointmentManager_, report)) return true;

    appointmentManager_->restoreState(std::move(before));
    setOperationFeedback(gui::BadgeState::Error, "Save Failed", report.summaryMessage + " Change reverted.");
    return false;
}

std::string AppointmentScreen::resolvePatientDisplay(int patientID) const
{
    if (patientManager_ != nullptr)
    {
        PatientRecord rec;
        if (patientManager_->findPatient(patientID, rec))
        {
            return "Patient #" + to_string(patientID) + " (" + rec.name + ")";
        }
    }
    return "Patient #" + to_string(patientID);
}

void AppointmentScreen::handleCheckIn()
{
    if (!backendConnected_ || appointmentManager_ == nullptr)
    {
        return;
    }

    int apptID = 0;
    int patientID = 0;
    string err;

    const bool apptOk = parsePositiveInt(formInputs_[0].getText(), "Appointment ID", apptID, err);
    formInputs_[0].setError(!apptOk, err);
    if (!apptOk)
    {
        setOperationFeedback(gui::BadgeState::Error, "Validation Error", err);
        return;
    }

    const bool patOk = parsePositiveInt(formInputs_[1].getText(), "Patient ID", patientID, err);
    formInputs_[1].setError(!patOk, err);
    if (!patOk)
    {
        setOperationFeedback(gui::BadgeState::Error, "Validation Error", err);
        return;
    }

    auto before = appointmentManager_->captureState();
    Appointment created;
    if (!appointmentManager_->enqueueAppointmentWithID(apptID, patientID, created))
    {
        const string mgrErr = appointmentManager_->getLastError();
        if (mgrErr.find("Patient ID") != string::npos)
        {
            formInputs_[1].setError(true, mgrErr);
        }
        else if (mgrErr.find("Appointment ID") != string::npos)
        {
            formInputs_[0].setError(true, mgrErr);
        }
        setOperationFeedback(
            gui::BadgeState::Error,
            appointmentManager_->isQueueFull() ? "Queue Full" : "Check-In Failed",
            mgrErr
        );
        return;
    }

    if (!persistAppointments(before)) return;
    refreshQueueView();
    stateChanged_ = true;

    for (int i = 0; i < FORM_FIELD_COUNT; ++i)
    {
        formInputs_[i].clear();
        formInputs_[i].setError(false);
    }
    clearAllFocus();

    setOperationFeedback(
        gui::BadgeState::Saved,
        "Checked In",
        "Checked in " + AppointmentManager::formatDisplayID(created.appointmentID) +
            " for " + resolvePatientDisplay(created.patientID) +
            ". Waiting count: " + to_string(appointmentManager_->getQueuedCount()) + "."
    );
}

void AppointmentScreen::handlePreviewNext()
{
    if (!backendConnected_ || appointmentManager_ == nullptr)
    {
        return;
    }

    Appointment frontAppt;
    if (!appointmentManager_->peekNextAppointment(frontAppt))
    {
        previewMessage_ = "No appointments waiting.";
        setOperationFeedback(
            gui::BadgeState::Pending,
            "Queue Empty",
            "No appointments waiting."
        );
        return;
    }

    previewMessage_ = AppointmentManager::formatDisplayID(frontAppt.appointmentID) +
                      " | " + resolvePatientDisplay(frontAppt.patientID) +
                      " | Seq #" + to_string(frontAppt.arrivalSequence);

    setOperationFeedback(
        gui::BadgeState::Ready,
        "Next Preview",
        "Front of queue (retained): " + previewMessage_ + "."
    );
}

void AppointmentScreen::handleServeNext()
{
    if (!backendConnected_ || appointmentManager_ == nullptr)
    {
        return;
    }

    auto before = appointmentManager_->captureState();
    Appointment servedAppt;
    if (!appointmentManager_->callNextAppointment(servedAppt))
    {
        previewMessage_ = "No appointments waiting.";
        setOperationFeedback(
            gui::BadgeState::Pending,
            "Queue Empty",
            "No appointments waiting."
        );
        return;
    }

    if (!persistAppointments(before)) return;
    refreshQueueView();
    stateChanged_ = true;

    setOperationFeedback(
        gui::BadgeState::Saved,
        "Served",
        "Served " + AppointmentManager::formatDisplayID(servedAppt.appointmentID) +
            " for " + resolvePatientDisplay(servedAppt.patientID) +
            ". Remaining waiting: " + to_string(appointmentManager_->getQueuedCount()) + "."
    );
}

void AppointmentScreen::handleCancelAppointment()
{
    if (!backendConnected_ || appointmentManager_ == nullptr)
    {
        return;
    }

    if (appointmentManager_->isQueueEmpty())
    {
        setOperationFeedback(gui::BadgeState::Pending, "Queue Empty", "No appointments waiting.");
        return;
    }

    int targetApptID = 0;
    const int selectedRow = queueTable_.getSelectedRow();
    const string typedID = trimCopy(formInputs_[0].getText());

    if (selectedRow >= 0 && selectedRow < cachedCount_ && cachedQueue_ != nullptr)
    {
        targetApptID = cachedQueue_[selectedRow].appointmentID;
    }
    else if (!typedID.empty())
    {
        string err;
        if (!parsePositiveInt(typedID, "Appointment ID", targetApptID, err))
        {
            formInputs_[0].setError(true, err);
            setOperationFeedback(gui::BadgeState::Error, "Validation Error", err);
            return;
        }
    }
    else
    {
        setOperationFeedback(
            gui::BadgeState::Error,
            "Selection Required",
            "Enter an Appointment ID or select a waiting row to cancel."
        );
        return;
    }

    auto before = appointmentManager_->captureState();
    if (!appointmentManager_->cancelAppointment(targetApptID))
    {
        setOperationFeedback(
            gui::BadgeState::Error,
            "Cancel Failed",
            appointmentManager_->getLastError()
        );
        return;
    }

    if (!persistAppointments(before)) return;
    refreshQueueView();
    queueTable_.setSelectedRow(-1);
    formInputs_[0].clear();
    formInputs_[1].clear();
    stateChanged_ = true;

    setOperationFeedback(
        gui::BadgeState::Saved,
        "Cancelled",
        "Cancelled " + AppointmentManager::formatDisplayID(targetApptID) +
            ". Queue FIFO order preserved (" +
            to_string(appointmentManager_->getQueuedCount()) + " waiting)."
    );
}

bool AppointmentScreen::isBackendConnected() const
{
    return backendConnected_;
}

const gui::TextInput& AppointmentScreen::getAppointmentIdInput() const
{
    return formInputs_[0];
}

const gui::TextInput& AppointmentScreen::getPatientIdInput() const
{
    return formInputs_[1];
}

const gui::Button& AppointmentScreen::getCheckInButton() const
{
    return checkInButton_;
}

const gui::Button& AppointmentScreen::getPreviewNextButton() const
{
    return previewNextButton_;
}

const gui::Button& AppointmentScreen::getServeNextButton() const
{
    return serveNextButton_;
}

const gui::Button& AppointmentScreen::getCancelButton() const
{
    return cancelButton_;
}

const gui::Button& AppointmentScreen::getClearButton() const
{
    return clearButton_;
}

const gui::Table& AppointmentScreen::getQueueTable() const
{
    return queueTable_;
}

const std::string& AppointmentScreen::getPreviewMessage() const
{
    return previewMessage_;
}

const std::string& AppointmentScreen::getFeedbackMessage() const
{
    return feedbackMessage_;
}

int AppointmentScreen::getDisplayedQueueCount() const
{
    return cachedCount_;
}

std::string AppointmentScreen::trimCopy(const std::string& text)
{
    std::size_t start = 0;
    while (start < text.size() &&
           (text[start] == ' ' || text[start] == '\t' || text[start] == '\r' || text[start] == '\n'))
    {
        ++start;
    }
    std::size_t end = text.size();
    while (end > start &&
           (text[end - 1] == ' ' || text[end - 1] == '\t' || text[end - 1] == '\r' || text[end - 1] == '\n'))
    {
        --end;
    }
    return text.substr(start, end - start);
}

bool AppointmentScreen::parsePositiveInt(const std::string& raw,
                                         const std::string& fieldLabel,
                                         int& outValue,
                                         std::string& outError)
{
    const string trimmed = trimCopy(raw);
    if (trimmed.empty())
    {
        outError = fieldLabel + " is required.";
        return false;
    }

    long long acc = 0;
    for (char ch : trimmed)
    {
        if (ch < '0' || ch > '9')
        {
            outError = fieldLabel + " must be a positive integer.";
            return false;
        }
        acc = acc * 10 + (ch - '0');
        if (acc > std::numeric_limits<int>::max())
        {
            outError = fieldLabel + " exceeds supported integer range.";
            return false;
        }
    }

    if (acc <= 0)
    {
        outError = fieldLabel + " must be a positive integer.";
        return false;
    }

    outValue = static_cast<int>(acc);
    outError.clear();
    return true;
}

const char* AppointmentScreen::getTitle() const
{
    return "Appointment Management";
}

const char* AppointmentScreen::getSubtitle() const
{
    return "Routine patient check-in and waiting queue";
}

const char* AppointmentScreen::getModuleBadge() const
{
    return "Circular Queue (64)";
}

} // namespace medicore
