#pragma once

#include <SFML/Graphics/Color.hpp>

namespace medicore::gui::theme
{

inline const sf::Color MainBackground(0x0D, 0x08, 0x0B);
inline const sf::Color HeaderBackground(0x16, 0x0D, 0x12);
inline const sf::Color SidebarBackground(0x28, 0x0A, 0x14);
inline const sf::Color SidebarBottom(0x14, 0x09, 0x0E);
inline const sf::Color CardBackground(0x21, 0x12, 0x17);
inline const sf::Color CardTop(0x2C, 0x19, 0x21);
inline const sf::Color CardBottom(0x19, 0x0F, 0x14);
inline const sf::Color Border(0x48, 0x27, 0x32);
inline const sf::Color PrimaryText(0xF6, 0xED, 0xF0);
inline const sf::Color SecondaryText(0xD1, 0xBD, 0xC5);
inline const sf::Color WhiteText(0xFF, 0xF5, 0xF8);
inline const sf::Color AccentRose(0xE4, 0x54, 0x72);
inline const sf::Color TitleGlow(0xF6, 0x63, 0x92, 18);
inline const sf::Color BrandLogoTint(255, 131, 244);
inline const sf::Color EmergencyAccent(0xF0, 0x4B, 0x64);

// Sidebar
inline const sf::Color ActiveNavigation(0x8C, 0x20, 0x39);
inline const sf::Color SidebarHover(0x3B, 0x14, 0x23);
inline const sf::Color SidebarDivider = Border;
inline const sf::Color SidebarText(0xDE, 0xCE, 0xD3);
inline const sf::Color SidebarMutedText = SecondaryText;
inline const sf::Color SidebarLogoOutline(0xAB, 0x64, 0x7A);
inline const sf::Color SidebarIndicator(0xFF, 0x79, 0x99);

// Buttons and panels
inline const sf::Color PrimaryButton(0x8C, 0x1B, 0x37);
inline const sf::Color PrimaryButtonHover(0xBB, 0x36, 0x55);
inline const sf::Color PrimaryButtonPressed(0x72, 0x1B, 0x32);
inline const sf::Color DangerButton(0xA7, 0x24, 0x43);
inline const sf::Color DangerHover(0xBD, 0x33, 0x51);
inline const sf::Color DangerPressed(0x78, 0x18, 0x30);
inline const sf::Color NeutralBackground(0x30, 0x18, 0x20);
inline const sf::Color NeutralHover(0x40, 0x21, 0x2C);
inline const sf::Color OutlineHover = NeutralBackground;
inline const sf::Color DisabledBackground(0x27, 0x1A, 0x21);
inline const sf::Color DisabledText(0xB0, 0x9B, 0xA4);

inline const sf::Color SoftActionBackground(0x2B, 0x16, 0x1F);
inline const sf::Color SoftActionHover(0x3E, 0x1D, 0x2A);
inline const sf::Color SoftActionPressed(0x4A, 0x20, 0x31);
inline const sf::Color SoftActionBorder = Border;
inline const sf::Color SoftActionBorderHover(0x8D, 0x44, 0x59);
inline const sf::Color SoftActionIcon(0xF4, 0x9B, 0xAD);

inline const sf::Color CardHoverBackground(0x2B, 0x17, 0x21);
inline const sf::Color CardBorderHover(0x79, 0x3D, 0x50);
inline const sf::Color EmergencyBorderHover(0xA7, 0x37, 0x52);
inline const sf::Color InputHoverBackground(0x2C, 0x1A, 0x24);
inline const sf::Color InputBorderHover(0x83, 0x48, 0x5D);
inline const sf::Color FocusHalo(0xE4, 0x54, 0x72, 31);
inline const sf::Color HoverOuterGlow(0xE4, 0x54, 0x72, 10);
inline const sf::Color StatusRowBackground(0x29, 0x17, 0x20);
inline const sf::Color StatusRowHover(0x35, 0x1C, 0x28);
inline const sf::Color SubtleDivider(0x3E, 0x25, 0x30);

inline const sf::Color TableHeaderBackground(0x33, 0x1B, 0x24);
inline const sf::Color TableRowHover(0x36, 0x1C, 0x28);
inline const sf::Color TableRowSelected(0x4F, 0x21, 0x34);

// Feedback states
inline const sf::Color SuccessBackground(0x1C, 0x30, 0x27);
inline const sf::Color SuccessBorder(0x3B, 0x60, 0x4C);
inline const sf::Color SuccessText(0x8E, 0xD7, 0xAE);
inline const sf::Color SuccessDot(0x71, 0xBE, 0x91);

inline const sf::Color WarningBackground(0x35, 0x27, 0x1D);
inline const sf::Color WarningBorder(0x6F, 0x51, 0x36);
inline const sf::Color WarningText(0xE7, 0xB6, 0x6C);
inline const sf::Color StatusBadgeBackground = WarningBackground;
inline const sf::Color WarmBrownBadgeText = WarningText;
inline const sf::Color SecondaryButtonHover(0x46, 0x33, 0x24);

inline const sf::Color ErrorBackground(0x3D, 0x19, 0x25);
inline const sf::Color ErrorBorder(0x79, 0x33, 0x47);
inline const sf::Color ErrorText(0xFF, 0x97, 0xA9);

inline const sf::Color InfoBackground(0x32, 0x1E, 0x2B);
inline const sf::Color InfoBorder(0x60, 0x3A, 0x50);
inline const sf::Color InfoText(0xEB, 0xB4, 0xCB);

inline const sf::Color CardShadow(0x05, 0x02, 0x04, 28);
inline const sf::Color ModalBackdrop(0x08, 0x04, 0x08, 192);

} // namespace medicore::gui::theme
