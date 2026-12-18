#pragma once

#include "dsa/DepartmentGraph.hpp"
#include "dsa/HashTable.hpp"
#include "models/DoctorRecord.hpp"

#include <string>

namespace medicore
{

/**
 * @brief Coordinates doctor CRUD operations backed by HashTable (Member B ownership;
 *        Doctor GUI handled by Member A).
 *
 * Workflow: DoctorManager -> HashTable (with DepartmentGraph foreign-key validation).
 *
 * Validation & Error Handling:
 * - Enforces non-negative unique `doctorID` (>= 0), non-empty name/specialty,
 *   and valid `departmentID` registered in DepartmentGraph.
 */
class DoctorManager
{
public:
    explicit DoctorManager(const DepartmentGraph* departmentGraph = nullptr,
                           int bucketCount = HashTable::DEFAULT_BUCKET_COUNT);
    ~DoctorManager();

    DoctorManager(const DoctorManager&) = delete;
    DoctorManager& operator=(const DoctorManager&) = delete;

    void setDepartmentGraph(const DepartmentGraph* departmentGraph);

    bool addDoctor(const DoctorRecord& record);
    bool findDoctor(int doctorID, DoctorRecord& outRecord) const;
    bool updateDoctor(const DoctorRecord& updatedRecord);
    bool removeDoctor(int doctorID);
    bool doctorExists(int doctorID) const;

    int listDoctors(DoctorRecord* outRecords, int maxRecords) const;
    int getBucketEntries(int bucketIndex, DoctorRecord* outRecords, int maxRecords) const;
    int getBucketCount() const;
    int getNonEmptyBucketCount() const;
    double getLoadFactor() const;
    int getDoctorCount() const;
    void clear();

    const std::string& getLastError() const;

private:
    HashTable doctors_;
    const DepartmentGraph* departmentGraph_ = nullptr; ///< Non-owning pointer
    std::string lastError_;

    bool validateRecord(const DoctorRecord& record, std::string& outError) const;
};

} // namespace medicore
