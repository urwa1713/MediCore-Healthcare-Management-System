#include "managers/PatientManager.hpp"

namespace medicore
{
void PatientManager::snapshotTree(int* ids, int capacity) const { patients_.snapshotLevels(ids, capacity); }
int PatientManager::getLastTreeRotationCount() const { return patients_.lastRotationCount(); }

namespace
{

std::string trimCopy(const std::string& text)
{
    std::size_t start = 0;
    while (start < text.size() &&
           (text[start] == ' ' || text[start] == '\t' || text[start] == '\r' || text[start] == '\n'))
    {
        ++start;
    }
    std::size_t end = text.size();
    while (end > start &&
           (text[end - 1] == ' ' || text[end - 1] == '\t' || text[end - 1] == '\r' || text[end - 1] == '\n'))
    {
        --end;
    }
    return text.substr(start, end - start);
}

} // namespace

PatientManager::PatientManager() = default;
PatientManager::~PatientManager() = default;

bool PatientManager::validateRecord(const PatientRecord& record, std::string& outError) const
{
    if (record.patientID <= 0)
    {
        outError = "Patient ID must be a positive integer (>= 1).";
        return false;
    }

    const std::string trimmedName = trimCopy(record.name);
    if (trimmedName.empty())
    {
        outError = "Patient Full Name is required.";
        return false;
    }

    if (trimmedName.size() > 100)
    {
        outError = "Patient Full Name must not exceed 100 characters.";
        return false;
    }

    if (record.age < 0 || record.age > 150)
    {
        outError = "Patient Age must be between 0 and 150.";
        return false;
    }

    outError.clear();
    return true;
}

bool PatientManager::addPatient(const PatientRecord& record)
{
    std::string err;
    if (!validateRecord(record, err))
    {
        lastError_ = err;
        return false;
    }

    PatientRecord normalized = record;
    normalized.name = trimCopy(record.name);
    normalized.contact = trimCopy(record.contact);
    normalized.notes = trimCopy(record.notes);

    if (!patients_.insert(normalized))
    {
        lastError_ = "Patient ID " + std::to_string(record.patientID) + " already exists.";
        return false;
    }

    lastError_.clear();
    return true;
}

bool PatientManager::findPatient(int patientID, PatientRecord& outRecord) const
{
    if (patientID <= 0)
    {
        return false;
    }
    return patients_.search(patientID, outRecord);
}

bool PatientManager::updatePatient(const PatientRecord& updatedRecord)
{
    std::string err;
    if (!validateRecord(updatedRecord, err))
    {
        lastError_ = err;
        return false;
    }

    PatientRecord normalized = updatedRecord;
    normalized.name = trimCopy(updatedRecord.name);
    normalized.contact = trimCopy(updatedRecord.contact);
    normalized.notes = trimCopy(updatedRecord.notes);

    if (!patients_.update(normalized))
    {
        lastError_ = "Patient ID " + std::to_string(updatedRecord.patientID) + " was not found.";
        return false;
    }

    lastError_.clear();
    return true;
}

bool PatientManager::removePatient(int patientID)
{
    if (patientID <= 0)
    {
        lastError_ = "Patient ID must be a positive integer (>= 1).";
        return false;
    }

    if (!patients_.remove(patientID))
    {
        lastError_ = "Patient ID " + std::to_string(patientID) + " was not found.";
        return false;
    }

    lastError_.clear();
    return true;
}

bool PatientManager::patientExists(int patientID) const
{
    PatientRecord dummy;
    return findPatient(patientID, dummy);
}

int PatientManager::listPatients(PatientRecord* outRecords, int maxRecords) const
{
    return patients_.collectInorder(outRecords, maxRecords);
}

int PatientManager::getPatientCount() const
{
    return patients_.size();
}

int PatientManager::getTreeHeight() const
{
    return patients_.height();
}

void PatientManager::clear()
{
    patients_.clear();
    lastError_.clear();
}

const std::string& PatientManager::getLastError() const
{
    return lastError_;
}

} // namespace medicore
