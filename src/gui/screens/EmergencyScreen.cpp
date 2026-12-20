#include "gui/EmergencyScreen.hpp"

#include "controllers/AppController.hpp"
#include "gui/components/Card.hpp"
#include "gui/components/DrawUtils.hpp"
#include "gui/components/IconRenderer.hpp"
#include "gui/components/Label.hpp"
#include "gui/components/StatusBadge.hpp"
#include "gui/theme/Theme.hpp"
#include "gui/theme/UIConstants.hpp"
#include "persistence/FileManager.hpp"

#include <charconv>

using namespace std;

namespace medicore
{
namespace
{

string caseLabel(int id)
{
    return string(id < 10 ? "E-0" : "E-") + to_string(id);
}

bool readId(const string& text, int& id)
{
    const char* end = text.data() + text.size();
    const auto result = std::from_chars(text.data(), end, id);
    return result.ec == std::errc{} && result.ptr == end && id >= 0;
}

const char* priorityLevel(int score)
{
    if (score >= 100) return "Critical";
    if (score >= 85) return "High";
    if (score >= 65) return "Urgent";
    return "Low";
}

} // namespace

EmergencyScreen::EmergencyScreen()
{
    const auto content = gui::layout::getContentAreaRect();
    const auto p = content.position;
    // Each new row reserves space for its label and a gap below the previous field.
    constexpr float firstRow = 174.0f;
    constexpr float rowStep = 39.0f + gui::layout::FieldLabelSpace + gui::layout::FieldGap;
    patientId_ = gui::TextInput({{p.x + 24.0f, p.y + firstRow}, {308.0f, 39.0f}}, "Patient ID", "Registered patient ID");
    destinationId_ = gui::TextInput({{p.x + 24.0f, p.y + firstRow + 2 * rowStep}, {308.0f, 39.0f}}, "Destination department ID",
                                    "See IDs in Department Routing");
    patientId_.setNumericOnly(true);
    patientId_.setMaxLength(10);
    destinationId_.setNumericOnly(true);
    destinationId_.setMaxLength(2);
    category_ = gui::Dropdown({{p.x + 24.0f, p.y + firstRow + rowStep}, {308.0f, 39.0f}}, "Simulation category");

    register_ = gui::Button({{p.x + 24.0f, p.y + 394.0f}, {308.0f, 42.0f}}, "Register Case");
    preview_ = gui::Button({{p.x + 24.0f, p.y + 448.0f}, {149.0f, 42.0f}}, "Preview Highest",
                           gui::ButtonVariant::Outline);
    dispatch_ = gui::Button({{p.x + 183.0f, p.y + 448.0f}, {149.0f, 42.0f}}, "Dispatch Next",
                            gui::ButtonVariant::Secondary);
    route_ = gui::Button({{p.x + 24.0f, p.y + 502.0f}, {308.0f, 42.0f}}, "Route After Dispatch",
                         gui::ButtonVariant::Outline);
    route_.setEnabled(false);
    cases_.setBounds({{p.x + 394.0f, p.y + 220.0f}, {content.size.x - 418.0f, 155.0f}});
    cases_.setRowHeight(31);
    cases_.setEmptyMessage("Register a case to see it here.");
    cases_.addColumn("Case", 0.16f);
    cases_.addColumn("Patient ID", 0.19f);
    cases_.addColumn("Priority", 0.23f);
    cases_.addColumn("Intake", 0.12f);
    cases_.addColumn("Destination", 0.30f);
    cases_.setDataSource(this);

    const float panelRight = p.x + content.size.x - 24.0f;
    pendingTab_ = gui::Button({{panelRight - 262.0f, p.y + 81.0f}, {100.0f, 34.0f}}, "Pending");
    historyTab_ = gui::Button({{panelRight - 154.0f, p.y + 81.0f}, {154.0f, 34.0f}}, "Dispatch History",
                                gui::ButtonVariant::SoftAction);
    historyTable_.setBounds({{p.x + 394.0f, p.y + 151.0f}, {content.size.x - 418.0f, 270.0f}});
    historyTable_.setRowHeight(31);
    historyTable_.setEmptyMessage("No cases dispatched this session.");
    historyTable_.addColumn("Case", 0.16f);
    historyTable_.addColumn("Score", 0.14f);
    historyTable_.addColumn("Intake", 0.14f);
    historyTable_.addColumn("Destination", 0.40f);
    historyTable_.addColumn("Hops", 0.16f);
    historyTable_.setDataSource(&historyRows_);
    viewRoute_ = gui::Button({{panelRight - 162.0f, p.y + 484.0f}, {148.0f, 40.0f}}, "View Route");
    viewRoute_.setEnabled(false);
}

EmergencyScreen::~EmergencyScreen() = default;

void EmergencyScreen::bindBackend(EmergencyManager& emergencies, const DepartmentGraph& graph, FileManager& files)
{
    emergencies_ = &emergencies;
    departments_ = &graph;
    files_ = &files;
    lastDispatched_.reset();
    requestedRoute_.reset();
    requestedHistoryRoute_.reset();
    route_.setEnabled(false);
    patientId_.clear();
    destinationId_.clear();
    category_.clearOptions();
    for (int i = 0; i < 5; ++i)
        category_.addOption(EmergencyManager::getScoreExplanation(static_cast<DemoEmergencyCategory>(i)));
    report("");
    refresh();
}

void EmergencyScreen::onEnter() { refresh(); }

void EmergencyScreen::onExit()
{
    patientId_.setFocused(false);
    destinationId_.setFocused(false);
    category_.close();
}

void EmergencyScreen::handleEvent(const sf::Event& event)
{
    if (!emergencies_) return;
    const bool wasOpen = category_.isOpen();
    category_.handleEvent(event);
    if (wasOpen || category_.isOpen())
    {
        patientId_.setFocused(false);
        destinationId_.setFocused(false);
        return;
    }
    patientId_.handleEvent(event);
    destinationId_.handleEvent(event);
    if (pendingTab_.handleEvent(event)) showHistory(false);
    if (historyTab_.handleEvent(event)) showHistory(true);
    if (showingHistory_)
    {
        if (historyTable_.handleEvent(event))
        {
            const auto* record = selectedDispatch();
            viewRoute_.setEnabled(record && record->route.length > 0);
        }
        if (viewRoute_.handleEvent(event))
        {
            if (const auto* record = selectedDispatch()) requestedHistoryRoute_ = record->route;
        }
    }
    else cases_.handleEvent(event);
    if (register_.handleEvent(event)) registerCase();
    if (preview_.handleEvent(event))
    {
        EmergencyCase item;
        if (emergencies_->peekHighestPriorityCase(item))
        {
            report(caseLabel(item.caseID) + " is first to dispatch. " +
                   EmergencyManager::getScoreExplanation(item.demoCategory) + ".");
        }
        else report("No pending simulated cases.", true);
    }
    if (dispatch_.handleEvent(event)) dispatchCase();
    if (route_.handleEvent(event) && lastDispatched_) requestedRoute_ = lastDispatched_->destinationDeptID;
}

void EmergencyScreen::update(float delta)
{
    patientId_.update(delta);
    destinationId_.update(delta);
}

std::optional<int> EmergencyScreen::consumeRouteDestination()
{
    const auto destination = requestedRoute_;
    requestedRoute_.reset();
    return destination;
}

std::optional<EmergencyScreen::RecordedRoute> EmergencyScreen::consumeHistoryRoute()
{
    const auto route = requestedHistoryRoute_;
    requestedHistoryRoute_.reset();
    return route;
}

void EmergencyScreen::registerCase()
{
    int patient = 0;
    int destination = 0;
    const int category = category_.getSelectedIndex();
    if (!readId(patientId_.getText(), patient) || patient <= 0 ||
        !readId(destinationId_.getText(), destination) || category < 0)
    {
        report("Enter a patient ID, select a category, and enter the destination ID.", true);
        return;
    }
    const auto before = emergencies_->captureState();
    EmergencyCase item;
    if (!emergencies_->addSimulationCase(patient, static_cast<DemoEmergencyCategory>(category), destination, item))
    {
        report(emergencies_->getLastError(), true);
        return;
    }
    PersistenceReport persistence;
    if (!files_->saveEmergencies(*emergencies_, persistence))
    {
        emergencies_->restoreState(before);
        report(persistence.summaryMessage + " Registration reverted.", true);
        return;
    }
    refresh();
    report(caseLabel(item.caseID) + " registered. Saved.");
}

void EmergencyScreen::dispatchCase()
{
    const auto before = emergencies_->captureState();
    EmergencyCase item;
    if (!emergencies_->dispatchNextCase(item))
    {
        report(emergencies_->getLastError(), true);
        return;
    }
    PersistenceReport persistence;
    if (!files_->saveEmergencies(*emergencies_, persistence))
    {
        emergencies_->restoreState(before);
        report(persistence.summaryMessage + " Dispatch reverted.", true);
        return;
    }
    // A failed CSV save rolls back dispatch and leaves the session history alone.
    recordDispatch(item);
    lastDispatched_ = item;
    route_.setEnabled(true);
    refresh();
    report(caseLabel(item.caseID) + " dispatched to " + departmentName(item.destinationDeptID) +
           ". Use Route After Dispatch for directions.");
}

void EmergencyScreen::recordDispatch(const EmergencyCase& item)
{
    DispatchRecord record;
    record.item = item;
    record.destination = departmentName(item.destinationDeptID);

    // Capture the BFS result once, so View Route can replay this dispatch.
    auto& route = record.route;
    route.length = departments_->findShortestPath(AppController::DEFAULT_EMERGENCY_START_DEPT_ID,
                                                  item.destinationDeptID, route.departments,
                                                  DepartmentGraph::MAX_DEPARTMENTS);
    for (int i = 0; i < route.length; ++i)
    {
        if (i > 0) record.routeText += " → ";
        record.routeText += departmentName(route.departments[i]);
    }
    history_.push_back(record);
    historyTable_.resetScroll();
    historyTable_.setSelectedRow(0);
    viewRoute_.setEnabled(route.length > 0);
}

void EmergencyScreen::showHistory(bool show)
{
    showingHistory_ = show;
    pendingTab_.setVariant(show ? gui::ButtonVariant::SoftAction : gui::ButtonVariant::Primary);
    historyTab_.setVariant(show ? gui::ButtonVariant::Primary : gui::ButtonVariant::SoftAction);
}

const EmergencyScreen::DispatchRecord& EmergencyScreen::historyRecord(int row) const
{
    // Append in dispatch order and display the newest record at the top.
    return history_[history_.size() - 1 - static_cast<size_t>(row)];
}

const EmergencyScreen::DispatchRecord* EmergencyScreen::selectedDispatch() const
{
    const int row = historyTable_.getSelectedRow();
    return row >= 0 ? &historyRecord(row) : nullptr;
}

int EmergencyScreen::HistoryRows::getRowCount() const
{
    return static_cast<int>(desk_.history_.size());
}

string EmergencyScreen::HistoryRows::getCellText(int row, int column) const
{
    const auto& record = desk_.historyRecord(row);
    switch (column)
    {
    case 0: return caseLabel(record.item.caseID);
    case 1: return to_string(record.item.priorityScore);
    case 2: return to_string(record.item.intakeSequence);
    case 3: return record.destination;
    default: return record.route.length > 0 ? to_string(record.route.length - 1) : "No route";
    }
}

void EmergencyScreen::refresh()
{
    if (!emergencies_) return;
    const int size = emergencies_->getActiveCaseCount();
    rows_.reset(size > 0 ? new EmergencyCase[size] : nullptr);
    count_ = emergencies_->listPriorityOrderedCases(rows_.get(), size);
    cases_.resetScroll();
    cases_.setSelectedRow(-1);
}

void EmergencyScreen::report(const string& message, bool isError)
{
    message_ = message;
    isError_ = isError;
}

string EmergencyScreen::departmentName(int id) const
{
    Department department;
    return departments_ && departments_->getDepartment(id, department) ? department.name : to_string(id);
}

int EmergencyScreen::getRowCount() const { return count_; }

string EmergencyScreen::getCellText(int row, int column) const
{
    const auto& item = rows_[row];
    switch (column)
    {
    case 0: return caseLabel(item.caseID);
    case 1: return to_string(item.patientID);
    case 2: return string(priorityLevel(item.priorityScore)) + " " + to_string(item.priorityScore);
    case 3: return to_string(item.intakeSequence);
    default: return departmentName(item.destinationDeptID);
    }
}

optional<gui::BadgeState> EmergencyScreen::getCellBadge(int row, int column) const
{
    if (column != 2) return nullopt;
    const int score = rows_[row].priorityScore;
    return score >= 85 ? gui::BadgeState::Error : score >= 65 ? gui::BadgeState::Pending : gui::BadgeState::Ready;
}

void EmergencyScreen::render(sf::RenderWindow& window, const sf::Font& regular, const sf::Font& bold) const
{
    renderToTarget(window, regular, bold);
}

void EmergencyScreen::renderToTarget(sf::RenderTarget& window, const sf::Font& regular, const sf::Font& bold) const
{
    const auto content = gui::layout::getContentAreaRect();
    const auto p = content.position;
    gui::draw_utils::drawRoundedRect(window, {p, {content.size.x, 48.0f}}, 10.0f,
        gui::theme::ErrorBackground, 1.0f, gui::theme::ErrorBorder, gui::theme::InfoBackground);
    gui::icons::drawSiren(window, {p.x + 16.0f, p.y + 13.0f}, 22.0f, gui::theme::EmergencyAccent, 1.9f);
    gui::Label("Simulation only — not a clinical triage tool.", 16, gui::theme::ErrorText,
               {p.x + 48.0f, p.y + 14.0f}).render(window, bold);

    gui::Card({{p.x, p.y + 64.0f}, {356.0f, 502.0f}}, "Simulated Intake", "Choose a classroom demonstration category.")
        .render(window, bold, regular);
    gui::Card({{p.x + 370.0f, p.y + 64.0f}, {content.size.x - 370.0f, 502.0f}},
              showingHistory_ ? "Dispatch History" : "Pending Simulated Cases",
              showingHistory_ ? "Dispatches from this session. Newest first."
                              : "Max Heap priority. Earlier intake wins when scores match.")
        .render(window, bold, regular);
    pendingTab_.render(window, regular);
    historyTab_.render(window, regular);
    if (emergencies_)
    {
        patientId_.render(window, regular);
        destinationId_.render(window, regular);
        int id = -1;
        if (readId(destinationId_.getText(), id))
        {
            gui::Label("Destination: " + departmentName(id), 13, gui::theme::SecondaryText,
                       {p.x + 24.0f, p.y + 366.0f}).render(window, regular);
        }
        register_.render(window, regular);
        preview_.render(window, regular);
        dispatch_.render(window, regular);
        route_.render(window, regular);
    }
    if (showingHistory_) renderHistory(window, regular, bold);
    else renderPending(window, regular, bold);
    if (emergencies_) category_.render(window, regular);
    gui::Label(message_, 15, isError_ ? gui::theme::ErrorText : gui::theme::PrimaryText,
               {p.x + 24.0f, p.y + 580.0f}).render(window, regular);
}

void EmergencyScreen::renderHistory(sf::RenderTarget& window, const sf::Font& regular, const sf::Font& bold) const
{
    historyTable_.render(window, regular);
    const auto content = gui::layout::getContentAreaRect();
    const auto top = content.position + sf::Vector2f{394.0f, 435.0f};
    const float width = content.size.x - 418.0f;
    gui::draw_utils::drawRoundedRect(window, {top, {width, 108.0f}}, 9.0f,
                                   gui::theme::CardBottom, 1.0f, gui::theme::Border);
    const auto* record = selectedDispatch();
    const string heading = record ? caseLabel(record->item.caseID) + " dispatch details" : "Dispatch details";
    gui::Label(heading, 16, gui::theme::PrimaryText, top + sf::Vector2f{14, 10}).render(window, bold);
    if (record)
    {
        const string priority = string(EmergencyManager::getScoreExplanation(record->item.demoCategory)) +
                                "  |  Intake " + to_string(record->item.intakeSequence);
        gui::Label(priority, 14, gui::theme::SecondaryText, top + sf::Vector2f{14, 36}).render(window, regular);
        const string path = record->route.length > 0 ? record->routeText : "No route found at dispatch.";
        const string clipped = gui::draw_utils::fitTextToWidth(regular, path, 14, width - 192.0f);
        gui::Label(clipped, 14, gui::theme::PrimaryText, top + sf::Vector2f{14, 65}).render(window, regular);
    }
    else gui::Label("Select a dispatched case to see its route.", 14, gui::theme::SecondaryText,
                    top + sf::Vector2f{14, 65}).render(window, regular);
    viewRoute_.render(window, regular);
}

void EmergencyScreen::renderPending(sf::RenderTarget& window, const sf::Font& regular, const sf::Font& bold) const
{
    const auto content = gui::layout::getContentAreaRect();
    const auto p = content.position;
    if (emergencies_)
    {
        EmergencyCase root;
        if (emergencies_->peekHighestPriorityCase(root))
        {
            const auto score = p + sf::Vector2f{394, 146};
            const string level = priorityLevel(root.priorityScore);
            gui::StatusBadge(root.priorityScore >= 85 ? gui::BadgeState::Error : gui::BadgeState::Pending,
                             level + " · " + to_string(root.priorityScore) + "/100", score).render(window, bold);
            gui::Label("Next to dispatch  " + caseLabel(root.caseID), 15, gui::theme::PrimaryText,
                       score + sf::Vector2f{157, 3}).render(window, bold);
        }
        else gui::Label("Priority queue is empty", 17, gui::theme::PrimaryText,
                        {p.x + 394, p.y + 153}).render(window, bold);
        gui::Label(to_string(count_) + " / " + to_string(emergencies_->getHeapCapacity()) + " pending",
                   14, gui::theme::SecondaryText, {p.x + 394.0f, p.y + 188.0f}).render(window, regular);
    }
    cases_.render(window, regular);
    const auto heap = p + sf::Vector2f{394, 388};
    const float width = content.size.x - 418;
    gui::draw_utils::drawRoundedRect(window, {heap, {width, 155}}, 9, gui::theme::CardBottom, 1, gui::theme::Border);
    gui::Label("Max Heap · First three levels", 15, gui::theme::WhiteText, heap + sf::Vector2f{14, 9}).render(window, bold);
    EmergencyCase nodes[7];
    const int visible = emergencies_ ? emergencies_->listActiveCases(nodes, 7) : 0;
    const sf::Vector2f points[] = {{width / 2, 48}, {width / 4, 89}, {width * 0.75f, 89},
        {width * 0.125f, 130}, {width * 0.375f, 130}, {width * 0.625f, 130}, {width * 0.875f, 130}};
    for (int i = 1; i < visible; ++i)
        gui::draw_utils::drawSegment(window, heap + points[(i - 1) / 2], heap + points[i], 1.4f, gui::theme::SoftActionIcon);
    for (int i = 0; i < visible; ++i)
    {
        const auto node = heap + points[i];
        gui::draw_utils::drawRoundedRect(window, {node - sf::Vector2f{21, 12}, {42, 24}}, 11,
            i == 0 ? gui::theme::ActiveNavigation : gui::theme::StatusRowBackground, 1, gui::theme::CardBorderHover);
        gui::Label(to_string(nodes[i].priorityScore), 13, gui::theme::WhiteText,
            node - sf::Vector2f{0, 9}, gui::TextAlign::Center).render(window, bold);
    }
    if (visible == 0)
        gui::Label("No pending scores", 14, gui::theme::SecondaryText, heap + sf::Vector2f{14, 53}).render(window, regular);
}

const char* EmergencyScreen::getTitle() const { return "Emergency Simulation Desk"; }
const char* EmergencyScreen::getSubtitle() const { return "Register and dispatch fictional cases by priority"; }
const char* EmergencyScreen::getModuleBadge() const { return "Max Heap"; }

} // namespace medicore
