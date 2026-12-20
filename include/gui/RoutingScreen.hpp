#pragma once

#include "gui/IScreen.hpp"
#include "dsa/DepartmentGraph.hpp"
#include "gui/components/Button.hpp"
#include "gui/components/HospitalFloor.hpp"
#include "gui/components/Table.hpp"
#include "gui/components/TextInput.hpp"

namespace medicore
{

/**
 * @brief Displays the graph's BFS result on the hospital illustration.
 */
class RoutingScreen : public IScreen, private gui::ITableDataSource
{
public:
    RoutingScreen();
    ~RoutingScreen() override;
    void bindBackend(const DepartmentGraph& graph);
    bool findRoute(int start, int target);
    bool showRecordedRoute(const int* departments, int length);
    bool isAnimating() const { return routeProgress_ < routeDistance_; }

    void onEnter() override;
    void onExit() override;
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
    const DepartmentGraph* graph_ = nullptr;
    gui::TextInput from_;
    gui::TextInput to_;
    gui::Button find_;
    gui::Button replay_;
    gui::Button reset_;
    gui::Table departments_;
    gui::Table routeTable_;
    Department available_[DepartmentGraph::MAX_DEPARTMENTS];
    int availableCount_ = 0;
    int path_[DepartmentGraph::MAX_DEPARTMENTS] = {};
    int length_ = 0;
    // A BFS hop can have several turns on the drawing. Only path_ contains department IDs.
    sf::Vector2f linePoints_[DepartmentGraph::MAX_DEPARTMENTS * (floor_plan::MaxTurns + 1)];
    int pointCount_ = 0;
    float arrival_[DepartmentGraph::MAX_DEPARTMENTS] = {};
    float routeProgress_ = 0.0f;
    float routeDistance_ = 0.0f;
    float pulseTime_ = 0.0f;
    sf::Texture hospitalMap_;
    bool defaultFloorPlan_ = false;
    std::string status_ = "Enter two department IDs from the directory.";
    void resetRoute();
    void clearPath();
    void displayPath(const char* label);
    void buildLine();
    void appendPoint(sf::Vector2f point);
    void drawRoute(sf::RenderTarget& target) const;
    void renderMap(sf::RenderTarget& target, const sf::Font& regular) const;
    sf::Vector2f departmentPosition(int id) const;

    class RouteRows : public gui::ITableDataSource
    {
    public:
        explicit RouteRows(const RoutingScreen& screen) : screen_(screen) {}
        int getRowCount() const override;
        std::string getCellText(int row, int column) const override;

    private:
        const RoutingScreen& screen_;
    };

    RouteRows routeRows_{*this};
    int getRowCount() const override;
    std::string getCellText(int row, int column) const override;
};

} // namespace medicore
