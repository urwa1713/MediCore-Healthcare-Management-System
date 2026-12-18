#pragma once

#include "dsa/DepartmentGraph.hpp"
#include "gui/IScreen.hpp"
#include "gui/components/Button.hpp"

namespace medicore
{

class AppController;

class ReportsScreen : public IScreen
{
public:
    ReportsScreen();
    void bindBackend(AppController& controller);
    void onEnter() override;
    void onExit() override {}
    void handleEvent(const sf::Event& event) override;
    void update(float) override {}
    void render(sf::RenderWindow& window, const sf::Font& regular, const sf::Font& bold) const override;
    void renderToTarget(sf::RenderTarget& target, const sf::Font& regular, const sf::Font& bold) const;
    const char* getTitle() const override;
    const char* getSubtitle() const override;
    const char* getModuleBadge() const override;

private:
    AppController* controller_ = nullptr;
    gui::Button export_;
    int patients_ = 0;
    int doctors_ = 0;
    int appointments_[3] = {};
    int caseTypes_[5] = {};
    int staffing_[DepartmentGraph::MAX_DEPARTMENTS] = {};
    Department departments_[DepartmentGraph::MAX_DEPARTMENTS];
    int departmentCount_ = 0;
    std::string exportFeedback_;
    bool exportSucceeded_ = false;

    int emergencyCount() const;
    void exportReport();
};

} // namespace medicore
