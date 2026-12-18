#pragma once

#include <string>

namespace medicore
{

/**
 * @brief Represents a patient record stored in the AVLTree.
 *
 * Validation & Uniqueness Rules:
 * - patientID: Must be a positive integer (>= 1). Unique primary key across all patients.
 * - name: Must be non-empty after whitespace trimming (recommended max 100 characters).
 * - age: Must be within [0, 150].
 * - contact: Optional contact/demo text (may be empty depending on intake form; no real PII).
 * - notes: Optional non-diagnostic text notes; RFC 4180 escaped on CSV save.
 */
struct PatientRecord
{
    int patientID = 0;       ///< Unique positive identifier (>= 1)
    std::string name;        ///< Patient full name (non-empty)
    int age = 0;             ///< Age in years [0, 150]
    std::string contact;     ///< Optional fictional contact/demo text
    std::string notes;       ///< Optional non-diagnostic notes
};

} // namespace medicore
