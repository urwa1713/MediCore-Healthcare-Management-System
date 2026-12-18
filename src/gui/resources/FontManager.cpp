#include "gui/resources/FontManager.hpp"

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <filesystem>
#endif

using namespace std;

namespace medicore::gui
{

bool FontManager::loadDefaultFonts()
{
    static constexpr const char* kRegularCandidates[] = {
        "assets/fonts/Lato-Regular.ttf",
        "../assets/fonts/Lato-Regular.ttf",
        "../../assets/fonts/Lato-Regular.ttf"
    };

    static constexpr const char* kBoldCandidates[] = {
        "assets/fonts/Lato-Bold.ttf",
        "../assets/fonts/Lato-Bold.ttf",
        "../../assets/fonts/Lato-Bold.ttf"
    };

    regularLoaded_ = false;
    boldLoaded_ = false;
    headingLoaded_ = false;
    loadedRegularPath_.clear();
    lastError_.clear();

    for (const char* path : kRegularCandidates)
    {
        if (regularFont_.openFromFile(path))
        {
            regularFont_.setSmooth(true);
            regularLoaded_ = true;
            loadedRegularPath_ = path;
            break;
        }
    }

    if (!regularLoaded_)
    {
        lastError_ = "Failed to load primary font 'Lato-Regular.ttf' from local assets/fonts/ directory.";
        return false;
    }

    for (const char* path : kBoldCandidates)
    {
        if (boldFont_.openFromFile(path))
        {
            boldFont_.setSmooth(true);
            boldLoaded_ = true;
            break;
        }
    }

#ifdef _WIN32
    // Use the installed font so its file does not need to be bundled with MediCore.
    wchar_t windowsDirectory[MAX_PATH]{};
    const UINT length = ::GetWindowsDirectoryW(windowsDirectory, MAX_PATH);
    if (length > 0 && length < MAX_PATH)
    {
        const auto path = std::filesystem::path(windowsDirectory) / L"Fonts" / L"georgiab.ttf";
        std::error_code error;
        if (std::filesystem::is_regular_file(path, error))
            headingLoaded_ = headingFont_.openFromFile(path);
        if (headingLoaded_) headingFont_.setSmooth(true);
    }
#endif

    return true;
}

bool FontManager::loadBrandLogo()
{
    static constexpr const char* kLogoCandidates[] = {
        "assets/icons/medicore-logo.png",
        "../assets/icons/medicore-logo.png",
        "../../assets/icons/medicore-logo.png"
    };

    logoLoaded_ = false;
    loadedLogoPath_.clear();

    for (const char* path : kLogoCandidates)
    {
        if (logoTexture_.loadFromFile(path))
        {
            logoTexture_.setSmooth(true);
            logoLoaded_ = true;
            loadedLogoPath_ = path;
            return true;
        }
    }

    lastError_ = "Failed to load brand logo 'medicore-logo.png' from local assets/icons/ directory.";
    return false;
}

bool FontManager::isLoaded() const
{
    return regularLoaded_;
}

bool FontManager::hasBold() const
{
    return boldLoaded_;
}

bool FontManager::hasBrandLogo() const
{
    return logoLoaded_;
}

const sf::Font& FontManager::getRegular() const
{
    return regularFont_;
}

const sf::Font& FontManager::getBold() const
{
    return boldLoaded_ ? boldFont_ : regularFont_;
}

const sf::Font& FontManager::getHeading() const
{
    return headingLoaded_ ? headingFont_ : getBold();
}

const sf::Texture& FontManager::getBrandLogo() const
{
    return logoTexture_;
}

const std::string& FontManager::getLoadedRegularPath() const
{
    return loadedRegularPath_;
}

const std::string& FontManager::getLoadedLogoPath() const
{
    return loadedLogoPath_;
}

const std::string& FontManager::getLastError() const
{
    return lastError_;
}

} // namespace medicore::gui
