#pragma once

#include <string>

namespace medicore
{

/**
 * @brief Represents a hospital department vertex in DepartmentGraph.
 *
 * Validation & Uniqueness Rules:
 * - departmentID: Non-negative integer (>= 0) corresponding directly to the
 *   0-based vertex index [0, MAX_DEPARTMENTS - 1] in DepartmentGraph's adjacency matrix.
 * - name: Must be non-empty and unique across all departments.
 */
struct Department
{
    int departmentID = -1; ///< Unique non-negative vertex index (>= 0)
    std::string name;      ///< Unique department display name (non-empty)
};

} // namespace medicore
