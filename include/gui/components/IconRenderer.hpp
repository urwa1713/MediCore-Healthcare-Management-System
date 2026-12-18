#pragma once

#include <SFML/Graphics/Color.hpp>
#include <SFML/Graphics/RenderTarget.hpp>
#include <SFML/System/Vector2.hpp>

namespace medicore::gui::icons
{

// Unified 20-22px (or scaled) outline icon set with consistent stroke thickness & rounded caps
void drawHouse(sf::RenderTarget& target, sf::Vector2f topLeft, float size, sf::Color color, float stroke = 1.8f);
void drawPatientsTwo(sf::RenderTarget& target, sf::Vector2f topLeft, float size, sf::Color color, float stroke = 1.8f);
void drawPersonSingle(sf::RenderTarget& target, sf::Vector2f topLeft, float size, sf::Color color, float stroke = 1.8f);
void drawPersonPlus(sf::RenderTarget& target, sf::Vector2f topLeft, float size, sf::Color color, float stroke = 1.8f);
void drawDoctorProfile(sf::RenderTarget& target, sf::Vector2f topLeft, float size, sf::Color color, float stroke = 1.8f);
void drawDocumentPerson(sf::RenderTarget& target, sf::Vector2f topLeft, float size, sf::Color color, float stroke = 1.8f);
void drawStethoscope(sf::RenderTarget& target, sf::Vector2f topLeft, float size, sf::Color color, float stroke = 1.8f);
void drawSearchMedical(sf::RenderTarget& target, sf::Vector2f topLeft, float size, sf::Color color, float stroke = 1.8f);
void drawCalendar(sf::RenderTarget& target, sf::Vector2f topLeft, float size, sf::Color color, float stroke = 1.8f);
void drawCalendarCheck(sf::RenderTarget& target, sf::Vector2f topLeft, float size, sf::Color color, float stroke = 1.8f);
void drawCalendarClock(sf::RenderTarget& target, sf::Vector2f topLeft, float size, sf::Color color, float stroke = 1.8f);
void drawSiren(sf::RenderTarget& target, sf::Vector2f topLeft, float size, sf::Color color, float stroke = 1.8f);
void drawRouteBranch(sf::RenderTarget& target, sf::Vector2f topLeft, float size, sf::Color color, float stroke = 1.8f);
void drawGear(sf::RenderTarget& target, sf::Vector2f topLeft, float size, sf::Color color, float stroke = 1.8f);
void drawDatabaseCylinder(sf::RenderTarget& target, sf::Vector2f topLeft, float size, sf::Color color, float stroke = 1.8f);
void drawRefresh(sf::RenderTarget& target, sf::Vector2f topLeft, float size, sf::Color color, float stroke = 1.7f);
void drawTreeOutline(sf::RenderTarget& target, sf::Vector2f topLeft, float size, sf::Color color, float stroke);
void drawReportOutline(sf::RenderTarget& target, sf::Vector2f topLeft, float size, sf::Color color, float stroke);

} // namespace medicore::gui::icons
