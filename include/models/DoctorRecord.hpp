#pragma once

#include <string>

namespace medicore
{

/**
 * @brief Represents a doctor record stored in the HashTable (separate chaining).
 *
 * Validation & Uniqueness Rules:
 * - doctorID: Must be a non-negative integer (>= 0). Unique primary key in HashTable.
 * - name: Must be non-empty after whitespace trimming.
 * - specialty: Must be non-empty after whitespace trimming.
 * - departmentID: Must be a non-negative integer (>= 0) referencing an active Department
 *   vertex in DepartmentGraph.
 */
struct DoctorRecord
{
    int doctorID = -1;       ///< Unique non-negative identifier (>= 0)
    std::string name;        ///< Doctor full name (non-empty)
    std::string specialty;   ///< Medical specialty label (non-empty)
    int departmentID = -1;   ///< Foreign key referencing Department::departmentID (>= 0)
};

} // namespace medicore
