#pragma once

#include "controllers/AppController.hpp"
#include "gui/IScreen.hpp"
#include "gui/components/Button.hpp"
#include "gui/components/TextInput.hpp"

namespace medicore
{

class DsaMonitorScreen : public IScreen
{
public:
    DsaMonitorScreen();
    void bindBackend(AppController& controller);
    void onEnter() override;
    void onExit() override;
    void handleEvent(const sf::Event& event) override;
    void update(float delta) override;
    void render(sf::RenderWindow& window, const sf::Font& regular, const sf::Font& bold) const override;
    void renderToTarget(sf::RenderTarget& target, const sf::Font& regular, const sf::Font& bold) const;
    const char* getTitle() const override;
    const char* getSubtitle() const override;
    const char* getModuleBadge() const override;

private:
    enum Structure { Avl, Hash, Queue, Heap, Graph, TabCount };
    static constexpr int nodeLimit = 15;
    AppController* live_ = nullptr;
    const DepartmentGraph* displayedGraph_ = nullptr;
    AppController demo_;
    bool demoMode_ = false;
    Structure active_ = Avl;
    gui::Button tabs_[TabCount];
    gui::Button mode_;
    gui::Button reset_;
    gui::Button primary_;
    gui::Button secondary_;
    gui::Button tertiary_;
    gui::Button play_;
    gui::Button step_;
    gui::TextInput first_;
    gui::TextInput second_;
    std::string nodes_[nodeLimit];
    std::string previousNodes_[nodeLimit];
    std::string stats_;
    std::string message_;
    std::string detail_;
    int graphPath_[DepartmentGraph::MAX_DEPARTMENTS] = {};
    int graphLength_ = 0;
    DepartmentGraph::VisitTrace trace_;
    int visited_ = 0;
    int bucket_ = 2;
    float motion_ = 1.0f;
    float timer_ = 0.0f;
    bool playing_ = false;
    bool queueRearVisible_ = false;

    AppController& state();
    void seedDemo();
    void configure();
    void refresh(bool animate = false);
    void runOperation(int action);
    void drawStructure(sf::RenderTarget& target, const sf::Font& font, sf::FloatRect area) const;
};

} // namespace medicore
