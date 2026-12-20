#include "gui/RoutingScreen.hpp"

#include "gui/components/Card.hpp"
#include "gui/components/DrawUtils.hpp"
#include "gui/components/Label.hpp"
#include "gui/theme/Theme.hpp"
#include "gui/theme/UIConstants.hpp"

#include <filesystem>
#include <iterator>
#include <cmath>

using namespace std;

namespace medicore
{
namespace
{
float minFloat(float a, float b) { return a < b ? a : b; }
// Increase the speed to finish the route in less time.
constexpr float routeSpeed = 165.0f;
constexpr float mapWidth = 690.0f;
constexpr float mapTop = 136.0f;
constexpr float mapHeight = 480.0f;
constexpr float detailsHeight = 236.0f;
constexpr float directoryTop = detailsHeight + gui::layout::CardSpacing;

sf::FloatRect mapArea()
{
    const auto p = gui::layout::getContentAreaRect().position;
    return {{p.x, p.y + mapTop}, {mapWidth, mapHeight}};
}

sf::Vector2f onMap(sf::Vector2f point)
{
    const auto area = mapArea();
    const float scale = (mapWidth - 16.0f) / static_cast<float>(floor_plan::SourceCropSize.x);
    return area.position + area.size / 2.0f + (point - floor_plan::SourceCenter) * scale;
}

sf::FloatRect nameBounds(int id)
{
    const auto& entrance = floor_plan::Entrances[id];
    const sf::Vector2f size{entrance.labelWidth, 26};
    return {onMap(entrance.label) - size / 2.0f, size};
}

void drawFloor(sf::RenderTarget& target, const sf::Texture& texture)
{
    const auto area = mapArea();
    const float scale = (mapWidth - 16.0f) / static_cast<float>(floor_plan::SourceCropSize.x);
    sf::Sprite floorSprite(texture, sf::IntRect(floor_plan::SourceCropPos, floor_plan::SourceCropSize));
    floorSprite.setPosition(onMap(sf::Vector2f(floor_plan::SourceCropPos)));
    floorSprite.setScale({scale, scale});
    target.draw(floorSprite);

    // Subtle corridor hints along the hallways so valid edges stay visible in idle view
    const sf::Color subtleHall(228, 84, 114, 34);
    for (const auto& hall : floor_plan::Corridors)
    {
        sf::Vector2f prev = onMap(floor_plan::Entrances[hall.from].pin);
        for (int t = 0; t < hall.turnCount; ++t)
        {
            const sf::Vector2f wp = onMap(hall.turns[t]);
            gui::draw_utils::drawSegment(target, prev, wp, 1.4f, subtleHall);
            prev = wp;
        }
        gui::draw_utils::drawSegment(target, prev, onMap(floor_plan::Entrances[hall.to].pin), 1.4f, subtleHall);
    }
}

void dot(sf::RenderTarget& target, sf::Vector2f point, float radius, sf::Color color)
{
    sf::CircleShape circle(radius);
    circle.setOrigin({radius, radius});
    circle.setPosition(point);
    circle.setFillColor(color);
    target.draw(circle);
}
}

RoutingScreen::RoutingScreen()
{
    const auto content = gui::layout::getContentAreaRect();
    const auto p = content.position;
    from_ = gui::TextInput({{p.x + 24, p.y + 39}, {219, 38}}, "From department ID", "e.g. 0");
    to_ = gui::TextInput({{p.x + 259, p.y + 39}, {219, 38}}, "To department ID", "e.g. 3");
    from_.setNumericOnly(true);
    to_.setNumericOnly(true);
    from_.setMaxLength(2);
    to_.setMaxLength(2);
    find_ = gui::Button({{p.x + 494, p.y + 39}, {176, 38}}, "Find Route");
    replay_ = gui::Button({{p.x + 686, p.y + 39}, {188, 38}}, "Replay Animation", gui::ButtonVariant::SoftAction);
    replay_.setEnabled(false);
    reset_ = gui::Button({{p.x + 890, p.y + 39}, {126, 38}}, "Reset", gui::ButtonVariant::Outline);

    const float rightInner = p.x + mapWidth + gui::layout::CardSpacing + gui::layout::CardPadding;
    const float width = content.size.x - mapWidth - gui::layout::CardSpacing - 2 * gui::layout::CardPadding;
    const float firstTableY = p.y + mapTop + gui::layout::TableTop;
    departments_.setBounds({{rightInner, firstTableY + directoryTop}, {width, 150}});
    departments_.setRowHeight(27.0f);
    departments_.addColumn("ID", 0.22f);
    departments_.addColumn("Department", 0.78f);
    departments_.setDataSource(this);

    // The longest default path contains four departments.
    routeTable_.setBounds({{rightInner, firstTableY}, {width, 148}});
    routeTable_.setRowHeight(26.0f);
    routeTable_.addColumn("Step", 0.25f);
    routeTable_.addColumn("Department", 0.75f);
    routeTable_.setEmptyMessage("Choose two departments.");
    routeTable_.setDataSource(&routeRows_);
    const char* paths[] = {"assets/illustrations/hospital_isometric_map.png",
                           "../assets/illustrations/hospital_isometric_map.png",
                           "../../assets/illustrations/hospital_isometric_map.png",
                           "assets/illustrations/hospital_isometric_map.jpg",
                           "../assets/illustrations/hospital_isometric_map.jpg",
                           "../../assets/illustrations/hospital_isometric_map.jpg"};
    for (const char* path : paths)
    {
        std::error_code error;
        if (!std::filesystem::is_regular_file(path, error) || !hospitalMap_.loadFromFile(path)) continue;
        hospitalMap_.setSmooth(true);
        (void)hospitalMap_.generateMipmap();
        break;
    }
}

RoutingScreen::~RoutingScreen() = default;

void RoutingScreen::bindBackend(const DepartmentGraph& graph)
{
    graph_ = &graph;
    resetRoute();
    onEnter();
}

void RoutingScreen::clearPath()
{
    length_ = pointCount_ = 0;
    routeDistance_ = routeProgress_ = pulseTime_ = 0;
    replay_.setEnabled(false);
    routeTable_.resetScroll();
    routeTable_.setSelectedRow(-1);
}

void RoutingScreen::resetRoute()
{
    clearPath();
    from_.clear();
    to_.clear();
    status_ = "Enter two IDs or select a start and destination on the map.";
}

void RoutingScreen::onEnter()
{
    availableCount_ = graph_ ? graph_->collectDepartments(available_, DepartmentGraph::MAX_DEPARTMENTS) : 0;
    defaultFloorPlan_ = availableCount_ == 7 && hospitalMap_.getSize().x != 0;
    for (int i = 0; defaultFloorPlan_ && i < 7; ++i)
        if (available_[i].departmentID != i || available_[i].name != floor_plan::Names[i]) defaultFloorPlan_ = false;

    // A saved custom link has no known corridor. Use the diagram instead of cutting through a room.
    for (int i = 0; defaultFloorPlan_ && i < 7; ++i)
        for (int j = i + 1; j < 7; ++j)
        {
            if (!graph_->hasEdge(i, j) && !graph_->hasEdge(j, i)) continue;
            bool mapped = false;
            for (const auto& hall : floor_plan::Corridors)
                if (hall.from == i && hall.to == j) mapped = true;
            if (!mapped) defaultFloorPlan_ = false;
        }
}

void RoutingScreen::onExit()
{
    from_.setFocused(false);
    to_.setFocused(false);
}

void RoutingScreen::handleEvent(const sf::Event& event)
{
    if (!graph_) return;
    const string previousStart = from_.getText();
    const string previousEnd = to_.getText();
    from_.handleEvent(event);
    to_.handleEvent(event);
    if (previousStart != from_.getText() || previousEnd != to_.getText())
    {
        clearPath();
        status_ = "Choose Find Route to run BFS.";
    }
    if (replay_.handleEvent(event))
    {
        routeProgress_ = pulseTime_ = 0;
        return;
    }
    departments_.handleEvent(event);
    routeTable_.handleEvent(event);
    if (const auto* click = event.getIf<sf::Event::MouseButtonPressed>())
    {
        if (click->button == sf::Mouse::Button::Left)
        {
            for (int i = 0; i < availableCount_; ++i)
            {
                const int id = available_[i].departmentID;
                const auto point = departmentPosition(id);
                const auto mouse = sf::Vector2f(click->position);
                if ((point - mouse).length() > 14 && !(defaultFloorPlan_ && nameBounds(id).contains(mouse))) continue;
                if (from_.getText().empty() || !to_.getText().empty())
                {
                    resetRoute();
                    from_.setText(to_string(id));
                    status_ = "Select a destination department.";
                }
                else
                {
                    to_.setText(to_string(id));
                    status_ = "Choose Find Route to run BFS.";
                }
                break;
            }
        }
    }
    if (reset_.handleEvent(event))
    {
        resetRoute();
        return;
    }
    const auto* key = event.getIf<sf::Event::KeyPressed>();
    if (!find_.handleEvent(event) && !(key && key->code == sf::Keyboard::Key::Enter)) return;
    if (from_.getText().empty() || to_.getText().empty())
    {
        length_ = 0;
        status_ = "Enter both department IDs.";
        return;
    }
    findRoute(stoi(from_.getText()), stoi(to_.getText()));
}

void RoutingScreen::update(float delta)
{
    from_.update(delta);
    to_.update(delta);
    // Travel a fixed distance per second, regardless of frame rate or number of turns.
    routeProgress_ = minFloat(routeProgress_ + delta * routeSpeed, routeDistance_);
    pulseTime_ += delta;
}

void RoutingScreen::appendPoint(sf::Vector2f point)
{
    if (pointCount_ > 0)
        routeDistance_ += (point - linePoints_[pointCount_ - 1]).length();
    linePoints_[pointCount_++] = point;
}

void RoutingScreen::buildLine()
{
    appendPoint(departmentPosition(path_[0]));
    arrival_[path_[0]] = 0;
    for (int i = 1; i < length_; ++i)
    {
        const int from = path_[i - 1];
        const int to = path_[i];
        // A custom graph has no floor plan. Draw its real edges directly.
        if (defaultFloorPlan_)
        {
            for (const auto& hall : floor_plan::Corridors)
            {
                const bool forward = hall.from == from && hall.to == to;
                const bool reverse = hall.from == to && hall.to == from;
                if (!forward && !reverse) continue;
                for (int j = 0; j < hall.turnCount; ++j)
                {
                    const int turn = forward ? j : hall.turnCount - 1 - j;
                    appendPoint(onMap(hall.turns[turn]));
                }
                break;
            }
        }
        appendPoint(departmentPosition(to));
        arrival_[to] = routeDistance_;
    }
    replay_.setEnabled(routeDistance_ > 0);
}

bool RoutingScreen::findRoute(int start, int target)
{
    clearPath();
    from_.setText(to_string(start));
    to_.setText(to_string(target));
    if (!graph_ || !graph_->isValidDepartment(start) || !graph_->isValidDepartment(target))
    {
        status_ = "Select valid department IDs from the directory.";
        return false;
    }
    length_ = graph_->findShortestPath(start, target, path_, DepartmentGraph::MAX_DEPARTMENTS);
    if (length_ == 0)
    {
        status_ = "No route found between these departments.";
        return false;
    }
    displayPath("Shortest route");
    return true;
}

bool RoutingScreen::showRecordedRoute(const int* departments, int length)
{
    resetRoute();
    status_ = "Recorded route is unavailable on the current map.";
    if (!graph_ || !departments || length < 1 || length > DepartmentGraph::MAX_DEPARTMENTS) return false;

    // Reloading can replace the graph. Draw the saved path only if its links still exist.
    for (int i = 0; i < length; ++i)
    {
        if (!graph_->isValidDepartment(departments[i])) return false;
        if (i > 0 && !graph_->hasEdge(departments[i - 1], departments[i])) return false;
    }
    for (int i = 0; i < length; ++i) path_[i] = departments[i];
    length_ = length;
    from_.setText(to_string(path_[0]));
    to_.setText(to_string(path_[length_ - 1]));
    displayPath("Recorded dispatch route");
    return true;
}

void RoutingScreen::displayPath(const char* label)
{
    // BFS chose the departments. Only the drawing needs the extra corridor turns.
    buildLine();
    const int hops = length_ - 1;
    status_ = length_ == 1 ? "Already at the destination. No hops needed." :
        string(label) + ": " + to_string(hops) + (hops == 1 ? " hop" : " hops") +
        " across " + to_string(length_) + " departments.";
}

int RoutingScreen::getRowCount() const { return availableCount_; }
string RoutingScreen::getCellText(int row, int column) const
{
    return column == 0 ? to_string(available_[row].departmentID) : available_[row].name;
}

int RoutingScreen::RouteRows::getRowCount() const { return screen_.length_; }

string RoutingScreen::RouteRows::getCellText(int row, int column) const
{
    Department department;
    screen_.graph_->getDepartment(screen_.path_[row], department);
    return column == 0 ? to_string(row + 1) : department.name;
}

sf::Vector2f RoutingScreen::departmentPosition(int id) const
{
    if (defaultFloorPlan_) return onMap(floor_plan::Entrances[id].pin);
    const auto area = mapArea();
    return area.position + sf::Vector2f{55.0f + (id % 8) * 83.0f, 100.0f + (id / 8) * 100.0f};
}

void RoutingScreen::drawRoute(sf::RenderTarget& target) const
{
    if (pointCount_ < 2) return;
    float remaining = routeProgress_;
    auto tip = linePoints_[0];

    // Draw all completed segments, then just the travelled part of the next one.
    for (int i = 1; i < pointCount_ && remaining > 0; ++i)
    {
        const auto start = linePoints_[i - 1];
        const auto segment = linePoints_[i] - start;
        const float distance = segment.length();
        if (distance == 0) continue;
        tip = start + segment * minFloat(1.0f, remaining / distance);
        remaining -= distance;
        gui::draw_utils::drawSegment(target, start, tip, 17, sf::Color(255, 48, 95, 48));
        gui::draw_utils::drawSegment(target, start, tip, 10, sf::Color(255, 48, 95, 100));
        dot(target, start, 5, sf::Color(255, 48, 95, 100));
        gui::draw_utils::drawSegment(target, start, tip, 5, sf::Color(255, 75, 109));
        dot(target, start, 2.5f, sf::Color(255, 75, 109));
        gui::draw_utils::drawSegment(target, start, tip, 2, gui::theme::WhiteText);
        dot(target, start, 1, gui::theme::WhiteText);
    }
    if (isAnimating())
    {
        dot(target, tip, 9, sf::Color(255, 70, 115, 120));
        dot(target, tip, 7, gui::theme::AccentRose);
        dot(target, tip, 5, sf::Color::White);
    }
}

void RoutingScreen::renderMap(sf::RenderTarget& target, const sf::Font& regular) const
{
    using namespace gui;
    if (!graph_) return;
    if (defaultFloorPlan_) drawFloor(target, hospitalMap_);
    else
    {
        // Keep all connections visible in the fallback graph diagram.
        for (int i = 0; i < availableCount_; ++i)
        {
            const int from = available_[i].departmentID;
            for (int j = i + 1; j < availableCount_; ++j)
            {
                const int to = available_[j].departmentID;
                if (graph_->hasEdge(from, to) || graph_->hasEdge(to, from))
                    draw_utils::drawSegment(target, departmentPosition(from), departmentPosition(to),
                                            1.4f, sf::Color(212, 128, 151, 100));
            }
        }
    }
    drawRoute(target);
    for (int i = 0; i < availableCount_; ++i)
    {
        const auto& department = available_[i];
        const int id = department.departmentID;
        const auto point = departmentPosition(id);
        const string number = to_string(id);
        bool reached = false;
        for (int j = 0; j < length_; ++j)
            if (path_[j] == id && routeProgress_ >= arrival_[id]) reached = true;

        const bool startNode = length_ > 0 && id == path_[0];
        const bool destination = length_ > 0 && id == path_[length_ - 1];
        const bool selected = reached || number == from_.getText() || number == to_.getText();
        if (startNode)
            dot(target, point, 14, sf::Color(0x71, 0xBE, 0x91, 95));
        if (destination && reached)
            dot(target, point, 15 + 4 * sin(pulseTime_ * 5), sf::Color(255, 93, 130, 110));

        if (defaultFloorPlan_)
        {
            const auto box = nameBounds(id);
            draw_utils::drawRoundedRect(target, box, 8,
                startNode ? theme::SuccessBackground : (selected ? theme::PrimaryButtonHover : theme::CardTop), 1,
                startNode ? theme::SuccessDot : (selected ? theme::SoftActionIcon : theme::CardBorderHover),
                startNode ? theme::SuccessBackground : (selected ? theme::PrimaryButtonPressed : theme::MainBackground));
            Label(department.name, 14, startNode ? theme::SuccessText : theme::WhiteText,
                  {box.position.x + box.size.x / 2, box.position.y + 3}, TextAlign::Center).render(target, regular);
        }

        const float radius = defaultFloorPlan_ ? 7.0f : 15.0f;
        dot(target, point, radius + 1.5f, startNode ? theme::SuccessText : (selected ? theme::WhiteText : theme::SoftActionIcon));
        dot(target, point, radius, startNode ? theme::SuccessDot : (selected ? theme::AccentRose : theme::CardBackground));
        if (!defaultFloorPlan_)
            Label(number, 13, theme::WhiteText, {point.x, point.y - 9}, TextAlign::Center).render(target, regular);
        else if (reached || startNode)
            dot(target, point, 3, sf::Color::White);
    }
}

void RoutingScreen::render(sf::RenderWindow& window, const sf::Font& regular, const sf::Font& bold) const
{
    renderToTarget(window, regular, bold);
}

void RoutingScreen::renderToTarget(sf::RenderTarget& window, const sf::Font& regular, const sf::Font& bold) const
{
    const auto content = gui::layout::getContentAreaRect();
    const auto p = content.position;
    const float right = p.x + mapWidth + gui::layout::CardSpacing;
    const float rightWidth = content.size.x - mapWidth - gui::layout::CardSpacing;
    gui::Card({p, {content.size.x, mapTop - gui::layout::CardSpacing}}).render(window, bold, regular);
    if (!defaultFloorPlan_) gui::Card(mapArea(), "Department Graph").render(window, bold, regular);
    gui::Card({{right, p.y + mapTop}, {rightWidth, detailsHeight}}, "Route Details").render(window, bold, regular);
    gui::Card({{right, p.y + mapTop + directoryTop}, {rightWidth, mapHeight - directoryTop}},
              "Department Directory").render(window, bold, regular);
    if (graph_)
    {
        from_.render(window, regular);
        to_.render(window, regular);
        find_.render(window, bold);
        replay_.render(window, regular);
        reset_.render(window, regular);
    }
    const string message = graph_ ? status_ : "Department graph could not be loaded.";
    gui::Label(message, 14, gui::theme::SecondaryText, {p.x + 24, p.y + 88}).render(window, regular);
    if (length_ > 0)
    {
        gui::Label(isAnimating() ? "Tracing route..." : "Route complete", 14,
                   isAnimating() ? gui::theme::SoftActionIcon : gui::theme::SuccessText,
                   {p.x + content.size.x - 24, p.y + 88}, gui::TextAlign::Right).render(window, bold);
    }
    renderMap(window, regular);
    departments_.render(window, regular);
    routeTable_.render(window, regular);
}

const char* RoutingScreen::getTitle() const { return "Department Routing"; }
const char* RoutingScreen::getSubtitle() const { return "Find the shortest route between hospital departments"; }
const char* RoutingScreen::getModuleBadge() const { return "Graph & BFS"; }

} // namespace medicore
