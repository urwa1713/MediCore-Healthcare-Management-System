#include "gui/Application.hpp"
#include "gui/RuntimePaths.hpp"

#include <iostream>

int main()
{
    // The bundled fonts and artwork use relative paths next to MediCore.exe.
    const auto executableDir = medicore::executableDirectory();
    std::error_code error;
    if (!executableDir.empty()) std::filesystem::current_path(executableDir, error);
    if (executableDir.empty() || error)
    {
        std::cerr << "MediCore could not open its executable directory.\n";
        return 1;
    }

    medicore::Application app;
    if (!app.initialize())
    {
        std::cerr << "MediCore GUI initialization failed: " << app.getLastError() << '\n';
        return 1;
    }

    return app.run();
}
