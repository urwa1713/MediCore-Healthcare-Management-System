#include "controllers/ScreenManager.hpp"
#include "dsa/AVLTree.hpp"
#include "gui/Application.hpp"
#include "gui/AppointmentScreen.hpp"
#include "gui/DashboardScreen.hpp"
#include "gui/DataScreen.hpp"
#include "gui/DoctorScreen.hpp"
#include "gui/DsaMonitorScreen.hpp"
#include "gui/EmergencyScreen.hpp"
#include "gui/PatientScreen.hpp"
#include "gui/RoutingScreen.hpp"
#include "gui/ReportsScreen.hpp"
#include "gui/RuntimePaths.hpp"
#include "gui/components/Button.hpp"
#include "gui/components/Card.hpp"
#include "gui/components/ConfirmDialog.hpp"
#include "gui/components/DrawUtils.hpp"
#include "gui/components/Dropdown.hpp"
#include "gui/components/Header.hpp"
#include "gui/components/Label.hpp"
#include "gui/components/Notification.hpp"
#include "gui/components/Sidebar.hpp"
#include "gui/components/StatusBadge.hpp"
#include "gui/components/Table.hpp"
#include "gui/components/TextInput.hpp"
#include "gui/resources/FontManager.hpp"
#include "gui/theme/Theme.hpp"
#include "gui/theme/UIConstants.hpp"
#include "managers/PatientManager.hpp"
#include "persistence/FileManager.hpp"

#include <SFML/Graphics/RenderTexture.hpp>
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>

namespace
{

sf::Event makeMouseMove(int x, int y)
{
    sf::Event::MouseMoved moved{};
    moved.position = {x, y};
    return sf::Event(moved);
}

sf::Event makeLeftPress(int x, int y)
{
    sf::Event::MouseButtonPressed pressed{};
    pressed.button = sf::Mouse::Button::Left;
    pressed.position = {x, y};
    return sf::Event(pressed);
}

sf::Event makeLeftRelease(int x, int y)
{
    sf::Event::MouseButtonReleased released{};
    released.button = sf::Mouse::Button::Left;
    released.position = {x, y};
    return sf::Event(released);
}

sf::Event makeTextEntered(char32_t code)
{
    sf::Event::TextEntered entered{};
    entered.unicode = code;
    return sf::Event(entered);
}

sf::Event makeKeyPressed(sf::Keyboard::Key key)
{
    sf::Event::KeyPressed kp{};
    kp.code = key;
    return sf::Event(kp);
}

class MockTableSource : public medicore::gui::ITableDataSource
{
public:
    int rows = 0;
    int getRowCount() const override { return rows; }
    std::string getCellText(int rowIndex, int columnIndex) const override
    {
        return "R" + std::to_string(rowIndex) + "_C" + std::to_string(columnIndex) +
               "_LongSampleLabelForClippingVerification";
    }
};

} // namespace

