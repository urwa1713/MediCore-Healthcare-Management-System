#include "gui/DashboardScreen.hpp"

#include "gui/components/Card.hpp"
#include "gui/components/DrawUtils.hpp"
#include "gui/components/IconRenderer.hpp"
#include "gui/components/Label.hpp"
#include "gui/theme/Theme.hpp"
#include "gui/theme/UIConstants.hpp"

#include <SFML/Graphics/CircleShape.hpp>
#include <SFML/Graphics/Image.hpp>
#include <SFML/Graphics/Sprite.hpp>
#include <cstdint>
#include <SFML/Graphics/VertexArray.hpp>
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <iostream>
#include <iterator>

using namespace std;

namespace medicore
{
namespace
{

// The four live counts share the same height as the artwork.
constexpr float heroHeight = 354.0f;
constexpr float summaryWidth = 320.0f;
constexpr float gap = gui::layout::CardSpacing;
constexpr float panelHeight = 202.0f;

constexpr const char* actionLabels[] = {"Register Patient", "Doctor Directory", "Appointment Queue", "Department Routing"};
constexpr ScreenId actionTargets[] = {ScreenId::Patients, ScreenId::Doctors, ScreenId::Appointments, ScreenId::DepartmentRouting};

sf::FloatRect heroBounds()
{
    const auto content = gui::layout::getContentAreaRect();
    return {content.position, {content.size.x - summaryWidth - gap, heroHeight}};
}

sf::FloatRect panelBounds(int index)
{
    const auto content = gui::layout::getContentAreaRect();
    const float width = (content.size.x - 2.0f * gap) / 3.0f;
    return {{content.position.x + index * (width + gap), content.position.y + heroHeight + gap},
            {width, panelHeight}};
}

sf::Image blurPass(const sf::Image& input, bool horizontal)
{
    constexpr int radius = 7;
    const auto size = sf::Vector2i(input.getSize());
    sf::Image output(input.getSize());
    for (int y = 0; y < size.y; ++y)
        for (int x = 0; x < size.x; ++x)
        {
            int red = 0, green = 0, blue = 0, weightSum = 0;
            for (int offset = -radius; offset <= radius; ++offset)
            {
                const int px = clamp(x + (horizontal ? offset : 0), 0, size.x - 1);
                const int py = clamp(y + (horizontal ? 0 : offset), 0, size.y - 1);
                const auto sample = input.getPixel(sf::Vector2u(px, py));
                const int weight = radius + 1 - abs(offset);
                red += weight * sample.r;
                green += weight * sample.g;
                blue += weight * sample.b;
                weightSum += weight;
            }
            output.setPixel(sf::Vector2u(x, y), {static_cast<uint8_t>(red / weightSum),
                static_cast<uint8_t>(green / weightSum), static_cast<uint8_t>(blue / weightSum)});
        }
    return output;
}

sf::Image makeBlurredBackdrop(const sf::Image& source)
{
    constexpr sf::Vector2u size{256, 144};
    sf::Image backdrop(size);
    const auto sourceSize = source.getSize();
    // Expand the lighting from the artwork. The sampled area ends before the
    // body and above the hand, so there is only one hologram in the finished UI.
    for (unsigned int y = 0; y < size.y; ++y)
        for (unsigned int x = 0; x < size.x; ++x)
        {
            const float u = static_cast<float>(x) / (size.x - 1);
            const float v = static_cast<float>(y) / (size.y - 1);
            const float sourceX = u < 0.62f ? 0.06f + 0.54f * (u / 0.62f)
                                            : 0.60f - 0.23f * ((u - 0.62f) / 0.38f);
            const float sourceY = 0.04f + 0.63f * v;
            backdrop.setPixel({x, y}, source.getPixel({
                static_cast<unsigned int>(sourceX * (sourceSize.x - 1)),
                static_cast<unsigned int>(sourceY * (sourceSize.y - 1))
            }));
        }
    return blurPass(blurPass(backdrop, true), false);
}

// The texture coordinates and positions share the same fractions so the
// original body keeps its dimensions and placement while the edges fade.
void drawHeroArtwork(sf::RenderTarget& target, const sf::Texture& artwork, sf::FloatRect bounds)
{
    const auto pixels = sf::Vector2f(artwork.getSize());
    const float x[] = {0.28f, 0.40f, 0.50f, 0.60f, 0.88f, 0.95f, 1.0f};
    const float y[] = {0.0f, 0.045f, 0.11f, 0.89f, 0.95f, 1.0f};
    const float horizontalOpacity[] = {0.0f, 0.03f, 0.28f, 1.0f, 1.0f, 0.64f, 0.0f};
    const float verticalOpacity[] = {0.0f, 0.42f, 1.0f, 1.0f, 0.55f, 0.0f};
    const auto vertex = [&](int col, int row)
    {
        return sf::Vertex{
            bounds.position + sf::Vector2f{x[col] * bounds.size.x, y[row] * bounds.size.y},
            sf::Color(255, 255, 255, static_cast<uint8_t>(255 * horizontalOpacity[col] * verticalOpacity[row])),
            {x[col] * pixels.x, y[row] * pixels.y}
        };
    };
    sf::VertexArray picture(sf::PrimitiveType::Triangles);
    for (size_t row = 0; row + 1 < size(y); ++row)
        for (size_t col = 0; col + 1 < size(x); ++col)
        {
            picture.append(vertex(col, row));
            picture.append(vertex(col + 1, row));
            picture.append(vertex(col, row + 1));
            picture.append(vertex(col, row + 1));
            picture.append(vertex(col + 1, row));
            picture.append(vertex(col + 1, row + 1));
        }
    target.draw(picture, &artwork);
}

// Draw a ring segment. Angle and color come from the live department counts.
void drawRingSlice(sf::RenderTarget& target, sf::Vector2f center, float start, float span, sf::Color color)
{
    constexpr float outer = 55;
    constexpr float inner = 36;
    constexpr int steps = 56;
    sf::VertexArray slice(sf::PrimitiveType::TriangleStrip);
    for (int i = 0; i <= steps; ++i)
    {
        const float angle = start + span * i / steps;
        const sf::Vector2f direction{cos(angle), sin(angle)};
        slice.append({center + direction * outer, color});
        slice.append({center + direction * inner, color});
    }
    target.draw(slice);
}

void drawModuleIcon(sf::RenderTarget& target, int index, sf::Vector2f position, sf::Color color, float size)
{
    switch (index)
    {
    case 0: gui::icons::drawPatientsTwo(target, position, size, color); break;
    case 1: gui::icons::drawStethoscope(target, position, size, color); break;
    case 2: gui::icons::drawCalendar(target, position, size, color); break;
    case 3: gui::icons::drawSiren(target, position, size, color); break;
    }
}

} // namespace

DashboardScreen::DashboardScreen()
{
    initializeLayout();
    loadHeroArtwork();
}

DashboardScreen::~DashboardScreen() = default;

void DashboardScreen::initializeLayout()
{
    const auto hero = heroBounds();
    const auto quick = panelBounds(0);
    quickActionButtons_[0].setBounds({hero.position + sf::Vector2f{24.0f, 247.0f}, {185.0f, 44.0f}});
    quickActionButtons_[0].setVariant(gui::ButtonVariant::Primary);
    for (int i = 1; i < QUICK_ACTION_COUNT; ++i)
    {
        quickActionButtons_[i].setBounds({quick.position + sf::Vector2f{(i - 1) * 204.0f, panelHeight + 16.0f},
                                         {190.0f, 37.0f}});
        quickActionButtons_[i].setVariant(gui::ButtonVariant::SoftAction);
    }
    for (int i = 0; i < QUICK_ACTION_COUNT; ++i)
    {
        auto& button = quickActionButtons_[i];
        button.setLabel(actionLabels[i]);
        button.setContentAlignment(gui::TextAlign::Left);
        button.setHorizontalPadding(13.0f);
        button.setLeftIconSpace(26.0f);
    }
}

void DashboardScreen::loadHeroArtwork()
{
    constexpr const char* paths[] = {
        "assets/illustrations/holographic_medical_hero.jpg",
        "../assets/illustrations/holographic_medical_hero.jpg",
        "../../assets/illustrations/holographic_medical_hero.jpg"
    };
    for (const char* path : paths)
    {
        std::error_code error;
        sf::Image source;
        if (std::filesystem::is_regular_file(path, error) && source.loadFromFile(path) &&
            heroArtwork_.loadFromImage(source))
        {
            heroArtwork_.setSmooth(true);
            // Prepare the blur once at load time. Frames only draw the cached texture.
            if (blurredBackdrop_.loadFromImage(makeBlurredBackdrop(source)))
                blurredBackdrop_.setSmooth(true);
            return;
        }
    }
    cerr << "Dashboard artwork could not be loaded: assets/illustrations/holographic_medical_hero.jpg\n";
}

bool DashboardScreen::hasHeroArtwork() const { return heroArtwork_.getSize().x > 0; }

void DashboardScreen::renderBackdrop(sf::RenderTarget& target) const
{
    const auto size = blurredBackdrop_.getSize();
    if (size.x == 0 || size.y == 0) return;

    sf::Sprite backdrop(blurredBackdrop_);
    backdrop.setScale({static_cast<float>(gui::layout::WindowWidth) / size.x,
                       static_cast<float>(gui::layout::WindowHeight) / size.y});
    // Let the existing burgundy lighting show through the blurred artwork.
    backdrop.setColor(sf::Color(255, 255, 255, 168));
    target.draw(backdrop);
}

void DashboardScreen::setSummaryState(const DashboardSummaryState& state) { summaryState_ = state; }
const DashboardSummaryState& DashboardScreen::getSummaryState() const { return summaryState_; }

void DashboardScreen::onEnter() { pendingNavigation_.reset(); }
void DashboardScreen::onExit() { pendingNavigation_.reset(); }
void DashboardScreen::update(float) {}

void DashboardScreen::handleEvent(const sf::Event& event)
{
    for (int i = 0; i < QUICK_ACTION_COUNT; ++i)
    {
        if (quickActionButtons_[i].handleEvent(event)) pendingNavigation_ = actionTargets[i];
    }
}

std::optional<ScreenId> DashboardScreen::consumeRequestedNavigation()
{
    const auto requested = pendingNavigation_;
    pendingNavigation_.reset();
    return requested;
}

void DashboardScreen::renderHero(sf::RenderTarget& target, const sf::Font& regular, const sf::Font& bold) const
{
    const auto bounds = heroBounds();
    const auto p = bounds.position;
    if (hasHeroArtwork())
    {
        drawHeroArtwork(target, heroArtwork_, {{p.x, p.y - 10}, {bounds.size.x, bounds.size.y + 18}});
    }

    const auto& heading = gui::draw_utils::headingFont(bold);
    gui::Label("Smarter Care.", 45, gui::theme::WhiteText, p + sf::Vector2f{24.0f, 60.0f}).render(target, heading);
    gui::Label("Faster Response.", 45, gui::theme::WhiteText, p + sf::Vector2f{24.0f, 112.0f}).render(target, heading);
    gui::Label("Intelligent Healthcare Management", 17, gui::theme::SecondaryText,
               p + sf::Vector2f{25.0f, 184.0f}).render(target, regular);
    gui::Label("& Emergency Dispatch System.", 17, gui::theme::SecondaryText,
               p + sf::Vector2f{25.0f, 209.0f}).render(target, regular);
    quickActionButtons_[0].render(target, bold);
    const auto button = quickActionButtons_[0].getBounds();
    gui::icons::drawPersonPlus(target, button.position + sf::Vector2f{14.0f, 14.0f}, 16.0f, gui::theme::WhiteText);
}

void DashboardScreen::renderSummaryCards(sf::RenderTarget& target, const sf::Font& bold) const
{
    const auto hero = heroBounds();
    const float x = hero.position.x + hero.size.x + gap;
    constexpr float cardGap = 10.0f;
    constexpr float height = (heroHeight - 3.0f * cardGap) / 4.0f;
    const char* titles[] = {"Total Patients", "Total Doctors", "Waiting Appointments", "Pending Emergency Cases"};
    const int values[] = {summaryState_.totalPatients, summaryState_.registeredDoctors,
                          summaryState_.waitingAppointments, summaryState_.pendingEmergencies};
    const bool connected[] = {summaryState_.patientModuleConnected, summaryState_.doctorModuleConnected,
                              summaryState_.appointmentModuleConnected, summaryState_.emergencyModuleConnected};
    for (int i = 0; i < 4; ++i)
    {
        const float y = hero.position.y + i * (height + cardGap);
        const bool urgent = i == 3 && values[i] > 0;
        const auto border = urgent ? gui::theme::ErrorBorder : gui::theme::Border;
        const sf::FloatRect bounds({x, y}, {summaryWidth, height});
        const bool hovered = gui::draw_utils::pointerOver(target, bounds);
        gui::draw_utils::drawSoftShadow(target, bounds, 11.0f, hovered);
        if (hovered) gui::draw_utils::drawHoverHalo(target, bounds, 11.0f);
        gui::draw_utils::drawGlassPanel(target, bounds, 11.0f,
                                        urgent ? gui::theme::ErrorBackground : gui::theme::CardTop,
                                        gui::theme::CardBottom, hovered ? gui::theme::SoftActionIcon : border);
        gui::Label(titles[i], 15, gui::theme::PrimaryText, {x + 17.0f, y + 10.0f}).render(target, bold);
        const string value = connected[i] ? to_string(values[i]) : "—";
        gui::Label(value, 32, urgent ? gui::theme::ErrorText : gui::theme::PrimaryText,
                   {x + 17.0f, y + 32.0f}).render(target, bold);

        const sf::Vector2f icon{x + summaryWidth - 60.0f, y + 19.0f};
        gui::draw_utils::drawRoundedRect(target, {icon, {43.0f, 43.0f}}, 21.5f,
                                         gui::theme::TableRowSelected, 1.0f, border, gui::theme::SoftActionBackground);
        drawModuleIcon(target, i, icon + sf::Vector2f{10.0f, 10.0f}, gui::theme::SoftActionIcon, 23.0f);
    }
}

void DashboardScreen::renderActivity(sf::RenderTarget& target, const sf::Font& regular, const sf::Font& bold) const
{
    const auto bounds = panelBounds(0);
    gui::Card(bounds, "Appointment Activity").render(target, bold, regular);
    if (!summaryState_.appointmentModuleConnected)
    {
        gui::Label("Appointment module unavailable.", 15, gui::theme::SecondaryText,
                   bounds.position + sf::Vector2f{24.0f, 76.0f}).render(target, regular);
        return;
    }

    const char* names[] = {"Waiting", "Served", "Cancelled"};
    const int counts[] = {summaryState_.waitingAppointments, summaryState_.servedAppointments, summaryState_.cancelledAppointments};
    int largest = 1;
    for (const int count : counts)
        if (count > largest) largest = count;

    // These are totals by status. A time series would require dated records.
    constexpr float plotHeight = 76;
    const float columnWidth = (bounds.size.x - 48) / 3;
    const auto axis = bounds.position + sf::Vector2f{24, 158};
    for (int i = 0; i < 3; ++i)
    {
        const auto line = axis - sf::Vector2f{0, i * plotHeight / 2};
        gui::draw_utils::drawSegment(target, line, line + sf::Vector2f{3 * columnWidth, 0}, 1,
                                    gui::theme::SubtleDivider);
    }
    for (int i = 0; i < 3; ++i)
    {
        const float x = axis.x + columnWidth * (i + 0.5f);
        const float bar = plotHeight * counts[i] / largest;
        if (bar > 0)
            gui::draw_utils::drawRoundedRect(target, {{x - 19, axis.y - bar}, {38, bar}}, 5,
                gui::theme::AccentRose, 0, sf::Color::Transparent, gui::theme::PrimaryButtonPressed);
        gui::Label(to_string(counts[i]), 14, gui::theme::PrimaryText, {x, axis.y - bar - 22},
                   gui::TextAlign::Center).render(target, bold);
        gui::Label(names[i], 13, gui::theme::SecondaryText, {x, axis.y + 8},
                   gui::TextAlign::Center).render(target, regular);
    }
}

void DashboardScreen::renderStaffing(sf::RenderTarget& target, const sf::Font& regular, const sf::Font& bold) const
{
    using namespace gui;
    const auto bounds = panelBounds(1);
    Card(bounds, "Department Staffing").render(target, bold, regular);
    const sf::Color colors[] = {sf::Color(240, 114, 143), sf::Color(211, 63, 101),
                               sf::Color(147, 38, 74), sf::Color(117, 61, 83)};
    const auto center = bounds.position + sf::Vector2f{81, 128};
    constexpr float turn = 6.2831853f;
    int total = 0;
    for (int count : summaryState_.staffingCounts) total += count;
    float angle = -turn / 4;
    drawRingSlice(target, center, angle, turn, theme::StatusRowHover);
    int visibleRow = 0;
    for (int i = 0; total > 0 && i < DashboardSummaryState::StaffingGroups; ++i)
    {
        const int count = summaryState_.staffingCounts[i];
        if (count == 0) continue;
        const float span = turn * count / total;
        drawRingSlice(target, center, angle, span, colors[i]);
        angle += span;
        const auto p = bounds.position + sf::Vector2f{153, 71.0f + visibleRow++ * 27.0f};
        draw_utils::drawRoundedRect(target, {p + sf::Vector2f{0, 6}, {8, 8}}, 4, colors[i]);
        const auto name = draw_utils::fitTextToWidth(regular, summaryState_.staffingLabels[i], 13, bounds.size.x - 210);
        Label(name, 13, theme::SecondaryText, p + sf::Vector2f{16, 0}).render(target, regular);
        Label(to_string(count), 14, theme::PrimaryText, {bounds.position.x + bounds.size.x - 22, p.y},
              TextAlign::Right).render(target, bold);
    }
    Label(to_string(total), 25, theme::PrimaryText, center - sf::Vector2f{0, 23}, TextAlign::Center).render(target, bold);
    Label("Assigned", 12, theme::SecondaryText, center + sf::Vector2f{0, 9}, TextAlign::Center).render(target, regular);
    if (total == 0)
        Label("No doctor assignments", 13, theme::SecondaryText,
              bounds.position + sf::Vector2f{151, 119}).render(target, regular);
}

void DashboardScreen::renderQuickActions(sf::RenderTarget& target, const sf::Font& regular) const
{
    for (int i = 1; i < QUICK_ACTION_COUNT; ++i)
    {
        quickActionButtons_[i].render(target, regular);
        const auto p = quickActionButtons_[i].getBounds().position + sf::Vector2f{13.0f, 10.0f};
        if (i == 3) gui::icons::drawRouteBranch(target, p, 16.0f, gui::theme::SoftActionIcon);
        else drawModuleIcon(target, i, p, gui::theme::SoftActionIcon, 16.0f);
    }
}

void DashboardScreen::renderSystemStatusPanel(sf::RenderTarget& target, const sf::Font& regular, const sf::Font& bold) const
{
    const auto bounds = panelBounds(2);
    gui::Card(bounds, "System Status").render(target, bold, regular);
    const char* modules[] = {"Patient Records", "Doctor Directory", "Appointment Queue",
                             "Emergency Simulation", "Data Storage"};
    const bool connected[] = {summaryState_.patientModuleConnected, summaryState_.doctorModuleConnected,
                              summaryState_.appointmentModuleConnected, summaryState_.emergencyModuleConnected,
                              summaryState_.storageModuleConnected};
    for (int i = 0; i < 5; ++i)
    {
        const auto p = bounds.position + sf::Vector2f{24.0f, 65.0f + i * 25.0f};
        const auto color = connected[i] ? gui::theme::SuccessDot : gui::theme::DisabledText;
        sf::CircleShape dot(3.5f);
        dot.setPosition(p + sf::Vector2f{0.0f, 6.0f});
        dot.setFillColor(color);
        target.draw(dot);
        gui::Label(modules[i], 14, gui::theme::PrimaryText, p + sf::Vector2f{17.0f, 0.0f}).render(target, regular);
        gui::Label(connected[i] ? "Connected" : "Offline", 13, color,
                   {bounds.position.x + bounds.size.x - 24.0f, p.y}, gui::TextAlign::Right).render(target, regular);
    }
}

void DashboardScreen::render(sf::RenderWindow& window, const sf::Font& regular, const sf::Font& bold) const
{
    renderToTarget(window, regular, bold);
}

void DashboardScreen::renderToTarget(sf::RenderTarget& target, const sf::Font& regular, const sf::Font& bold) const
{
    renderHero(target, regular, bold);
    renderSummaryCards(target, bold);
    renderActivity(target, regular, bold);
    renderStaffing(target, regular, bold);
    renderQuickActions(target, regular);
    renderSystemStatusPanel(target, regular, bold);
}

const char* DashboardScreen::getTitle() const { return "Dashboard"; }
const char* DashboardScreen::getSubtitle() const { return "Hospital Management Overview"; }
const char* DashboardScreen::getModuleBadge() const { return ""; }

} // namespace medicore
