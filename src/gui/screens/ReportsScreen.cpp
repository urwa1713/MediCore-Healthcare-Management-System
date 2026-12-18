#include "gui/ReportsScreen.hpp"

#include "controllers/AppController.hpp"
#include "gui/components/Card.hpp"
#include "gui/components/DrawUtils.hpp"
#include "gui/components/Label.hpp"
#include "gui/theme/Theme.hpp"
#include "gui/theme/UIConstants.hpp"

#include <chrono>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <memory>
#include <numeric>

using namespace std;

namespace medicore
{
namespace
{
using namespace gui;
int maxInt(int a, int b) { return a > b ? a : b; }
const sf::Color chartColors[] = {{228, 84, 114}, {173, 44, 78}, {249, 159, 181}, {133, 52, 82}, {240, 119, 147}};
constexpr const char* categories[] = {"Routine check", "Minor injury", "Urgent observation", "Acute simulation", "Critical simulation"};
constexpr const char* appointmentLabels[] = {"Waiting", "Served", "Cancelled"};

void bar(sf::RenderTarget& target, sf::Vector2f p, float width, int amount, int maximum, sf::Color color)
{
    draw_utils::drawRoundedRect(target, {p, {width, 6.0f}}, 3.0f, theme::StatusRowHover);
    if (amount > 0)
        draw_utils::drawRoundedRect(target, {p, {width * amount / maximum, 6.0f}}, 3.0f, color);
}

void drawRing(sf::RenderTarget& target, sf::Vector2f center, const int* counts, int total)
{
    constexpr float turn = 6.2831853f;
    sf::VertexArray ring(sf::PrimitiveType::Triangles);
    float start = -turn / 4.0f;
    for (int i = 0; i < (total == 0 ? 1 : 5); ++i)
    {
        const float span = total == 0 ? turn : turn * counts[i] / total;
        if (span <= 0.0f) continue;
        const sf::Color color = total == 0 ? theme::StatusRowHover : chartColors[i];
        constexpr int segments = 48;
        for (int j = 0; j < segments; ++j)
        {
            const float a = start + span * j / segments;
            const float b = start + span * (j + 1) / segments;
            const sf::Vector2f left{std::cos(a), std::sin(a)};
            const sf::Vector2f right{std::cos(b), std::sin(b)};
            ring.append({center + left * 65.0f, color});
            ring.append({center + right * 65.0f, color});
            ring.append({center + left * 42.0f, color});
            ring.append({center + left * 42.0f, color});
            ring.append({center + right * 65.0f, color});
            ring.append({center + right * 42.0f, color});
        }
        start += span;
    }
    target.draw(ring);
}
}

ReportsScreen::ReportsScreen()
{
    const auto c = gui::layout::getContentAreaRect();
    export_ = gui::Button({{c.position.x + c.size.x - 158.0f, c.position.y}, {158.0f, 38.0f}}, "Export Report");
}

void ReportsScreen::bindBackend(AppController& controller) { controller_ = &controller; }

void ReportsScreen::onEnter()
{
    if (!controller_) return;
    patients_ = controller_->patients().getPatientCount();
    auto& appointments = controller_->appointments();
    appointments_[0] = appointments.getQueuedCount();
    appointments_[1] = appointments.countHistory(AppointmentStatus::Served);
    appointments_[2] = appointments.countHistory(AppointmentStatus::Cancelled);

    auto& emergencies = controller_->emergencies();
    const int active = emergencies.getActiveCaseCount();
    std::unique_ptr<EmergencyCase[]> cases(new EmergencyCase[active]);
    for (int& value : caseTypes_) value = 0;
    const int caseCount = emergencies.listActiveCases(cases.get(), active);
    for (int i = 0; i < caseCount; ++i) ++caseTypes_[static_cast<int>(cases[i].demoCategory)];

    auto& doctors = controller_->doctors();
    doctors_ = doctors.getDoctorCount();
    std::unique_ptr<DoctorRecord[]> records(new DoctorRecord[doctors_]);
    for (int& value : staffing_) value = 0;
    const int doctorCount = doctors.listDoctors(records.get(), doctors_);
    for (int i = 0; i < doctorCount; ++i) ++staffing_[records[i].departmentID];
    departmentCount_ = controller_->departments().collectDepartments(departments_, DepartmentGraph::MAX_DEPARTMENTS);
    for (int i = 1; i < departmentCount_; ++i)
    {
        const Department key = departments_[i];
        int j = i - 1;
        while (j >= 0 && staffing_[departments_[j].departmentID] < staffing_[key.departmentID])
        {
            departments_[j + 1] = departments_[j];
            --j;
        }
        departments_[j + 1] = key;
    }
}

int ReportsScreen::emergencyCount() const { return std::accumulate(caseTypes_, caseTypes_ + 5, 0); }

void ReportsScreen::handleEvent(const sf::Event& event)
{
    if (controller_ && export_.handleEvent(event)) exportReport();
}

void ReportsScreen::exportReport()
{
    const auto stamp = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::system_clock::now().time_since_epoch()).count();
    const string filename = "medicore-report-" + to_string(stamp) + ".csv";
    const auto path = std::filesystem::u8path(controller_->files().getDataDirectory()) / filename;
    std::ofstream out(path, std::ios::binary);
    out << "Metric,Count\nPatients," << patients_ << "\nRegistered doctors," << doctors_ << '\n';
    for (int i = 0; i < 3; ++i) out << appointmentLabels[i] << " appointments," << appointments_[i] << '\n';
    for (int i = 0; i < 5; ++i) out << categories[i] << " (simulated)," << caseTypes_[i] << '\n';
    for (int i = 0; i < departmentCount_; ++i)
        out << FileManager::escapeCsvField(departments_[i].name + " doctors") << ',' << staffing_[departments_[i].departmentID] << '\n';
    out.close();
    exportSucceeded_ = static_cast<bool>(out);
    exportFeedback_ = exportSucceeded_ ? "Saved in the app data folder: " + filename : "The report could not be saved.";
}

