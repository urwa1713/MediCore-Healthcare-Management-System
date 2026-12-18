#include "gui/DsaMonitorScreen.hpp"

#include "gui/components/Card.hpp"
#include "gui/components/DrawUtils.hpp"
#include "gui/components/Label.hpp"
#include "gui/theme/Theme.hpp"
#include "gui/theme/UIConstants.hpp"

#include <charconv>

using namespace std;

namespace medicore
{
namespace
{
using namespace gui;
float minFloat(float a, float b) { return a < b ? a : b; }
constexpr const char* tabNames[] = {"AVL Tree", "Hash Table", "Circular Queue", "Max Heap", "Graph BFS"};
constexpr const char* complexity[] = {"Insert / remove / find: O(log n)", "Average find: O(1 + load factor)",
                                       "Enqueue / serve next: O(1)", "Insert / extract max: O(log n)",
                                       "BFS with adjacency matrix: O(V²)"};
constexpr float mainWidth = 704.0f;

bool readNumber(const string& text, int& value)
{
    const char* end = text.data() + text.size();
    const auto result = std::from_chars(text.data(), end, value);
    return result.ec == std::errc{} && result.ptr == end && value >= 0;
}

sf::Vector2f treePoint(int index, sf::FloatRect area)
{
    // Each new tree level has twice as many possible positions.
    int level = 0;
    int start = 0;
    int count = 1;
    while (index >= start + count)
    {
        start += count;
        count *= 2;
        ++level;
    }
    return area.position + sf::Vector2f{area.size.x * ((index - start + 0.5f) / count), 34.0f + level * 79.0f};
}

void node(sf::RenderTarget& target, const sf::Font& font, sf::Vector2f center,
          const string& label, bool selected, float width = 72.0f)
{
    draw_utils::drawRoundedRect(target, {{center.x - width / 2.0f, center.y - 15.0f}, {width, 30.0f}},
        13.0f, selected ? theme::ActiveNavigation : theme::StatusRowBackground,
        1.0f, selected ? theme::AccentRose : theme::CardBorderHover);
    const auto clipped = draw_utils::fitTextToWidth(font, label, 13, width - 10.0f);
    Label(clipped, 13, theme::PrimaryText, {center.x, center.y - 9.0f}, TextAlign::Center).render(target, font);
}
}

DsaMonitorScreen::DsaMonitorScreen()
{
    const auto c = gui::layout::getContentAreaRect();
    const auto p = c.position;
    const float width = (c.size.x - 24.0f) / 5.0f;
    for (int i = 0; i < TabCount; ++i)
        tabs_[i] = gui::Button({p + sf::Vector2f{4 + i * (width + 4), 4}, {width, 40}}, tabNames[i]);
    const float x = p.x + mainWidth + 16.0f + 24.0f;
    const float controls = c.size.x - mainWidth - 64.0f;
    const float half = (controls - 10.0f) / 2.0f;
    mode_ = gui::Button({{x, p.y + 130.0f}, {controls, 38.0f}}, "Switch to Demo Mode", gui::ButtonVariant::Outline);
    first_ = gui::TextInput({{x, p.y + 207.0f}, {controls, 36.0f}}, "Value");
    second_ = gui::TextInput({{x, p.y + 279.0f}, {controls, 36.0f}}, "Destination department ID");
    first_.setNumericOnly(true);
    second_.setNumericOnly(true);
    first_.setMaxLength(10);
    second_.setMaxLength(10);
    primary_ = gui::Button({{x, p.y + 331.0f}, {controls, 40.0f}}, "Insert");
    secondary_ = gui::Button({{x, p.y + 381.0f}, {half, 36.0f}}, "Remove", gui::ButtonVariant::SoftAction);
    tertiary_ = gui::Button({{x + half + 10.0f, p.y + 381.0f}, {half, 36.0f}}, "Find", gui::ButtonVariant::Outline);
    play_ = gui::Button({{x, p.y + 381.0f}, {half, 36.0f}}, "Play", gui::ButtonVariant::SoftAction);
    step_ = gui::Button({{x + half + 10.0f, p.y + 381.0f}, {half, 36.0f}}, "Step Forward", gui::ButtonVariant::Outline);
    reset_ = gui::Button({{x, p.y + 427.0f}, {controls, 36.0f}}, "Reset Demo", gui::ButtonVariant::Outline);
    seedDemo();
    configure();
}

void DsaMonitorScreen::bindBackend(AppController& controller)
{
    live_ = &controller;
    trace_ = {};
    graphLength_ = visited_ = 0;
    playing_ = false;
}

AppController& DsaMonitorScreen::state() { return demoMode_ || !live_ ? demo_ : *live_; }

void DsaMonitorScreen::seedDemo()
{
    demo_.patients().clear();
    demo_.doctors().clear();
    demo_.appointments().clear();
    demo_.emergencies().clear();
    demo_.seedDefaultDepartments();
    for (const int id : {30, 20, 40, 10, 25, 35, 50})
        demo_.patients().addPatient({id, "Demo patient " + to_string(id), 24, "", ""});
    for (const int id : {102, 112, 132})
        demo_.doctors().addDoctor({id, "Demo doctor " + to_string(id), "Demo specialty", 0});
    Appointment appointment;
    for (const int id : {10, 20, 30}) demo_.appointments().enqueueAppointment(id, appointment);
    EmergencyCase item;
    demo_.emergencies().addSimulationCase(10, DemoEmergencyCategory::MinorInjury, 0, item);
    demo_.emergencies().addSimulationCase(20, DemoEmergencyCategory::AcuteSimulation, 3, item);
    demo_.emergencies().addSimulationCase(30, DemoEmergencyCategory::UrgentObservation, 5, item);
}

void DsaMonitorScreen::configure()
{
    for (int i = 0; i < TabCount; ++i)
        tabs_[i].setVariant(i == active_ ? gui::ButtonVariant::Primary : gui::ButtonVariant::SoftAction);
    const bool routing = active_ == Graph;
    const bool keyed = active_ == Avl || active_ == Hash;
    // Only BFS needs the second field. Keep buttons close to the last visible input.
    const auto c = gui::layout::getContentAreaRect();
    const float top = c.position.y;
    const float actionY = routing ? 331.0f : 263.0f;
    auto primaryBounds = primary_.getBounds();
    primaryBounds.position.y = top + actionY;
    primary_.setBounds(primaryBounds);
    auto secondaryBounds = secondary_.getBounds();
    secondaryBounds.position.y = top + actionY + 50;
    secondary_.setBounds(secondaryBounds);
    auto tertiaryBounds = tertiary_.getBounds();
    tertiaryBounds.position.y = top + actionY + 50;
    tertiary_.setBounds(tertiaryBounds);
    auto resetBounds = reset_.getBounds();
    resetBounds.position.y = top + actionY + 96;
    reset_.setBounds(resetBounds);
    const char* labels[] = {"Patient ID", "Doctor ID", "Demo patient ID", "Category (0-4)", "Start department ID"};
    const char* hints[] = {"e.g. 5", "e.g. 142", "Existing demo patient ID", "0 = routine, 4 = critical", "e.g. 0"};
    first_.clear();
    second_.clear();
    first_.setLabel(labels[active_]);
    first_.setPlaceholder(hints[active_]);
    second_.setPlaceholder("e.g. 3");
    first_.setEnabled(routing || keyed || demoMode_);
    reset_.setEnabled(demoMode_);
    primary_.setEnabled(routing || demoMode_);
    secondary_.setEnabled(demoMode_);
    mode_.setLabel(demoMode_ ? "Switch to Live Records" : "Switch to Demo Mode");
    primary_.setLabel(routing ? "Run BFS" : (active_ == Queue ? "Enqueue" : "Insert"));
    secondary_.setLabel(active_ == Heap ? "Extract Max" : (active_ == Queue ? "Serve Next" : "Remove"));
    playing_ = false;
    timer_ = 0.0f;
    visited_ = graphLength_ = 0;
    trace_ = {};
    bucket_ = 2;
    message_ = demoMode_ ? "Demo changes stay in memory." : "Live records are read-only.";
    detail_.clear();
    refresh();
}

void DsaMonitorScreen::onEnter() { refresh(); }
void DsaMonitorScreen::onExit()
{
    first_.setFocused(false);
    second_.setFocused(false);
    playing_ = false;
}

void DsaMonitorScreen::refresh(bool animate)
{
    for (int i = 0; i < nodeLimit; ++i)
    {
        previousNodes_[i] = nodes_[i];
        nodes_[i].clear();
    }
    motion_ = animate ? 0.0f : 1.0f;
    // Demo mode reads from the separate sample controller. Live records stay read-only.
    auto& data = state();
    displayedGraph_ = &data.departments();
    switch (active_)
    {
    case Avl:
    {
        int ids[nodeLimit];
        data.patients().snapshotTree(ids, nodeLimit);
        for (int i = 0; i < nodeLimit; ++i)
            if (ids[i] != 0) nodes_[i] = to_string(ids[i]);
        stats_ = to_string(data.patients().getPatientCount()) + " nodes | Height " +
                 to_string(data.patients().getTreeHeight()) + " | Top four levels";
        break;
    }
    case Hash:
    {
        const int buckets = data.doctors().getBucketCount();
        bucket_ %= buckets;
        DoctorRecord entries[nodeLimit];
        const int count = data.doctors().getBucketEntries(bucket_, entries, nodeLimit);
        for (int i = 0; i < count; ++i) nodes_[i] = to_string(entries[i].doctorID);
        stats_ = to_string(data.doctors().getDoctorCount()) + " doctors | " + to_string(buckets) +
                 " buckets | Showing bucket " + to_string(bucket_);
        break;
    }
    case Queue:
    {
        Appointment items[nodeLimit];
        const int count = data.appointments().listQueuedAppointments(items, nodeLimit);
        for (int i = 0; i < count; ++i) nodes_[i] = AppointmentManager::formatDisplayID(items[i].appointmentID);
        const int size = data.appointments().getQueuedCount();
        queueRearVisible_ = size == count;
        stats_ = to_string(size) + " / " + to_string(data.appointments().getQueueCapacity()) + " waiting";
        if (size > nodeLimit) stats_ += " | First 15 shown";
        break;
    }
    case Heap:
    {
        EmergencyCase items[nodeLimit];
        const int count = data.emergencies().listActiveCases(items, nodeLimit);
        for (int i = 0; i < count; ++i)
            nodes_[i] = "E-" + to_string(items[i].caseID) + " / " + to_string(items[i].priorityScore);
        stats_ = to_string(data.emergencies().getActiveCaseCount()) + " pending cases | Node label: case / score";
        break;
    }
    case Graph:
        stats_ = to_string(data.departments().departmentCount()) + " departments";
        break;
    default: break;
    }
}

void DsaMonitorScreen::runOperation(int action)
{
    auto& data = state();
    int id = 0;
    detail_.clear();
    const bool needsValue = active_ == Graph || active_ == Avl || active_ == Hash || action == 0;
    if (needsValue && !readNumber(first_.getText(), id))
    {
        message_ = "Enter a valid number.";
        return;
    }
    if (active_ == Graph)
    {
        int destination = 0;
        auto& graph = data.departments();
        if (!readNumber(second_.getText(), destination) ||
            !graph.isValidDepartment(id) || !graph.isValidDepartment(destination))
        {
            message_ = "Enter two registered department IDs.";
            return;
        }
        int parent[DepartmentGraph::MAX_DEPARTMENTS];
        const bool found = graph.BFS(id, destination, parent, DepartmentGraph::MAX_DEPARTMENTS, &trace_);
        graphLength_ = found ? graph.reconstructPath(id, destination, parent, graphPath_, DepartmentGraph::MAX_DEPARTMENTS) : 0;
        visited_ = 0;
        timer_ = 0.0f;
        playing_ = true;
        message_ = found ? "Shortest route: " + to_string(graphLength_ - 1) + " hop(s)." : "No route was found.";
        detail_ = to_string(trace_.count) + " BFS visits recorded.";
        return;
    }
    if (!demoMode_ && action != 2) return;
    switch (active_)
    {
    case Avl:
    {
        auto& patients = data.patients();
        if (action == 2) message_ = patients.patientExists(id) ? "Found patient ID " + to_string(id) + "." : "Patient ID was not found.";
        else
        {
            const bool changed = action == 0 ? patients.addPatient({id, "Demo patient", 24, "", ""}) : patients.removePatient(id);
            message_ = changed ? (action == 0 ? "Demo patient inserted." : "Demo patient removed.") : patients.getLastError();
            if (changed) detail_ = to_string(patients.getLastTreeRotationCount()) + " actual AVL rotation(s).";
        }
        break;
    }
    case Hash:
    {
        auto& doctors = data.doctors();
        bucket_ = id % doctors.getBucketCount();
        if (action == 2) message_ = doctors.doctorExists(id) ? "Doctor found in bucket " + to_string(bucket_) + "." :
                                                                 "No matching ID in bucket " + to_string(bucket_) + ".";
        else
        {
            const bool changed = action == 0 ? doctors.addDoctor({id, "Demo doctor", "Demo specialty", 0}) : doctors.removeDoctor(id);
            message_ = changed ? (action == 0 ? "Demo doctor inserted." : "Demo doctor removed.") : doctors.getLastError();
        }
        detail_ = to_string(id) + " % " + to_string(doctors.getBucketCount()) + " = " + to_string(bucket_) + ".";
        break;
    }
    case Queue:
    {
        auto& appointments = data.appointments();
        Appointment item;
        const bool changed = action == 0 ? appointments.enqueueAppointment(id, item) : appointments.callNextAppointment(item);
        message_ = changed ? AppointmentManager::formatDisplayID(item.appointmentID) +
            (action == 0 ? " joined the rear." : " was served from the front.") : appointments.getLastError();
        break;
    }
    case Heap:
    {
        auto& emergencies = data.emergencies();
        EmergencyCase item;
        if (action == 0 && id > 4)
        {
            message_ = "Choose a simulation category from 0 to 4.";
            break;
        }
        const bool changed = action == 0 ? emergencies.addSimulationCase(10, static_cast<DemoEmergencyCategory>(id), 0, item)
                                         : emergencies.dispatchNextCase(item);
        message_ = changed ? "E-" + to_string(item.caseID) + (action == 0 ? " inserted." : " extracted.") : emergencies.getLastError();
        if (changed) detail_ = to_string(emergencies.getLastHeapSwapCount()) + " parent-child swap(s).";
        break;
    }
    default: break;
    }
    refresh(active_ == Avl || active_ == Heap);
}

void DsaMonitorScreen::handleEvent(const sf::Event& event)
{
    for (int i = 0; i < TabCount; ++i)
    {
        if (tabs_[i].handleEvent(event))
        {
            active_ = static_cast<Structure>(i);
            configure();
            return;
        }
    }
    if (mode_.handleEvent(event))
    {
        demoMode_ = !demoMode_;
        configure();
        return;
    }
    if (reset_.handleEvent(event))
    {
        seedDemo();
        configure();
        message_ = "Demo data reset.";
        return;
    }
    first_.handleEvent(event);
    if (active_ == Graph)
    {
        second_.handleEvent(event);
        if (step_.handleEvent(event) && visited_ < trace_.count)
        {
            playing_ = false;
            ++visited_;
        }
        if (play_.handleEvent(event) && trace_.count > 0)
        {
            if (visited_ == trace_.count) visited_ = 0;
            playing_ = !playing_;
            timer_ = 0.0f;
        }
    }
    else
    {
        if (secondary_.handleEvent(event)) runOperation(1);
        if ((active_ == Avl || active_ == Hash) && tertiary_.handleEvent(event)) runOperation(2);
    }
    if (primary_.handleEvent(event)) runOperation(0);
}

void DsaMonitorScreen::update(float delta)
{
    first_.update(delta);
    second_.update(delta);
    motion_ = minFloat(1.0f, motion_ + delta * 3.0f);
    if (playing_)
    {
        timer_ += delta;
        if (timer_ >= 0.40f)
        {
            timer_ = 0.0f;
            ++visited_;
            if (visited_ >= trace_.count) playing_ = false;
        }
    }
    play_.setLabel(playing_ ? "Pause" : "Play");
}

void DsaMonitorScreen::drawStructure(sf::RenderTarget& target, const sf::Font& font, sf::FloatRect area) const
{
    if (active_ == Graph)
    {
        if (!displayedGraph_) return;
        const auto& graph = *displayedGraph_;
        const auto position = [area](int id)
        {
            return area.position + sf::Vector2f{area.size.x * (0.07f + 0.123f * (id % 8)), 60.0f + 68.0f * (id / 8)};
        };
        for (int i = 0; i < DepartmentGraph::MAX_DEPARTMENTS; ++i)
            for (int j = i + 1; j < DepartmentGraph::MAX_DEPARTMENTS; ++j)
                if (graph.hasEdge(i, j) || graph.hasEdge(j, i))
                    draw_utils::drawSegment(target, position(i), position(j), 1.4f, theme::CardBorderHover);
        if (visited_ == trace_.count)
            for (int i = 1; i < graphLength_; ++i)
                draw_utils::drawSegment(target, position(graphPath_[i - 1]), position(graphPath_[i]), 4.0f, theme::AccentRose);
        for (int i = 0; i < DepartmentGraph::MAX_DEPARTMENTS; ++i)
        {
            if (!graph.isValidDepartment(i)) continue;
            bool seen = false;
            for (int j = 0; j < visited_; ++j)
                if (trace_.order[j] == i) seen = true;
            node(target, font, position(i), to_string(i), seen, 47.0f);
        }
        return;
    }
    if (nodes_[0].empty())
    {
        Label("No entries in this view.", 16, theme::SecondaryText, area.position + sf::Vector2f{0.0f, 32.0f}).render(target, font);
        return;
    }
    if (active_ == Queue || active_ == Hash)
    {
        int visible = 0;
        for (; visible < nodeLimit && !nodes_[visible].empty(); ++visible) {}
        for (int i = 0; i < visible; ++i)
        {
            const auto center = area.position + sf::Vector2f{48.0f + 92.0f * (i % 7), 70.0f + (i / 7) * 78.0f};
            if (i % 7 != 0)
                draw_utils::drawSegment(target, center - sf::Vector2f{92.0f, 0.0f}, center, 2.0f, theme::SoftActionIcon);
            node(target, font, center, nodes_[i], i == 0, 70.0f);
            if (active_ == Queue && i == 0)
                Label("Front", 12, theme::SecondaryText, center + sf::Vector2f{0.0f, 22.0f}, TextAlign::Center).render(target, font);
            if (active_ == Queue && queueRearVisible_ && i == visible - 1 && i != 0)
                Label("Rear", 12, theme::SecondaryText, center + sf::Vector2f{0.0f, 22.0f}, TextAlign::Center).render(target, font);
        }
        return;
    }
    sf::Vector2f points[nodeLimit];
    for (int i = 0; i < nodeLimit; ++i)
    {
        points[i] = treePoint(i, area);
        if (nodes_[i].empty() || motion_ >= 1.0f) continue;
        for (int j = 0; j < nodeLimit; ++j)
        {
            if (previousNodes_[j] != nodes_[i]) continue;
            const auto from = treePoint(j, area);
            points[i] = from + (points[i] - from) * motion_;
            break;
        }
    }
    for (int i = 1; i < nodeLimit; ++i)
        if (!nodes_[i].empty())
            draw_utils::drawSegment(target, points[(i - 1) / 2], points[i], 1.6f, theme::SoftActionIcon);
    for (int i = 0; i < nodeLimit; ++i)
        if (!nodes_[i].empty()) node(target, font, points[i], nodes_[i], i == 0);
}

void DsaMonitorScreen::render(sf::RenderWindow& window, const sf::Font& regular, const sf::Font& bold) const
{
    renderToTarget(window, regular, bold);
}

void DsaMonitorScreen::renderToTarget(sf::RenderTarget& target, const sf::Font& regular, const sf::Font& bold) const
{
    const auto content = gui::layout::getContentAreaRect();
    const auto p = content.position;
    const float side = content.size.x - mainWidth - 16.0f;
    const auto right = p + sf::Vector2f{mainWidth + 16.0f, 60.0f};
    draw_utils::drawRoundedRect(target, {p, {content.size.x, 48}}, 11,
        theme::HeaderBackground, 1, theme::Border);
    for (const auto& tab : tabs_) tab.render(target, bold);
    Card({p + sf::Vector2f{0.0f, 60.0f}, {mainWidth, 440.0f}},
         string(tabNames[active_]) + (demoMode_ ? " · Demo" : " · Live Records")).render(target, bold, regular);
    Card({p + sf::Vector2f{0.0f, 516.0f}, {mainWidth, 86.0f}}).render(target, bold, regular);
    const float operationsHeight = active_ == Graph ? 414.0f : 346.0f;
    Card({right, {side, operationsHeight}}, "Operations").render(target, bold, regular);
    const auto outcome = right + sf::Vector2f{0, operationsHeight + 16};
    Card({outcome, {side, 112.0f}}, "Operation Result").render(target, bold, regular);

    drawStructure(target, bold, {p + sf::Vector2f{24.0f, 135.0f}, {mainWidth - 48.0f, 330.0f}});
    Label(stats_, 16, theme::PrimaryText, p + sf::Vector2f{24.0f, 532.0f}).render(target, bold);
    Label(complexity[active_], 14, theme::SecondaryText, p + sf::Vector2f{24.0f, 560.0f}).render(target, regular);
    mode_.render(target, regular);
    first_.render(target, regular);
    if (active_ == Graph)
    {
        second_.render(target, regular);
        play_.render(target, regular);
        step_.render(target, regular);
        Label("BFS visits shown: " + to_string(visited_) + " / " + to_string(trace_.count),
              14, theme::SecondaryText, p + sf::Vector2f{24.0f, 468.0f}).render(target, regular);
    }
    else
    {
        secondary_.render(target, regular);
        if (active_ == Avl || active_ == Hash) tertiary_.render(target, regular);
    }
    primary_.render(target, bold);
    reset_.render(target, regular);

    const auto result = draw_utils::fitTextToWidth(regular, message_, 14, side - 48.0f);
    Label(result, 14, theme::PrimaryText, outcome + sf::Vector2f{24, 64}).render(target, regular);
    const auto detail = draw_utils::fitTextToWidth(regular, detail_, 13, side - 48.0f);
    Label(detail, 13, theme::SoftActionIcon, outcome + sf::Vector2f{24, 87}).render(target, regular);
}

const char* DsaMonitorScreen::getTitle() const { return "DSA Monitor"; }
const char* DsaMonitorScreen::getSubtitle() const { return "Explore live structures or run operations with demo data"; }
const char* DsaMonitorScreen::getModuleBadge() const { return ""; }

} // namespace medicore
