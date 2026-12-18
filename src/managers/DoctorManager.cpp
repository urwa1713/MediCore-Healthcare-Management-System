#include "managers/DoctorManager.hpp"

namespace medicore
{

DoctorManager::DoctorManager(const DepartmentGraph* graph, int bucketCount)
    : doctors_(bucketCount), departmentGraph_(graph)
{
}

DoctorManager::~DoctorManager() = default;

void DoctorManager::setDepartmentGraph(const DepartmentGraph* graph) { departmentGraph_ = graph; }

bool DoctorManager::validateRecord(const DoctorRecord& record, std::string& error) const
{
    if (record.doctorID < 0) error = "Doctor ID must be a non-negative integer.";
    else if (record.name.find_first_not_of(" \t\r\n") == std::string::npos)
        error = "Doctor name is required.";
    else if (record.specialty.find_first_not_of(" \t\r\n") == std::string::npos)
        error = "Specialty is required.";
    else if (!departmentGraph_ || !departmentGraph_->isValidDepartment(record.departmentID))
        error = "Department ID is not registered.";
    else
        return true;
    return false;
}

bool DoctorManager::addDoctor(const DoctorRecord& record)
{
    if (!validateRecord(record, lastError_)) return false;
    if (!doctors_.insert(record))
    {
        lastError_ = "This doctor ID already exists.";
        return false;
    }
    lastError_.clear();
    return true;
}

bool DoctorManager::findDoctor(int id, DoctorRecord& out) const { return doctors_.search(id, out); }

bool DoctorManager::updateDoctor(const DoctorRecord& record)
{
    if (!validateRecord(record, lastError_)) return false;
    if (!doctors_.update(record))
    {
        lastError_ = "Doctor ID was not found.";
        return false;
    }
    lastError_.clear();
    return true;
}

bool DoctorManager::removeDoctor(int id)
{
    if (!doctors_.remove(id))
    {
        lastError_ = "Doctor ID was not found.";
        return false;
    }
    lastError_.clear();
    return true;
}

bool DoctorManager::doctorExists(int id) const
{
    DoctorRecord record;
    return findDoctor(id, record);
}

int DoctorManager::listDoctors(DoctorRecord* out, int capacity) const
{
    return doctors_.collectAll(out, capacity);
}

int DoctorManager::getBucketEntries(int index, DoctorRecord* out, int capacity) const
{
    return doctors_.getBucketEntries(index, out, capacity);
}

int DoctorManager::getBucketCount() const { return doctors_.bucketCount(); }
int DoctorManager::getNonEmptyBucketCount() const { return doctors_.nonEmptyBucketCount(); }
double DoctorManager::getLoadFactor() const { return doctors_.loadFactor(); }
int DoctorManager::getDoctorCount() const { return doctors_.size(); }
const std::string& DoctorManager::getLastError() const { return lastError_; }

void DoctorManager::clear()
{
    doctors_.clear();
    lastError_.clear();
}

} // namespace medicore
