#pragma once

#include <SFML/Graphics/Font.hpp>
#include <SFML/Graphics/Texture.hpp>
#include <string>

namespace medicore::gui
{

/**
 * @brief Central GUI resource manager loading bundled redistributable fonts
 *        from `assets/fonts/` (Lato Regular & Bold, SIL OFL 1.1) and the
 *        transparent MediCore brand logo from `assets/icons/medicore-logo.png`.
 *
 * Lifetime & Ownership:
 * - Owned by Application for the full lifetime of the SFML window and all sf::Text / sf::Sprite objects.
 * - Uses Windows' installed Georgia Bold for headings when available.
 */
class FontManager
{
public:
    FontManager() = default;
    ~FontManager() = default;

    FontManager(const FontManager&) = delete;
    FontManager& operator=(const FontManager&) = delete;

    /**
     * @brief Loads bundled Lato Regular and Lato Bold fonts from relative asset paths.
     * @return true if the primary regular font loaded cleanly; false otherwise.
     */
    bool loadDefaultFonts();

    /**
     * @brief Loads the transparent MediCore brand logo asset from relative paths.
     * @return true if the logo texture loaded cleanly; false otherwise (sets lastError_).
     */
    bool loadBrandLogo();

    bool isLoaded() const;
    bool hasBold() const;
    bool hasBrandLogo() const;

    const sf::Font& getRegular() const;
    const sf::Font& getBold() const;
    const sf::Font& getHeading() const;
    const sf::Texture& getBrandLogo() const;

    const std::string& getLoadedRegularPath() const;
    const std::string& getLoadedLogoPath() const;
    const std::string& getLastError() const;

private:
    sf::Font regularFont_;
    sf::Font boldFont_;
    sf::Font headingFont_;
    sf::Texture logoTexture_;
    bool regularLoaded_ = false;
    bool boldLoaded_ = false;
    bool headingLoaded_ = false;
    bool logoLoaded_ = false;
    std::string loadedRegularPath_;
    std::string loadedLogoPath_;
    std::string lastError_;
};

} // namespace medicore::gui
