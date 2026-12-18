#pragma once

#include <filesystem>

namespace medicore
{

std::filesystem::path executableDirectory();
std::filesystem::path resolveDataDirectory(const std::filesystem::path& executableDir);

} // namespace medicore