void ReportsScreen::render(sf::RenderWindow& window, const sf::Font& regular, const sf::Font& bold) const
{
    renderToTarget(window, regular, bold);
}

void ReportsScreen::renderToTarget(sf::RenderTarget& target, const sf::Font& regular, const sf::Font& bold) const
{
    const auto c = gui::layout::getContentAreaRect();
    const auto p = c.position;
    // Four equal cards have three gaps between them.
    const float cardWidth = (c.size.x - 3 * layout::CardSpacing) / 4.0f;
    const char* kpis[] = {"Patients", "Registered Doctors", "Waiting Appointments", "Pending Simulated Cases"};
    const int values[] = {patients_, doctors_, appointments_[0], emergencyCount()};
    Label("All recorded activity", 15, theme::SecondaryText, p + sf::Vector2f{0.0f, 9.0f}).render(target, regular);
    Label(exportFeedback_, 14, exportSucceeded_ ? theme::SuccessText : theme::ErrorText,
          p + sf::Vector2f{185.0f, 10.0f}).render(target, regular);
    export_.render(target, bold);

    for (int i = 0; i < 4; ++i)
    {
        const auto top = p + sf::Vector2f{i * (cardWidth + layout::CardSpacing), 54.0f};
        const sf::FloatRect tile(top, {cardWidth, 90.0f});
        const bool hovered = draw_utils::pointerOver(target, tile);
        if (hovered) draw_utils::drawHoverHalo(target, tile, 11);
        draw_utils::drawGlassPanel(target, tile, 11,
            i == 3 ? theme::ErrorBackground : theme::CardTop, theme::CardBottom,
            hovered ? theme::SoftActionIcon : theme::Border);
        Label(kpis[i], 14, theme::SecondaryText, top + sf::Vector2f{19.0f, 12.0f}).render(target, regular);
        Label(to_string(values[i]), 30, i == 3 ? theme::SoftActionIcon : theme::PrimaryText,
              top + sf::Vector2f{19.0f, 37.0f}).render(target, bold);
    }

    const float leftWidth = 570.0f;
    const float rightWidth = c.size.x - leftWidth - 16.0f;
    const auto activity = p + sf::Vector2f{0.0f, 160.0f};
    const auto emergency = activity + sf::Vector2f{leftWidth + 16.0f, 0.0f};
    const auto staffing = p + sf::Vector2f{0.0f, 393.0f};
    const auto notes = staffing + sf::Vector2f{leftWidth + 16.0f, 0.0f};
    Card({activity, {leftWidth, 217.0f}}, "Appointment Status").render(target, bold, regular);
    Card({emergency, {rightWidth, 217.0f}}, "Emergencies by Demo Category").render(target, bold, regular);
    Card({staffing, {leftWidth, 209.0f}}, "Department Staffing").render(target, bold, regular);
    Card({notes, {rightWidth, 209.0f}}, "Key Insights").render(target, bold, regular);

    const int mostAppointments = maxInt(maxInt(1, appointments_[0]), maxInt(appointments_[1], appointments_[2]));
    for (int i = 0; i < 3; ++i)
    {
        const auto row = activity + sf::Vector2f{24.0f, 70.0f + i * 44.0f};
        Label(appointmentLabels[i], 14, theme::SecondaryText, row).render(target, regular);
        Label(to_string(appointments_[i]), 14, theme::PrimaryText, row + sf::Vector2f{522.0f, 0.0f},
              TextAlign::Right).render(target, bold);
        bar(target, row + sf::Vector2f{0.0f, 23.0f}, 522.0f, appointments_[i], mostAppointments, chartColors[i]);
    }

    const auto center = emergency + sf::Vector2f{94.0f, 134.0f};
    drawRing(target, center, caseTypes_, emergencyCount());
    Label(to_string(emergencyCount()), 25, theme::PrimaryText, center - sf::Vector2f{0.0f, 24.0f},
          TextAlign::Center).render(target, bold);
    Label("Pending", 12, theme::SecondaryText, center + sf::Vector2f{0.0f, 9.0f}, TextAlign::Center).render(target, regular);
    for (int i = 0; i < 5; ++i)
    {
        const auto row = emergency + sf::Vector2f{181.0f, 70.0f + i * 25.0f};
        draw_utils::drawRoundedRect(target, {{row.x, row.y + 5.0f}, {8.0f, 8.0f}}, 4.0f, chartColors[i]);
        Label(categories[i], 13, theme::SecondaryText, row + sf::Vector2f{17.0f, 0.0f}).render(target, regular);
        Label(to_string(caseTypes_[i]), 13, theme::PrimaryText,
              {emergency.x + rightWidth - 24.0f, row.y}, TextAlign::Right).render(target, bold);
    }

    const int maximum = departmentCount_ == 0 ? 1 : maxInt(1, staffing_[departments_[0].departmentID]);
    if (doctors_ == 0)
        Label("No doctors are assigned to departments yet.", 15, theme::SecondaryText,
              staffing + sf::Vector2f{24.0f, 69.0f}).render(target, regular);
    else
    {
        for (int i = 0; i < departmentCount_ && i < 5; ++i)
        {
            const auto& department = departments_[i];
            const auto row = staffing + sf::Vector2f{24.0f, 70.0f + i * 25.0f};
            const auto name = draw_utils::fitTextToWidth(regular, department.name, 13, 154.0f);
            Label(name, 13, theme::SecondaryText, row).render(target, regular);
            bar(target, row + sf::Vector2f{162.0f, 8.0f}, 312.0f, staffing_[department.departmentID], maximum, chartColors[i]);
            Label(to_string(staffing_[department.departmentID]), 13, theme::PrimaryText,
                  row + sf::Vector2f{522.0f, 0.0f}, TextAlign::Right).render(target, bold);
        }
    }

    int leadCat = 0;
    for (int i = 1; i < 5; ++i)
    {
        if (caseTypes_[i] > caseTypes_[leadCat]) leadCat = i;
    }
    const string explanations[] = {
        to_string(appointments_[0]) + " waiting, " + to_string(appointments_[1]) + " served.",
        caseTypes_[leadCat] == 0 ? "No pending simulated emergency cases." :
            string(categories[leadCat]) + " is a leading pending category.",
        doctors_ == 0 || departmentCount_ == 0 ? "No registered doctor assignments." :
            departments_[0].name + " has " + to_string(staffing_[departments_[0].departmentID]) + " assigned doctor(s).",
        "Date trends and wait times are unavailable."
    };
    for (int i = 0; i < 4; ++i)
    {
        const auto row = notes + sf::Vector2f{24, 70.0f + i * 29};
        draw_utils::drawRoundedRect(target, {row + sf::Vector2f{0, 6}, {7, 7}}, 4, theme::AccentRose);
        const auto line = draw_utils::fitTextToWidth(regular, explanations[i], 14, rightWidth - 64.0f);
        Label(line, 14, theme::SecondaryText, row + sf::Vector2f{15, 0}).render(target, regular);
    }
}

const char* ReportsScreen::getTitle() const { return "Reports & Analytics"; }
const char* ReportsScreen::getSubtitle() const { return "Review activity and workload from current records"; }
const char* ReportsScreen::getModuleBadge() const { return ""; }

} // namespace medicore
