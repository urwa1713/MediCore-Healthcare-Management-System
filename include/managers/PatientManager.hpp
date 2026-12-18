#pragma once

#include "dsa/AVLTree.hpp"
#include "models/PatientRecord.hpp"

#include <string>

namespace medicore
{

/**
 * @brief Coordinates patient CRUD operations backed by AVLTree (Member A ownership).
 *
 * Workflow: PatientManager -> AVLTree
 *
 * Validation & Error Handling:
 * - Enforces positive unique `patientID` (>= 1), non-empty name, and age in [0, 150].
 * - `contact` and `notes` are optional text fields.
 * - Stores last human-readable validation/operation error in `lastError_`.
 */
class PatientManager
{
public:
    PatientManager();
    ~PatientManager();

    PatientManager(const PatientManager&) = delete;
    PatientManager& operator=(const PatientManager&) = delete;

    bool addPatient(const PatientRecord& record);
    bool findPatient(int patientID, PatientRecord& outRecord) const;
    bool updatePatient(const PatientRecord& updatedRecord);
    bool removePatient(int patientID);
    bool patientExists(int patientID) const;

    int listPatients(PatientRecord* outRecords, int maxRecords) const;
    int getPatientCount() const;
    int getTreeHeight() const;
    void snapshotTree(int* patientIds, int capacity) const;
    int getLastTreeRotationCount() const;
    void clear();

    const std::string& getLastError() const;

private:
    AVLTree patients_;
    std::string lastError_;

    bool validateRecord(const PatientRecord& record, std::string& outError) const;
};

} // namespace medicore