int main()
{
    using namespace medicore;
    using namespace medicore::gui;
    std::filesystem::create_directories("medicore_test_output");

    // 1. FontManager & brand logo asset test
    FontManager fonts;
    assert(fonts.loadDefaultFonts());
    assert(fonts.isLoaded());
    assert(fonts.hasBold());
    assert(fonts.loadBrandLogo());
    assert(fonts.hasBrandLogo());
    assert(fonts.getBrandLogo().getSize().x > 0);
    assert(fonts.getBrandLogo().getSize().y > 0);

    // 2. ScreenManager & Sidebar navigation tests
    ScreenManager sm;
    assert(sm.getCurrentScreen() == ScreenId::Dashboard);
    assert(!sm.navigateTo(static_cast<ScreenId>(99)));
    assert(sm.getCurrentScreen() == ScreenId::Dashboard);

    const ScreenId allScreens[ScreenManager::SCREEN_COUNT] = {
        ScreenId::Dashboard,
        ScreenId::Patients,
        ScreenId::Doctors,
        ScreenId::Appointments,
        ScreenId::EmergencyDesk,
        ScreenId::DepartmentRouting,
        ScreenId::DsaMonitor,
        ScreenId::Reports,
        ScreenId::DataAndSettings
    };
    for (ScreenId id : allScreens)
    {
        assert(sm.navigateTo(id));
        assert(sm.getCurrentScreen() == id);
    }
    assert(sm.navigateTo(ScreenId::Dashboard));
    assert(sm.getPreviousScreen() == ScreenId::DataAndSettings);

    Sidebar sidebar;
    sidebar.setBrandLogo(&fonts.getBrandLogo());
    // Click second nav item (Patients: y starts at 120 + 1*(46+6) = 172)
    sidebar.handleEvent(makeLeftPress(80, 190));
    auto navSelection = sidebar.handleEvent(makeLeftRelease(80, 190));
    assert(navSelection.has_value());
    assert(*navSelection == ScreenId::Patients);

    // 3. Button click & disabled test
    Button btn({{100.0f, 100.0f}, {180.0f, 44.0f}}, "Save", ButtonVariant::Primary);
    assert(!btn.handleEvent(makeMouseMove(120, 120)));
    assert(btn.isHovered());
    assert(!btn.handleEvent(makeLeftPress(120, 120)));
    assert(btn.isPressed());
    assert(btn.handleEvent(makeLeftRelease(120, 120)));
    // Second release without press must NOT re-trigger
    assert(!btn.handleEvent(makeLeftRelease(120, 120)));

    btn.setEnabled(false);
    btn.handleEvent(makeLeftPress(120, 120));
    assert(!btn.handleEvent(makeLeftRelease(120, 120)));

    // The hover halo is visible around the control, and leaves with the mouse.
    sf::RenderTexture hoverPreview({300, 200});
    const auto sampleButtonHalo = [&] {
        hoverPreview.clear(theme::MainBackground);
        btn.render(hoverPreview, fonts.getRegular());
        hoverPreview.display();
        return hoverPreview.getTexture().copyToImage().getPixel({190, 97});
    };
    btn.setEnabled(true);
    btn.handleEvent(makeMouseMove(20, 20));
    const auto baseButton = sampleButtonHalo();
    btn.handleEvent(makeMouseMove(120, 120));
    assert(sampleButtonHalo() != baseButton);
    btn.handleEvent(makeMouseMove(20, 20));
    assert(sampleButtonHalo() == baseButton);
    btn.setEnabled(false);
    btn.handleEvent(makeMouseMove(120, 120));
    assert(!btn.isHovered() && sampleButtonHalo() == baseButton);

    Card hoverCard({{60, 50}, {180, 90}});
    const auto sampleCardHalo = [&] {
        hoverPreview.clear(theme::MainBackground);
        hoverCard.render(hoverPreview, fonts.getRegular());
        hoverPreview.display();
        return hoverPreview.getTexture().copyToImage().getPixel({150, 47});
    };
    const auto baseCard = sampleCardHalo();
    hoverCard.setHovered(true);
    assert(sampleCardHalo() != baseCard);
    hoverCard.setHovered(false);
    assert(sampleCardHalo() == baseCard);

    // 4. TextInput test (focus, text entry, backspace, numericOnly, control chars)
    TextInput input({{100.0f, 200.0f}, {240.0f, 42.0f}}, "Patient Name", "Enter name");
    input.handleEvent(makeTextEntered('X'));
    assert(input.getText().empty()); // Unfocused ignores text
    input.handleEvent(makeLeftPress(120, 220));
    assert(input.isFocused());
    input.handleEvent(makeTextEntered('A'));
    input.handleEvent(makeTextEntered('B'));
    input.handleEvent(makeTextEntered(1)); // Control char safely ignored
    assert(input.getText() == "AB");
    input.handleEvent(makeKeyPressed(sf::Keyboard::Key::Backspace));
    assert(input.getText() == "A");

    // Printable Unicode character + UTF-8 Backspace removal
    input.handleEvent(makeTextEntered(U'\u00E9')); // 'é' (2 UTF-8 bytes)
    assert(input.getText() == "A\xC3\xA9");
    input.handleEvent(makeKeyPressed(sf::Keyboard::Key::Backspace));
    assert(input.getText() == "A");

    input.setNumericOnly(true);
    input.handleEvent(makeTextEntered('Z'));
    input.handleEvent(makeTextEntered('7'));
    assert(input.getText() == "A7");

    // 5. Dropdown test
    Dropdown dropdown({{100.0f, 300.0f}, {240.0f, 42.0f}}, "Category");
    assert(dropdown.addOption("RoutineCheck"));
    assert(dropdown.addOption("CriticalSimulation"));
    dropdown.handleEvent(makeLeftPress(150, 320));
    assert(dropdown.isOpen());
    assert(dropdown.handleEvent(makeLeftPress(150, 390))); // 2nd option
    assert(dropdown.getSelectedIndex() == 1);
    assert(dropdown.getSelectedText() == "CriticalSimulation");
    assert(!dropdown.isOpen());

    // 6. Table empty state, populated render, and selection test
    MockTableSource source;
    Table table({{400.0f, 100.0f}, {500.0f, 240.0f}}, "No patients registered");
    assert(table.addColumn("ID", 0.25f));
    assert(table.addColumn("Name", 0.75f));
    table.setDataSource(&source);
    assert(table.getSelectedRow() == -1);
    source.rows = 12;
    assert(table.handleEvent(makeLeftPress(450, 155))); // First body row
    assert(table.getSelectedRow() == 0);

    // 7. Notification & ConfirmDialog test
    Notification notif;
    notif.show(NotificationType::Success, "Test notification", 2.0f);
    assert(notif.isVisible());
    notif.update(2.5f);
    assert(!notif.isVisible());

    ConfirmDialog dialog;
    dialog.open("Confirm Delete", "Delete this record?");
    assert(dialog.isOpen());
    assert(dialog.handleEvent(makeKeyPressed(sf::Keyboard::Key::Escape)) == DialogResult::Cancelled);
    assert(!dialog.isOpen());

    // 8. Offscreen render verification of all shared components & full Dashboard preview capture
    sf::RenderTexture dashPreview({layout::WindowWidth, layout::WindowHeight});
    dashPreview.clear(theme::MainBackground);
    sidebar.setActiveScreen(ScreenId::Dashboard);
    sidebar.render(dashPreview, fonts.getRegular(), fonts.getBold());
    Header dashPreviewHeader;
    dashPreviewHeader.setScreenInfo("Dashboard", "Hospital Management Overview", "");
    dashPreviewHeader.setRefreshVisible(true);
    dashPreviewHeader.render(dashPreview, fonts.getRegular(), fonts.getBold());
    DashboardScreen previewDash;
    assert(previewDash.hasHeroArtwork());
    DashboardSummaryState previewSummary;
    previewSummary.totalPatients = 4;
    previewSummary.registeredDoctors = 4;
    previewSummary.staffingLabels[0] = "General Medicine";
    previewSummary.staffingLabels[1] = "Cardiology";
    previewSummary.staffingLabels[2] = "Radiology";
    previewSummary.staffingCounts[0] = 2;
    previewSummary.staffingCounts[1] = 1;
    previewSummary.staffingCounts[2] = 1;
    previewSummary.waitingAppointments = 5;
    previewSummary.pendingEmergencies = 2;
    previewSummary.servedAppointments = 2;
    previewSummary.cancelledAppointments = 1;
    previewSummary.patientModuleConnected = true;
    previewSummary.doctorModuleConnected = true;
    previewSummary.appointmentModuleConnected = true;
    previewSummary.emergencyModuleConnected = true;
    previewSummary.storageModuleConnected = true;
    previewDash.setSummaryState(previewSummary);
    previewDash.renderToTarget(dashPreview, fonts.getRegular(), fonts.getBold());
    dashPreview.display();
    assert(dashPreview.getTexture().copyToImage().saveToFile(
        "medicore_test_output/dashboard_rendered.png"
    ));
    sf::RenderTexture largeDashboard({1920, 1080});
    largeDashboard.setView(layout::fitWindowView(largeDashboard.getSize()));
    largeDashboard.clear(theme::MainBackground);
    sidebar.render(largeDashboard, fonts.getRegular(), fonts.getBold());
    dashPreviewHeader.render(largeDashboard, fonts.getRegular(), fonts.getBold());
    previewDash.renderToTarget(largeDashboard, fonts.getRegular(), fonts.getBold());
    largeDashboard.display();
    assert(largeDashboard.getTexture().copyToImage().saveToFile(
        "medicore_test_output/dashboard_large.png"
    ));

    sf::RenderTexture rt({layout::WindowWidth, layout::WindowHeight});
    rt.clear(theme::MainBackground);
    sidebar.render(rt, fonts.getRegular(), fonts.getBold());
    Header header;
    header.setScreenInfo("Dashboard", "Hospital Management Overview", "Shared");
    header.render(rt, fonts.getRegular(), fonts.getBold());
    Card card({{272.0f, 116.0f}, {400.0f, 200.0f}}, "Sample Card", "Subtitle");
    card.render(rt, fonts.getBold());
    btn.setEnabled(true);
    btn.render(rt, fonts.getRegular());
    input.render(rt, fonts.getRegular());
    dropdown.render(rt, fonts.getRegular());
    table.render(rt, fonts.getRegular());
    StatusBadge badge(BadgeState::Saved, "Saved", {700.0f, 120.0f});
    badge.render(rt, fonts.getRegular());
    notif.show(NotificationType::Info, "Info toast");
    notif.render(rt, fonts.getRegular());
    dialog.open("Confirm", "Proceed?");
    dialog.render(rt, fonts.getRegular());
    rt.display();

    // 9. DashboardScreen visual refinement tests (0 defaults, no title clipping, Quick Action navigation, Header Refresh)
    DashboardScreen dashboard;
    const DashboardSummaryState& initialDash = dashboard.getSummaryState();
    assert(initialDash.totalPatients == 0);
    assert(initialDash.registeredDoctors == 0);
    assert(initialDash.waitingAppointments == 0);
    assert(initialDash.pendingEmergencies == 0);
    assert(!initialDash.patientModuleConnected);
    assert(!initialDash.doctorModuleConnected);
    assert(!initialDash.appointmentModuleConnected);
    assert(!initialDash.emergencyModuleConnected);
    assert(!initialDash.storageModuleConnected);

    // Check the longest label inside a stacked count card.
    const sf::FloatRect dashContent = layout::getContentAreaRect();
    assert(draw_utils::fitTextToWidth(fonts.getRegular(), "Pending Emergency Cases", 15, 250.0f) ==
           "Pending Emergency Cases");

    // Verify Header Refresh button click triggers safely
    Header dashHeader;
    dashHeader.setScreenInfo("Dashboard", "Hospital Management Overview", "");
    dashHeader.setRefreshVisible(true);
    const sf::FloatRect hb = layout::getHeaderRect();
    const int refreshX = static_cast<int>(hb.position.x + hb.size.x - layout::ContentPadding - 40.0f);
    const int refreshY = static_cast<int>(hb.size.y * 0.5f);
    dashHeader.handleEvent(makeLeftPress(refreshX, refreshY));
    assert(dashHeader.handleEvent(makeLeftRelease(refreshX, refreshY)));

    // Check the hero button and the three links below the dashboard panels.
    const float quickY = dashContent.position.y + 354 + 16 + 202 + 16 + 18;
    const ScreenId expectedTargets[4] = {
        ScreenId::Patients,
        ScreenId::Doctors,
        ScreenId::Appointments,
        ScreenId::DepartmentRouting
    };
    for (int i = 0; i < 4; ++i)
    {
        const int clickX = static_cast<int>(i == 0 ? dashContent.position.x + 90.0f : dashContent.position.x + 60 + (i - 1) * 204);
        const int clickY = static_cast<int>(i == 0 ? dashContent.position.y + 268.0f : quickY);
        dashboard.handleEvent(makeLeftPress(clickX, clickY));
        dashboard.handleEvent(makeLeftRelease(clickX, clickY));
        auto req = dashboard.consumeRequestedNavigation();
        assert(req.has_value());
        assert(*req == expectedTargets[i]);
        assert(!dashboard.consumeRequestedNavigation().has_value());
    }

    // Verify EmergencyScreen preserves title & render without crash
    EmergencyScreen emergency;
    assert(std::string(emergency.getTitle()) == "Emergency Simulation Desk");

    // 10. PatientScreen Phase 3 tests (metadata, disabled backend buttons, input, Tab, validation, Clear Form, delete dialog, capture)
    PatientScreen patientScreen;
    assert(std::string(patientScreen.getTitle()) == "Patient Management");
    assert(std::string(patientScreen.getSubtitle()) == "Register, search and manage patient records");
    assert(std::string(patientScreen.getModuleBadge()) == "AVL Tree Module");
    assert(!patientScreen.isBackendConnected());
    assert(!patientScreen.getAddButton().isEnabled());
    assert(!patientScreen.getFormSearchButton().isEnabled());
    assert(!patientScreen.getUpdateButton().isEnabled());
    assert(!patientScreen.getDeleteButton().isEnabled());
    assert(!patientScreen.getDirectorySearchButton().isEnabled());
    assert(patientScreen.getClearButton().isEnabled());

    // Focus Patient ID via mouse click inside first field, test numericOnly + Backspace + Tab cycling
    const sf::FloatRect pidBounds = patientScreen.getField(0).getBounds();
    patientScreen.handleEvent(makeLeftPress(
        static_cast<int>(pidBounds.position.x + 20.0f),
        static_cast<int>(pidBounds.position.y + 18.0f)
    ));
    assert(patientScreen.getField(0).isFocused());
    patientScreen.handleEvent(makeTextEntered('A'));  // Rejected by numericOnly
    patientScreen.handleEvent(makeTextEntered('-'));  // Rejected by numericOnly
    patientScreen.handleEvent(makeTextEntered('.'));  // Rejected by numericOnly
    patientScreen.handleEvent(makeTextEntered('2'));
    patientScreen.handleEvent(makeTextEntered('0'));
    patientScreen.handleEvent(makeTextEntered('0'));
    patientScreen.handleEvent(makeTextEntered('1'));
    patientScreen.handleEvent(makeTextEntered('9'));
    patientScreen.handleEvent(makeKeyPressed(sf::Keyboard::Key::Backspace));
    assert(patientScreen.getField(0).getText() == "2001");

    // Tab to Full Name (index 1), type whitespace-only first to verify validation rejection
    patientScreen.handleEvent(makeKeyPressed(sf::Keyboard::Key::Tab));
    assert(!patientScreen.getField(0).isFocused());
    assert(patientScreen.getField(1).isFocused());
    patientScreen.handleEvent(makeTextEntered(' '));
    patientScreen.handleEvent(makeTextEntered(' '));

    std::string err;
    assert(!patientScreen.validateForm(err));
    assert(err == "Full Name is required.");

    // Verify all 6 inputs independently via mouse click focus transfer + text entry + Clear Form independence
    auto typeAscii = [&](const char* str) {
        for (const char* p = str; *p != '\0'; ++p)
        {
            patientScreen.handleEvent(makeTextEntered(static_cast<char32_t>(*p)));
        }
    };
    auto clickRect = [&](const sf::FloatRect& r) {
        const int cx = static_cast<int>(r.position.x + 20.0f);
        const int cy = static_cast<int>(r.position.y + r.size.y * 0.5f);
        patientScreen.handleEvent(makeLeftPress(cx, cy));
        patientScreen.handleEvent(makeLeftRelease(cx, cy));
    };

    patientScreen.clearForm();
    clickRect(patientScreen.getField(0).getBounds());
    assert(patientScreen.getField(0).isFocused());
    typeAscii("2001");

    clickRect(patientScreen.getField(1).getBounds());
    assert(!patientScreen.getField(0).isFocused());
    assert(patientScreen.getField(1).isFocused());
    typeAscii("Ali Khan");

    clickRect(patientScreen.getField(2).getBounds());
    assert(!patientScreen.getField(1).isFocused());
    assert(patientScreen.getField(2).isFocused());
    typeAscii("22");

    clickRect(patientScreen.getField(3).getBounds());
    assert(!patientScreen.getField(2).isFocused());
    assert(patientScreen.getField(3).isFocused());
    typeAscii("03001234567");

    clickRect(patientScreen.getField(4).getBounds());
    assert(!patientScreen.getField(3).isFocused());
    assert(patientScreen.getField(4).isFocused());
    typeAscii("Routine visit");

    clickRect(patientScreen.getSearchInput().getBounds());
    assert(!patientScreen.getField(4).isFocused());
    assert(patientScreen.getSearchInput().isFocused());
    typeAscii("A2001"); // 'A' rejected by numericOnly

    assert(patientScreen.getField(0).getText() == "2001");
    assert(patientScreen.getField(1).getText() == "Ali Khan");
    assert(patientScreen.getField(2).getText() == "22");
    assert(patientScreen.getField(3).getText() == "03001234567");
    assert(patientScreen.getField(4).getText() == "Routine visit");
    assert(patientScreen.getSearchInput().getText() == "2001");

    // Clicking disabled Add Patient unfocuses cleanly without wiping values
    clickRect(patientScreen.getAddButton().getBounds());
    assert(!patientScreen.getSearchInput().isFocused());
    assert(patientScreen.getField(0).getText() == "2001");

    // Clicking Clear Form clears only the 5 registration fields; directory search stays independent
    clickRect(patientScreen.getClearButton().getBounds());
    for (int i = 0; i < PatientScreen::FORM_FIELD_COUNT; ++i)
    {
        assert(patientScreen.getField(i).getText().empty());
        assert(!patientScreen.getField(i).isFocused());
    }
    assert(patientScreen.getSearchInput().getText() == "2001");

    // Verify Backspace on directory search leaves clean empty state
    clickRect(patientScreen.getSearchInput().getBounds());
    assert(patientScreen.getSearchInput().isFocused());
    for (int k = 0; k < 4; ++k)
    {
        patientScreen.handleEvent(makeKeyPressed(sf::Keyboard::Key::Backspace));
    }
    assert(patientScreen.getSearchInput().getText().empty());

    // Clear Form clears all fields, errors, and focus
    const sf::FloatRect clrBounds = patientScreen.getClearButton().getBounds();
    patientScreen.handleEvent(makeLeftPress(
        static_cast<int>(clrBounds.position.x + 20.0f),
        static_cast<int>(clrBounds.position.y + 20.0f)
    ));
    patientScreen.handleEvent(makeLeftRelease(
        static_cast<int>(clrBounds.position.x + 20.0f),
        static_cast<int>(clrBounds.position.y + 20.0f)
    ));
    assert(patientScreen.getField(0).getText().empty());
    assert(patientScreen.getField(1).getText().empty());
    assert(!patientScreen.getField(1).hasError());
    assert(!patientScreen.getField(1).isFocused());

    // Test out-of-range age and zero Patient ID, then valid form with optional Contact/Notes empty
    patientScreen.handleEvent(makeLeftPress(
        static_cast<int>(pidBounds.position.x + 20.0f),
        static_cast<int>(pidBounds.position.y + 18.0f)
    ));
    patientScreen.handleEvent(makeTextEntered('0'));
    assert(!patientScreen.validateForm(err));
    assert(err == "Patient ID must be a positive integer.");

    patientScreen.clearForm();
    patientScreen.handleEvent(makeLeftPress(
        static_cast<int>(pidBounds.position.x + 20.0f),
        static_cast<int>(pidBounds.position.y + 18.0f)
    ));
    patientScreen.handleEvent(makeTextEntered('2'));
    patientScreen.handleEvent(makeTextEntered('0'));
    patientScreen.handleEvent(makeTextEntered('0'));
    patientScreen.handleEvent(makeTextEntered('1'));
    patientScreen.handleEvent(makeKeyPressed(sf::Keyboard::Key::Tab));
    patientScreen.handleEvent(makeTextEntered('A'));
    patientScreen.handleEvent(makeTextEntered('l'));
    patientScreen.handleEvent(makeTextEntered('i'));
    patientScreen.handleEvent(makeKeyPressed(sf::Keyboard::Key::Tab));
    patientScreen.handleEvent(makeTextEntered('2'));
    patientScreen.handleEvent(makeTextEntered('0'));
    patientScreen.handleEvent(makeTextEntered('0'));
    assert(!patientScreen.validateForm(err));
    assert(err == "Age must be between 0 and 150.");

    patientScreen.handleEvent(makeKeyPressed(sf::Keyboard::Key::Backspace)); // "20"
    assert(patientScreen.validateForm(err)); // Contact & Notes empty -> still valid!

    // onExit clears focus so stray keys aren't captured after switching screens
    assert(patientScreen.getField(2).isFocused());
    patientScreen.onExit();
    assert(!patientScreen.getField(2).isFocused());

    // Delete confirmation dialog presentation test (without deleting any data)
    ConfirmDialog deleteDialog;
    patientScreen.requestDeleteConfirmation(deleteDialog);
    assert(deleteDialog.isOpen());
    assert(deleteDialog.getTitle() == "Delete Patient?");
    assert(deleteDialog.getMessage() == "Are you sure you want to delete this patient record?");
    deleteDialog.close();

    // Render clean empty-state PatientScreen frame to screenshot for visual verification
    patientScreen.clearForm();
    patientScreen.setOperationFeedback(
        BadgeState::Disabled,
        "Not Connected",
        "PatientManager not connected. UI validation and Clear Form are active."
    );
    sf::RenderTexture patientPreview({layout::WindowWidth, layout::WindowHeight});
    patientPreview.clear(theme::MainBackground);
    sidebar.setActiveScreen(ScreenId::Patients);
    sidebar.render(patientPreview, fonts.getRegular(), fonts.getBold());
    Header patientHeader;
    patientHeader.setScreenInfo(
        patientScreen.getTitle(),
        patientScreen.getSubtitle(),
        patientScreen.getModuleBadge()
    );
    patientHeader.render(patientPreview, fonts.getRegular(), fonts.getBold());
    patientScreen.renderToTarget(patientPreview, fonts.getRegular(), fonts.getBold());
    patientPreview.display();
    assert(patientPreview.getTexture().copyToImage().saveToFile(
        "medicore_test_output/patient_screen_rendered.png"
    ));

    // 11. Application initialization and repeated 7-screen switching test
    Application app(std::filesystem::absolute("medicore_test_output/application_state").u8string());
    assert(app.initialize());
    assert(app.isAppointmentScreenConnected());
    for (int round = 0; round < 2; ++round)
    {
        for (ScreenId id : allScreens)
        {
            assert(app.switchScreen(id));
        }
    }
    app.shutdown();

    // 12. Manual AVLTree tests (LL, RR, LR, RL rotations, search, update, remove, sorted inorder)
    {
        AVLTree tree;
        assert(tree.isEmpty());
        assert(!tree.insert(PatientRecord{0, "Invalid", 20, "", ""}));
        assert(!tree.insert(PatientRecord{-5, "Invalid", 20, "", ""}));

        // LL rotation: 30, 20, 10
        assert(tree.insert(PatientRecord{30, "P30", 30, "", ""}));
        assert(tree.insert(PatientRecord{20, "P20", 20, "", ""}));
        assert(tree.insert(PatientRecord{10, "P10", 10, "", ""}));
        assert(tree.size() == 3);
        assert(tree.height() == 2);

        // RR rotation: 40, 50
        assert(tree.insert(PatientRecord{40, "P40", 40, "", ""}));
        assert(tree.insert(PatientRecord{50, "P50", 50, "", ""}));
        assert(!tree.insert(PatientRecord{30, "Dup", 30, "", ""}));
        assert(tree.size() == 5);
        assert(tree.height() <= 3);

        // LR & RL rotation triggers
        assert(tree.insert(PatientRecord{15, "P15", 15, "", ""}));
        assert(tree.insert(PatientRecord{45, "P45", 45, "", ""}));
        assert(tree.insert(PatientRecord{42, "P42", 42, "", ""}));
        assert(tree.size() == 8);

        PatientRecord found;
        assert(tree.search(20, found));
        assert(found.name == "P20");
        assert(tree.update(PatientRecord{20, "P20_Updated", 25, "0300", "Updated"}));
        assert(tree.search(20, found));
        assert(found.name == "P20_Updated");
        assert(found.age == 25);

        PatientRecord sorted[10];
        const int collected = tree.collectInorder(sorted, 10);
        assert(collected == 8);
        for (int i = 1; i < collected; ++i)
        {
            assert(sorted[i - 1].patientID < sorted[i].patientID);
        }

        assert(tree.remove(30)); // Two-child deletion
        assert(!tree.search(30, found));
        assert(tree.remove(10));
        assert(!tree.remove(9999));
        assert(tree.size() == 6);
        tree.clear();
        assert(tree.isEmpty());
        assert(tree.height() == 0);
    }

    // 13. PatientManager + FileManager patients.csv persistence & connected PatientScreen CRUD
    {
        const std::string testDataDir = "medicore_test_output/patient_test_data";
        std::error_code ec;
        std::filesystem::remove_all(testDataDir, ec);

        PatientManager pm;
        FileManager fm(testDataDir);
        PersistenceReport rep;
        assert(fm.loadPatients(pm, rep));
        assert(rep.missingFilesCreatedOrDefaulted);
        assert(pm.getPatientCount() == 0);

        PatientScreen connectedScreen;
        connectedScreen.bindBackend(&pm, &fm);
        assert(connectedScreen.isBackendConnected());
        assert(connectedScreen.getAddButton().isEnabled());
        assert(connectedScreen.getFormSearchButton().isEnabled());
        assert(connectedScreen.getUpdateButton().isEnabled());
        assert(connectedScreen.getDeleteButton().isEnabled());
        assert(connectedScreen.getDirectorySearchButton().isEnabled());

        auto clickOn = [&](PatientScreen& scr, const sf::FloatRect& r) {
            const int cx = static_cast<int>(r.position.x + 20.0f);
            const int cy = static_cast<int>(r.position.y + r.size.y * 0.5f);
            scr.handleEvent(makeLeftPress(cx, cy));
            scr.handleEvent(makeLeftRelease(cx, cy));
        };

        // Enter patient and click Add Patient
        clickOn(connectedScreen, connectedScreen.getNewPatientButton().getBounds());
        assert(connectedScreen.blocksNavigation());
        clickOn(connectedScreen, connectedScreen.getField(0).getBounds());
        for (char c : std::string("2001")) { connectedScreen.handleEvent(makeTextEntered(static_cast<char32_t>(c))); }
        clickOn(connectedScreen, connectedScreen.getField(1).getBounds());
        for (char c : std::string("Urwah, Ali")) { connectedScreen.handleEvent(makeTextEntered(static_cast<char32_t>(c))); }
        clickOn(connectedScreen, connectedScreen.getField(2).getBounds());
        for (char c : std::string("20")) { connectedScreen.handleEvent(makeTextEntered(static_cast<char32_t>(c))); }
        clickOn(connectedScreen, connectedScreen.getField(3).getBounds());
        for (char c : std::string("0333-1234567")) { connectedScreen.handleEvent(makeTextEntered(static_cast<char32_t>(c))); }
        clickOn(connectedScreen, connectedScreen.getField(4).getBounds());
        for (char c : std::string("Notes \"quoted\"")) { connectedScreen.handleEvent(makeTextEntered(static_cast<char32_t>(c))); }
        const auto blockedPatientSave = std::filesystem::path(testDataDir) / "patients.csv.tmp";
        assert(std::filesystem::create_directory(blockedPatientSave));
        clickOn(connectedScreen, connectedScreen.getAddButton().getBounds());
        assert(pm.getPatientCount() == 0);
        assert(connectedScreen.getFeedbackMessage().find("reverted") != std::string::npos);
        assert(std::filesystem::remove(blockedPatientSave));
        clickOn(connectedScreen, connectedScreen.getAddButton().getBounds());
        assert(pm.getPatientCount() == 1);
        assert(!connectedScreen.blocksNavigation());

        // Search via Directory Search
        clickOn(connectedScreen, connectedScreen.getSearchInput().getBounds());
        for (char c : std::string("2001")) { connectedScreen.handleEvent(makeTextEntered(static_cast<char32_t>(c))); }
        clickOn(connectedScreen, connectedScreen.getDirectorySearchButton().getBounds());
        assert(connectedScreen.getField(0).getText() == "2001");
        assert(connectedScreen.getField(1).getText() == "Urwah, Ali");
        assert(connectedScreen.getField(2).getText() == "20");
        assert(connectedScreen.getField(4).getText() == "Notes \"quoted\"");

        // Reload from patients.csv into fresh manager to confirm persistence & RFC 4180 escaping
        PatientManager pmReloaded;
        PersistenceReport loadRep;
        assert(fm.loadPatients(pmReloaded, loadRep));
        assert(loadRep.recordsLoaded == 1);
        PatientRecord reloadedRec;
        assert(pmReloaded.findPatient(2001, reloadedRec));
        assert(reloadedRec.name == "Urwah, Ali");
        assert(reloadedRec.notes == "Notes \"quoted\"");

        // Update & Delete confirmation flow
        clickOn(connectedScreen, connectedScreen.getEditPatientButton().getBounds());
        clickOn(connectedScreen, connectedScreen.getField(2).getBounds());
        connectedScreen.handleEvent(makeKeyPressed(sf::Keyboard::Key::Backspace));
        connectedScreen.handleEvent(makeTextEntered('1'));
        assert(std::filesystem::create_directory(blockedPatientSave));
        clickOn(connectedScreen, connectedScreen.getUpdateButton().getBounds());
        assert(pm.findPatient(2001, reloadedRec) && reloadedRec.age == 20);
        assert(std::filesystem::remove(blockedPatientSave));
        clickOn(connectedScreen, connectedScreen.getUpdateButton().getBounds());
        assert(pm.findPatient(2001, reloadedRec));
        assert(reloadedRec.age == 21);

        clickOn(connectedScreen, connectedScreen.getDeleteButton().getBounds());
        auto pendingDel = connectedScreen.consumePendingDeletePrompt();
        assert(pendingDel.has_value() && *pendingDel == 2001);
        assert(connectedScreen.confirmPendingDelete());
        assert(pm.getPatientCount() == 0);

        // Search missing ID clears stale form details (SRS 9.2)
        clickOn(connectedScreen, connectedScreen.getField(1).getBounds());
        connectedScreen.handleEvent(makeTextEntered('X'));
        clickOn(connectedScreen, connectedScreen.getSearchInput().getBounds());
        for (int k = 0; k < 4; ++k) { connectedScreen.handleEvent(makeKeyPressed(sf::Keyboard::Key::Backspace)); }
        for (char c : std::string("9999")) { connectedScreen.handleEvent(makeTextEntered(static_cast<char32_t>(c))); }
        clickOn(connectedScreen, connectedScreen.getDirectorySearchButton().getBounds());
        assert(connectedScreen.getField(1).getText().empty());

        std::filesystem::remove_all(testDataDir, ec);
    }

    // 14. AppointmentScreen + AppointmentManager + CircularQueue + Dashboard + Persistence GUI workflow
    {
        const std::string testApptDir = "medicore_test_output/appt_gui_test_data";
        std::error_code ec;
        std::filesystem::remove_all(testApptDir, ec);

        PatientManager pm;
        assert(pm.addPatient(PatientRecord{2001, "Ali Khan", 22, "0300-1111111", "Routine"}));
        assert(pm.addPatient(PatientRecord{2002, "Sara Ahmed", 29, "0300-2222222", "Follow-up"}));

        AppointmentManager am(&pm, CircularQueue<Appointment>::DEFAULT_CAPACITY);
        FileManager fm(testApptDir);
        PersistenceReport rep;
        assert(fm.savePatients(pm, rep));
        assert(fm.loadAppointments(am, rep));
        assert(rep.missingFilesCreatedOrDefaulted);

        AppointmentScreen apptScreen;
        apptScreen.bindBackend(&am, &pm, &fm);
        assert(apptScreen.isBackendConnected());
        assert(apptScreen.getDisplayedQueueCount() == 0);
        assert(apptScreen.getPreviewMessage() == "No appointments waiting.");

        auto clickOnBtn = [&](const gui::Button& b) {
            const sf::FloatRect r = b.getBounds();
            const int cx = static_cast<int>(r.position.x + r.size.x * 0.5f);
            const int cy = static_cast<int>(r.position.y + r.size.y * 0.5f);
            apptScreen.handleEvent(makeLeftPress(cx, cy));
            apptScreen.handleEvent(makeLeftRelease(cx, cy));
        };
        auto clickInput = [&](const gui::TextInput& in) {
            const sf::FloatRect r = in.getBounds();
            const int cx = static_cast<int>(r.position.x + 20.0f);
            const int cy = static_cast<int>(r.position.y + r.size.y * 0.5f);
            apptScreen.handleEvent(makeLeftPress(cx, cy));
            apptScreen.handleEvent(makeLeftRelease(cx, cy));
        };
        auto typeText = [&](const char* str) {
            for (const char* p = str; *p != '\0'; ++p)
            {
                apptScreen.handleEvent(makeTextEntered(static_cast<char32_t>(*p)));
            }
        };

        // Empty Serve Next safely rejected
        clickOnBtn(apptScreen.getServeNextButton());
        assert(am.isQueueEmpty());
        assert(apptScreen.getFeedbackMessage() == "No appointments waiting.");

        // Check in A-01 for Patient 2001
        clickInput(apptScreen.getAppointmentIdInput());
        typeText("1");
        apptScreen.handleEvent(makeKeyPressed(sf::Keyboard::Key::Tab));
        assert(apptScreen.getPatientIdInput().isFocused());
        typeText("2001");
        clickOnBtn(apptScreen.getCheckInButton());
        assert(am.getQueuedCount() == 1);
        assert(apptScreen.getDisplayedQueueCount() == 1);
        assert(apptScreen.consumeStateChanged());

        // Preview Next keeps queue count at 1
        clickOnBtn(apptScreen.getPreviewNextButton());
        assert(am.getQueuedCount() == 1);
        assert(apptScreen.getPreviewMessage().find("A-01") != std::string::npos);

        // Check in A-02 for Patient 2002 and verify Dashboard summary mirrors AppointmentManager waiting count
        clickInput(apptScreen.getAppointmentIdInput());
        typeText("2");
        clickInput(apptScreen.getPatientIdInput());
        typeText("2002");
        clickOnBtn(apptScreen.getCheckInButton());
        assert(am.getQueuedCount() == 2);
        assert(apptScreen.getDisplayedQueueCount() == 2);

        DashboardScreen syncedDash;
        DashboardSummaryState syncedState;
        syncedState.totalPatients = pm.getPatientCount();
        syncedState.patientModuleConnected = true;
        syncedState.waitingAppointments = am.getQueuedCount();
        syncedState.appointmentModuleConnected = true;
        syncedDash.setSummaryState(syncedState);
        assert(syncedDash.getSummaryState().waitingAppointments == 2);
        assert(syncedDash.getSummaryState().appointmentModuleConnected);

        // Render populated AppointmentScreen to preview PNG
        sf::RenderTexture apptPreview({layout::WindowWidth, layout::WindowHeight});
        apptPreview.clear(theme::MainBackground);
        sidebar.setActiveScreen(ScreenId::Appointments);
        sidebar.render(apptPreview, fonts.getRegular(), fonts.getBold());
        Header apptHeader;
        apptHeader.setScreenInfo(
            apptScreen.getTitle(),
            apptScreen.getSubtitle(),
            apptScreen.getModuleBadge()
        );
        apptHeader.render(apptPreview, fonts.getRegular(), fonts.getBold());
        apptScreen.renderToTarget(apptPreview, fonts.getRegular(), fonts.getBold());
        apptPreview.display();
        assert(apptPreview.getTexture().copyToImage().saveToFile(
            "medicore_test_output/appointment_screen_rendered.png"
        ));

        // Invalid Patient ID rejected
        clickInput(apptScreen.getAppointmentIdInput());
        typeText("3");
        clickInput(apptScreen.getPatientIdInput());
        typeText("9999");
        clickOnBtn(apptScreen.getCheckInButton());
        assert(am.getQueuedCount() == 2);

        // Duplicate Appointment ID rejected
        clickOnBtn(apptScreen.getClearButton());
        clickInput(apptScreen.getAppointmentIdInput());
        typeText("1");
        clickInput(apptScreen.getPatientIdInput());
        typeText("2002");
        clickOnBtn(apptScreen.getCheckInButton());
        assert(am.getQueuedCount() == 2);

        // Serve Next serves A-01, leaving A-02 at front
        clickOnBtn(apptScreen.getServeNextButton());
        assert(am.getQueuedCount() == 1);
        Appointment newFront;
        assert(am.peekNextAppointment(newFront));
        assert(newFront.appointmentID == 2);
        assert(apptScreen.getDisplayedQueueCount() == 1);

        // Check in A-03 and cancel A-03 via Cancel Appt button while keeping A-02 waiting
        clickOnBtn(apptScreen.getClearButton());
        clickInput(apptScreen.getAppointmentIdInput());
        typeText("3");
        clickInput(apptScreen.getPatientIdInput());
        typeText("2001");
        clickOnBtn(apptScreen.getCheckInButton());
        assert(am.getQueuedCount() == 2);

        clickInput(apptScreen.getAppointmentIdInput());
        typeText("3");
        clickOnBtn(apptScreen.getCancelButton());
        assert(am.getQueuedCount() == 1);
        assert(am.getHistoryCount() == 2);

        // Simulate save/close/reopen reload preserving A-02 in FIFO order and A-01/A-03 history
        PatientManager pmReopened;
        PersistenceReport r1;
        assert(fm.loadPatients(pmReopened, r1));
        AppointmentManager amReopened(&pmReopened, CircularQueue<Appointment>::DEFAULT_CAPACITY);
        PersistenceReport r2;
        assert(fm.loadAppointments(amReopened, r2));
        assert(amReopened.getQueuedCount() == 1);
        assert(amReopened.getHistoryCount() == 2);
        Appointment reloadedFront;
        assert(amReopened.peekNextAppointment(reloadedFront));
        assert(reloadedFront.appointmentID == 2);

        // Both IDs share the first nine digits. Cancel only the selected 10-digit ID.
        Appointment added;
        assert(am.enqueueAppointmentWithID(1234567890, 2001, added));
        assert(am.enqueueAppointmentWithID(123456789, 2002, added));
        assert(fm.saveAppointments(am, rep));
        apptScreen.refreshQueueView();
        const auto table = apptScreen.getQueueTable().getBounds();
        const int rowX = static_cast<int>(table.position.x) + 12;
        const int rowY = static_cast<int>(table.position.y) + 88;
        apptScreen.handleEvent(makeLeftPress(rowX, rowY));
        apptScreen.handleEvent(makeLeftRelease(rowX, rowY));
        assert(apptScreen.getAppointmentIdInput().getText() == "1234567890");

        const auto blockedSave = std::filesystem::path(testApptDir) / "appointments.csv.tmp";
        assert(std::filesystem::create_directory(blockedSave));
        clickOnBtn(apptScreen.getCancelButton());
        clickOnBtn(apptScreen.getServeNextButton());
        assert(am.getQueuedCount() == 3 && am.getHistoryCount() == 2);
        assert(am.peekNextAppointment(newFront) && newFront.appointmentID == 2);
        assert(apptScreen.getFeedbackMessage().find("reverted") != std::string::npos);
        assert(fm.loadAppointments(amReopened, rep));
        assert(amReopened.getQueuedCount() == 3 && amReopened.getHistoryCount() == 2);
        assert(std::filesystem::remove(blockedSave));
        clickOnBtn(apptScreen.getCancelButton());
        Appointment waiting[3];
        assert(am.listQueuedAppointments(waiting, 3) == 2);
        assert(waiting[0].appointmentID == 2 && waiting[1].appointmentID == 123456789);

        std::filesystem::remove_all(testApptDir, ec);
    }

    // 15. Routing and doctor directory, including startup defaults and CSV reload.
    {
        const std::string testDir = "medicore_test_output/routing_doctor_data";
        std::filesystem::create_directories(testDir);
        std::filesystem::remove(testDir + "/departments.csv");
        std::filesystem::remove(testDir + "/department_edges.csv");
        std::filesystem::remove(testDir + "/doctors.csv");

        FileManager files(testDir);
        PersistenceReport report;
        DepartmentGraph graph;
        assert(files.loadDepartments(graph, report) && report.missingFilesCreatedOrDefaulted);
        assert(graph.departmentCount() == 7);
        assert(files.loadDepartmentEdges(graph, report) && report.recordsLoaded == 10);
        assert(graph.hasEdge(0, 2) && graph.hasEdge(2, 0));
        assert(!graph.hasEdge(0, 5) && !graph.hasEdge(5, 0));
        int parents[DepartmentGraph::MAX_DEPARTMENTS];
        int path[DepartmentGraph::MAX_DEPARTMENTS];
        assert(graph.BFS(0, 3, parents, DepartmentGraph::MAX_DEPARTMENTS));
        assert(graph.reconstructPath(0, 3, parents, path, DepartmentGraph::MAX_DEPARTMENTS) == 3);
        assert(path[0] == 0 && path[1] == 1 && path[2] == 3);
        assert(graph.reconstructPath(0, 3, parents, path, 2) == 0);
        assert(graph.BFS(0, 0, parents, DepartmentGraph::MAX_DEPARTMENTS) && parents[0] == -1);
        assert(graph.reconstructPath(0, 0, parents, path, 1) == 1 && path[0] == 0);
        assert(!graph.BFS(0, 31, parents, DepartmentGraph::MAX_DEPARTMENTS));
        assert(graph.addDepartment({31, "Observation"}));
        assert(!graph.BFS(0, 31, parents, DepartmentGraph::MAX_DEPARTMENTS));
        assert(graph.addEdge(31, 0, false));

        RoutingScreen routing;
        routing.bindBackend(graph);
        assert(routing.findRoute(31, 0));
        assert(!routing.findRoute(0, 31));

        assert(files.saveDepartments(graph, report));
        assert(files.saveDepartmentEdges(graph, report));
        DepartmentGraph fromDisk;
        assert(files.loadDepartments(fromDisk, report) && fromDisk.departmentCount() == 8);
        assert(files.loadDepartmentEdges(fromDisk, report) && report.recordsLoaded == 11);
        assert(fromDisk.hasEdge(31, 0) && !fromDisk.hasEdge(0, 31));

        DoctorManager doctors(&fromDisk);
        assert(files.loadDoctors(doctors, report) && doctors.getDoctorCount() == 0);
        assert(doctors.addDoctor({102, "Ali Khan", "Radiology", 5}));
        assert(doctors.addDoctor({112, "Sara Ahmed", "Cardiology", 3}));
        assert(doctors.addDoctor({132, "Ahmed, Khan", "Neurology", 4}));
        assert(!doctors.addDoctor({102, "Duplicate", "Lab", 6}));
        assert(!doctors.addDoctor({42, "Invalid department", "Lab", 30}));
        DoctorRecord chain[3];
        assert(doctors.getBucketEntries(2, chain, 3) == 3);
        assert(chain[0].doctorID == 102 && chain[1].doctorID == 112 && chain[2].doctorID == 132);
        assert(doctors.getNonEmptyBucketCount() == 1);
        assert(files.saveDoctors(doctors, report) && report.recordsSaved == 3);

        DoctorScreen doctorScreen;
        doctorScreen.bindBackend(doctors, fromDisk, files);
        doctorScreen.onEnter();
        const auto p = layout::getContentAreaRect().position;
        const auto click = [&](int x, int y)
        {
            doctorScreen.handleEvent(makeLeftPress(static_cast<int>(p.x) + x, static_cast<int>(p.y) + y));
            doctorScreen.handleEvent(makeLeftRelease(static_cast<int>(p.x) + x, static_cast<int>(p.y) + y));
        };
        const auto type = [&](const std::string& text)
        {
            for (char letter : text) doctorScreen.handleEvent(makeTextEntered(static_cast<char32_t>(letter)));
        };
        click(786, 114); // Open Add Doctor.
        click(325, 160);
        type("140");
        click(325, 230);
        type("Demo Doctor");
        click(325, 300);
        type("Reception");
        click(325, 370);
        type("1");
        click(380, 430);
        assert(doctors.getDoctorCount() == 4 && doctors.doctorExists(140));

        click(736, 412); // Open the selected doctor's edit popup.
        click(325, 300);
        for (int i = 0; i < 9; ++i) doctorScreen.handleEvent(makeKeyPressed(sf::Keyboard::Key::Backspace));
        type("Intake");
        click(380, 430);
        assert(doctors.findDoctor(140, chain[0]) && chain[0].specialty == "Intake");

        click(84, 114);
        type("112");
        click(245, 114);
        click(900, 411);
        doctorScreen.handleEvent(makeKeyPressed(sf::Keyboard::Key::Escape));
        assert(doctors.doctorExists(112));
        click(900, 411);
        // Confirm the removal of the middle doctor in collision bucket 2.
        const int dialogRight = static_cast<int>(layout::WindowWidth + 480) / 2;
        const int dialogBottom = static_cast<int>(layout::WindowHeight + 230) / 2;
        doctorScreen.handleEvent(makeLeftPress(dialogRight - 84, dialogBottom - 41));
        doctorScreen.handleEvent(makeLeftRelease(dialogRight - 84, dialogBottom - 41));
        assert(!doctors.doctorExists(112));
        assert(doctors.findDoctor(132, chain[0]) && chain[0].name == "Ahmed, Khan");
        assert(files.saveDoctors(doctors, report) && report.recordsSaved == 3);
        {
            std::ofstream malformed(testDir + "/doctors.csv", std::ios::app);
            malformed << "102,Duplicate,Radiology,5\n141,Invalid,Neurology,30\n";
        }
        DoctorManager reloaded(&fromDisk);
        assert(files.loadDoctors(reloaded, report) && report.recordsLoaded == 3);
        assert(report.skippedDuplicateIDs == 1 && report.skippedInvalidReferences == 1);
        assert(!reloaded.doctorExists(112));
        assert(reloaded.findDoctor(140, chain[0]) && chain[0].specialty == "Intake");
        assert(reloaded.findDoctor(132, chain[0]) && chain[0].name == "Ahmed, Khan");
        click(786, 114);
        click(325, 160);
        type("140");
        click(610, 430); // Clear the add form.
        doctorScreen.handleEvent(makeKeyPressed(sf::Keyboard::Key::Escape));
        assert(doctors.doctorExists(140));

        sf::RenderTexture doctorPreview({layout::WindowWidth, layout::WindowHeight});
        doctorPreview.clear(theme::MainBackground);
        sidebar.setActiveScreen(ScreenId::Doctors);
        sidebar.render(doctorPreview, fonts.getRegular(), fonts.getBold());
        Header reviewHeader;
        reviewHeader.setScreenInfo(doctorScreen.getTitle(), doctorScreen.getSubtitle(), doctorScreen.getModuleBadge());
        reviewHeader.render(doctorPreview, fonts.getRegular(), fonts.getBold());
        doctorScreen.renderToTarget(doctorPreview, fonts.getRegular(), fonts.getBold());
        doctorPreview.display();
        assert(doctorPreview.getTexture().copyToImage().saveToFile("medicore_test_output/doctor_review.png"));

        sf::RenderTexture routingPreview({layout::WindowWidth, layout::WindowHeight});
        routingPreview.clear(theme::MainBackground);
        sidebar.setActiveScreen(ScreenId::DepartmentRouting);
        sidebar.render(routingPreview, fonts.getRegular(), fonts.getBold());
        DepartmentGraph standardFloor;
        standardFloor.seedDefaultDepartments();
        standardFloor.seedDefaultEdges();
        RoutingScreen floorPlan;
        floorPlan.bindBackend(standardFloor);
        // Distance in edges, using the approved department IDs as row and column indices.
        const int hops[7][7] = {
            {0, 1, 1, 2, 2, 2, 2},
            {1, 0, 1, 1, 2, 2, 1},
            {1, 1, 0, 2, 1, 1, 2},
            {2, 1, 2, 0, 2, 1, 1},
            {2, 2, 1, 2, 0, 1, 3},
            {2, 2, 1, 1, 1, 0, 2},
            {2, 1, 2, 1, 3, 2, 0}
        };
        // Every ordered pair, including the reverse route and a zero-hop trip.
        for (int from = 0; from < 7; ++from)
            for (int to = 0; to < 7; ++to)
            {
                int stops[7];
                const int count = standardFloor.findShortestPath(from, to, stops, 7);
                assert(count == hops[from][to] + 1);
                assert(stops[0] == from && stops[count - 1] == to);
                for (int i = 1; i < count; ++i)
                    assert(standardFloor.hasEdge(stops[i - 1], stops[i]));
                assert(floorPlan.findRoute(from, to));
                assert(floorPlan.isAnimating() == (from != to));
                floorPlan.update(30.0f);
                assert(!floorPlan.isAnimating());
            }
        assert(!floorPlan.findRoute(0, 31));
        assert(!floorPlan.isAnimating());
        assert(floorPlan.findRoute(0, 3));
        floorPlan.update(1.0f);
        assert(floorPlan.isAnimating());
        reviewHeader.setScreenInfo(floorPlan.getTitle(), floorPlan.getSubtitle(), floorPlan.getModuleBadge());
        reviewHeader.render(routingPreview, fonts.getRegular(), fonts.getBold());
        floorPlan.renderToTarget(routingPreview, fonts.getRegular(), fonts.getBold());
        routingPreview.display();
        assert(routingPreview.getTexture().copyToImage().saveToFile("medicore_test_output/routing_review.png"));
        const auto clickMap = [&](int x, int y)
        {
            x += static_cast<int>(p.x);
            y += static_cast<int>(p.y);
            floorPlan.handleEvent(makeLeftPress(x, y));
            floorPlan.handleEvent(makeLeftRelease(x, y));
        };
        floorPlan.update(15.0f);
        assert(!floorPlan.isAnimating());
        clickMap(760, 55); // Replay the same path.
        assert(floorPlan.isAnimating());
        clickMap(940, 55); // Reset while moving.
        clickMap(760, 55);
        assert(!floorPlan.isAnimating());
        clickMap(153, 348); // Emergency entrance
        clickMap(402, 394); // Cardiology entrance
        clickMap(570, 55);
        assert(floorPlan.isAnimating());
        clickMap(100, 55);
        floorPlan.handleEvent(makeKeyPressed(sf::Keyboard::Key::Backspace));
        assert(!floorPlan.isAnimating()); // Edited IDs must clear the old route.

        // Review every corridor at the same zoom, without any saved patient data.
        sf::RenderTexture sheet({1380, 2400});
        sheet.clear(theme::MainBackground);
        int cell = 0;
        for (const auto& hall : floor_plan::Corridors)
        {
            assert(hall.turnCount <= floor_plan::MaxTurns);
            assert(standardFloor.hasEdge(hall.from, hall.to));
            assert(floorPlan.findRoute(hall.from, hall.to));
            floorPlan.update(10.0f);
            sf::View mapView(sf::FloatRect({p.x, p.y + 136}, {690, 480}));
            mapView.setViewport({{(cell % 2) * 0.5f, (cell / 2) * 0.2f}, {0.5f, 0.2f}});
            mapView.setScissor(mapView.getViewport());
            sheet.setView(mapView);
            floorPlan.renderToTarget(sheet, fonts.getRegular(), fonts.getBold());
            ++cell;
        }
        assert(cell == 10);
        sheet.display();
        assert(sheet.getTexture().copyToImage().saveToFile("medicore_test_output/corridors.png"));
    }

    // 16. Emergency desk and Data & Settings buttons use the real module state.
    {
        const std::string directory = "medicore_test_output/emergency_gui";
        PatientManager patients;
        assert(patients.addPatient({7, "Demo Patient", 28, "", ""}));
        DepartmentGraph graph;
        graph.seedDefaultDepartments();
        graph.seedDefaultEdges();
        FileManager files(directory);
        EmergencyManager emergencies(&patients, &graph);
        EmergencyScreen emergency;
        emergency.bindBackend(emergencies, graph, files);
        emergency.onEnter();

        const auto p = layout::getContentAreaRect().position;
        const auto click = [&](IScreen& screen, int x, int y)
        {
            screen.handleEvent(makeLeftPress(static_cast<int>(p.x) + x, static_cast<int>(p.y) + y));
            screen.handleEvent(makeLeftRelease(static_cast<int>(p.x) + x, static_cast<int>(p.y) + y));
        };
        click(emergency, 48, 193);
        emergency.handleEvent(makeTextEntered(U'7'));
        click(emergency, 48, 266);
        click(emergency, 48, 451); // Critical simulation, score 100.
        click(emergency, 48, 339);
        emergency.handleEvent(makeTextEntered(U'3'));
        click(emergency, 48, 414);
        assert(emergencies.getActiveCaseCount() == 1);
        EmergencyCase root;
        assert(emergencies.peekHighestPriorityCase(root) && root.priorityScore == 100);
        click(emergency, 48, 469);
        assert(emergencies.getActiveCaseCount() == 1);
        EmergencyCase second;
        assert(emergencies.addSimulationCase(7, DemoEmergencyCategory::CriticalSimulation, 5, second));
        const auto blockedSave = std::filesystem::path(directory) / "emergencies.csv.tmp";
        assert(std::filesystem::create_directory(blockedSave));
        click(emergency, 48, 414);
        assert(emergencies.getActiveCaseCount() == 2);
        click(emergency, 220, 469);
        assert(emergencies.peekHighestPriorityCase(root) && root.caseID == 1);
        click(emergency, 48, 523);
        assert(!emergency.consumeRouteDestination());
        click(emergency, 930, 100); // Dispatch History
        click(emergency, 930, 503);
        assert(!emergency.consumeHistoryRoute()); // A reverted dispatch has no history row.
        assert(std::filesystem::remove(blockedSave));
        click(emergency, 220, 469);
        assert(emergencies.peekHighestPriorityCase(root) && root.caseID == second.caseID);
        click(emergency, 48, 523);
        assert(emergency.consumeRouteDestination() == 3);
        assert(!emergency.consumeRouteDestination());

        click(emergency, 220, 469);
        assert(emergencies.isHeapEmpty());
        click(emergency, 930, 503); // Newest dispatch is selected.
        const auto newest = emergency.consumeHistoryRoute();
        assert(newest && newest->length == 3 && newest->departments[2] == 5);
        assert(!emergency.consumeHistoryRoute());

        emergency.onExit();
        emergency.onEnter();
        click(emergency, 456, 235); // Second row is the older dispatch.
        click(emergency, 930, 503);
        const auto older = emergency.consumeHistoryRoute();
        assert(older && older->length == 3 && older->departments[0] == 0 &&
               older->departments[1] == 1 && older->departments[2] == 3);
        sf::RenderTexture historyPreview({layout::WindowWidth, layout::WindowHeight});
        historyPreview.clear(theme::MainBackground);
        emergency.renderToTarget(historyPreview, fonts.getRegular(), fonts.getBold());
        historyPreview.display();
        assert(historyPreview.getTexture().copyToImage().saveToFile("medicore_test_output/dispatch_history.png"));

        RoutingScreen dispatchMap;
        dispatchMap.bindBackend(graph);
        assert(dispatchMap.showRecordedRoute(older->departments, older->length));
        assert(dispatchMap.isAnimating());
        assert(graph.removeEdge(1, 3));
        assert(!dispatchMap.showRecordedRoute(older->departments, older->length));
        assert(!dispatchMap.isAnimating());
        PersistenceReport report;
        assert(files.loadEmergencies(emergencies, report) && report.recordsLoaded == 0);

        DataScreen dataScreen;
        click(dataScreen, 780, 101);
        assert(dataScreen.consumeAction() == DataScreen::Action::Save);
        click(dataScreen, 780, 155);
        assert(dataScreen.consumeAction() == DataScreen::Action::Reload);
        click(dataScreen, 780, 209);
        assert(!dataScreen.consumeAction());
        dataScreen.handleEvent(makeKeyPressed(sf::Keyboard::Key::Escape));
        assert(!dataScreen.consumeAction());
    }

    // 17. Resize mapping, trace integrity and the two added screens.
    {
        const sf::View narrow = layout::fitWindowView({900, 740});
        const sf::View wide = layout::fitWindowView({1920, 900});
        assert(narrow.getViewport().position.y > 0.0f && narrow.getViewport().size.x == 1.0f);
        assert(wide.getViewport().position.x > 0.0f && wide.getViewport().size.y == 1.0f);

        AppController live("medicore_test_output/screen_reports");
        std::filesystem::create_directories(live.files().getDataDirectory());
        live.seedDefaultDepartments();
        live.patients().addPatient({30, "Review patient", 24, "", ""});
        live.patients().addPatient({20, "Review patient", 24, "", ""});
        live.patients().addPatient({10, "Review patient", 24, "", ""});
        int nodes[7];
        live.patients().snapshotTree(nodes, 7);
        assert(nodes[0] == 20 && nodes[1] == 10 && nodes[2] == 30);
        assert(live.patients().getLastTreeRotationCount() == 1);
        DepartmentGraph::VisitTrace trace;
        int parents[DepartmentGraph::MAX_DEPARTMENTS];
        assert(live.departments().BFS(0, 3, parents, DepartmentGraph::MAX_DEPARTMENTS, &trace));
        assert(trace.count > 1 && trace.order[0] == 0 && trace.order[trace.count - 1] == 3);

        Appointment appointment;
        assert(live.appointments().enqueueAppointment(20, appointment));
        EmergencyCase item;
        assert(live.emergencies().addSimulationCase(10, DemoEmergencyCategory::RoutineCheck, 0, item));
        assert(live.emergencies().addSimulationCase(10, DemoEmergencyCategory::CriticalSimulation, 3, item));
        assert(live.emergencies().getLastHeapSwapCount() == 1);
        assert(live.doctors().addDoctor({102, "Review doctor", "Demo specialty", 0}));

        const auto p = layout::getContentAreaRect().position;
        const auto click = [&](IScreen& screen, int x, int y)
        {
            screen.handleEvent(makeLeftPress(static_cast<int>(p.x) + x, static_cast<int>(p.y) + y));
            screen.handleEvent(makeLeftRelease(static_cast<int>(p.x) + x, static_cast<int>(p.y) + y));
        };
        DsaMonitorScreen monitor;
        monitor.bindBackend(live);
        monitor.onEnter();
        click(monitor, 820, 145);
        click(monitor, 820, 226);
        monitor.handleEvent(makeTextEntered(U'5'));
        click(monitor, 820, 280);
        monitor.update(1.0f);
        assert(!live.patients().patientExists(5) && live.patients().getPatientCount() == 3);

        ReportsScreen reports;
        reports.bindBackend(live);
        reports.onEnter();
        click(reports, 980, 18);
        bool foundReport = false;
        for (const auto& entry : std::filesystem::directory_iterator(live.files().getDataDirectory()))
        {
            if (entry.path().filename().string().find("medicore-report-") != 0) continue;
            std::ifstream report(entry.path());
            const std::string contents{std::istreambuf_iterator<char>(report), std::istreambuf_iterator<char>()};
            if (contents.find("Patients,3\n") != std::string::npos &&
                contents.find("Critical simulation (simulated),1\n") != std::string::npos) foundReport = true;
        }
        assert(foundReport);

        sf::RenderTexture review({layout::WindowWidth, layout::WindowHeight});
        Header headerReview;
        auto renderReview = [&](auto& screen, ScreenId id, const char* filename)
        {
            review.clear(theme::MainBackground);
            sidebar.setActiveScreen(id);
            sidebar.render(review, fonts.getRegular(), fonts.getBold());
            headerReview.setScreenInfo(screen.getTitle(), screen.getSubtitle(), screen.getModuleBadge());
            headerReview.setRefreshVisible(id == ScreenId::Dashboard);
            headerReview.render(review, fonts.getRegular(), fonts.getBold());
            screen.renderToTarget(review, fonts.getRegular(), fonts.getBold());
            review.display();
            assert(review.getTexture().copyToImage().saveToFile(filename));
        };
        renderReview(monitor, ScreenId::DsaMonitor, "medicore_test_output/dsa_review.png");
        renderReview(reports, ScreenId::Reports, "medicore_test_output/reports_review.png");

        // Exercise the same text and table layout at a maximized window size.
        assert(fonts.getRegular().isSmooth() && fonts.getBold().isSmooth());
        sf::ContextSettings settings;
        settings.antiAliasingLevel = 4;
        assert(review.resize({1920, 1080}, settings));
        review.setView(layout::fitWindowView(review.getSize()));
        EmergencyScreen desk;
        desk.bindBackend(live.emergencies(), live.departments(), live.files());
        renderReview(desk, ScreenId::EmergencyDesk, "medicore_test_output/emergency_large.png");
        DataScreen storage;
        PersistenceReport example;
        example.summaryMessage = "No saved emergency cases yet.";
        storage.setReport("data", example, true);
        renderReview(storage, ScreenId::DataAndSettings, "medicore_test_output/settings_large.png");
        RoutingScreen route;
        route.bindBackend(live.departments());
        assert(route.findRoute(0, 3));
        route.update(12.0f);
        renderReview(route, ScreenId::DepartmentRouting, "medicore_test_output/route_large.png");
        assert(review.resize({1100, 666}, settings));
        review.setView(layout::fitWindowView(review.getSize()));
        renderReview(desk, ScreenId::EmergencyDesk, "medicore_test_output/emergency_restored.png");

        // Review the real render functions with fictional data at both sizes.
        DashboardScreen finalDashboard;
        finalDashboard.setSummaryState(previewSummary);
        PatientScreen finalPatient;
        finalPatient.bindBackend(&live.patients(), &live.files());
        DoctorScreen finalDoctor;
        finalDoctor.bindBackend(live.doctors(), live.departments(), live.files());
        AppointmentScreen finalAppointment;
        finalAppointment.bindBackend(&live.appointments(), &live.patients(), &live.files());
        click(finalPatient, 58, 230);
        click(finalDoctor, 58, 294);
        for (const auto resolution : {sf::Vector2u{1920, 1080}, sf::Vector2u{1100, 666}})
        {
            assert(review.resize(resolution, settings));
            review.setView(layout::fitWindowView(review.getSize()));
            const std::string suffix = resolution.x == 1920 ? "_max.png" : "_restored.png";
            const auto capture = [&](auto& screen, ScreenId id, const char* name)
            {
                const auto filename = std::string("medicore_test_output/final_") + name + suffix;
                renderReview(screen, id, filename.c_str());
            };
            capture(finalDashboard, ScreenId::Dashboard, "01_dashboard");
            capture(finalPatient, ScreenId::Patients, "02_patients");
            capture(finalDoctor, ScreenId::Doctors, "03_doctors");
            capture(finalAppointment, ScreenId::Appointments, "04_appointments");
            capture(desk, ScreenId::EmergencyDesk, "05_emergency");
            capture(route, ScreenId::DepartmentRouting, "06_routing");
            capture(monitor, ScreenId::DsaMonitor, "07_monitor");
            capture(reports, ScreenId::Reports, "08_reports");
            capture(storage, ScreenId::DataAndSettings, "09_settings");
        }
        click(finalPatient, 748, 380);
        renderReview(finalPatient, ScreenId::Patients, "medicore_test_output/patient_editor.png");
        finalPatient.handleEvent(makeKeyPressed(sf::Keyboard::Key::Escape));
        click(finalDoctor, 735, 412);
        renderReview(finalDoctor, ScreenId::Doctors, "medicore_test_output/doctor_editor.png");
        finalDoctor.handleEvent(makeKeyPressed(sf::Keyboard::Key::Escape));
    }

    const auto pathFixture = std::filesystem::absolute("medicore_test_output/path_fixture");
    std::filesystem::create_directories(pathFixture / "build" / "bin");
    std::ofstream(pathFixture / "CMakeLists.txt").close();
    assert(resolveDataDirectory(pathFixture / "build" / "bin") == pathFixture / "data");
    assert(resolveDataDirectory(pathFixture / "package") == pathFixture / "package" / "data");
    std::cout << "ALL_GUI_FOUNDATION_TESTS_PASSED\n";
    return 0;
}
