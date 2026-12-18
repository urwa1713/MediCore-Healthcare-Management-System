#pragma once

#include "dsa/DepartmentGraph.hpp"
#include "managers/AppointmentManager.hpp"
#include "managers/DoctorManager.hpp"
#include "managers/EmergencyManager.hpp"
#include "managers/PatientManager.hpp"

#include <string>

namespace medicore
{

/**
 * @brief Per-row diagnostic entry recorded when malformed, duplicate, or invalid-reference
 *        CSV rows are encountered during load operations.
 */
struct PersistenceDiagnostic
{
    std::string filename; ///< CSV file name (e.g., "patients.csv")
    int rowNumber = 0;    ///< 1-based line number in file
    std::string reason;   ///< Human-readable validation or parse failure description
};

/**
 * @brief Summary counters and row-level diagnostics produced after CSV load/save operations.
 */
struct PersistenceReport
{
    static constexpr int MAX_DIAGNOSTICS = 64;

    int recordsLoaded = 0;
    int recordsSaved = 0;
    int skippedInvalidRows = 0;
    int skippedDuplicateIDs = 0;
    int skippedInvalidReferences = 0;
    bool missingFilesCreatedOrDefaulted = false;
    PersistenceDiagnostic diagnostics[MAX_DIAGNOSTICS];
    int diagnosticCount = 0;
    int suppressedDiagnosticCount = 0;
    std::string summaryMessage;
};

/**
 * @brief Handles CSV persistence across all 6 data files using std::ifstream and std::ofstream.
 *
 * File Ownership (for parallel Member A / Member B development):
 * - Member A: loadPatients / savePatients, loadDoctors / saveDoctors
 * - Member B: loadAppointments / saveAppointments, loadEmergencies / saveEmergencies
 * - Shared:   loadDepartments / saveDepartments, loadDepartmentEdges / saveDepartmentEdges,
 *             loadAll / saveAll orchestration, and CSV parsing/escaping utilities
 *
 * Persistence Scope (Initial Implementation):
 * - Persists active Waiting appointments and active Pending emergency cases.
 * - Preserves arrivalSequence and intakeSequence ordering across restarts.
 * - Rejects duplicate IDs and reports filename, row number, and reason for malformed rows.
 */
class FileManager
{
public:
    explicit FileManager(const std::string& dataDirectory = "data");
    ~FileManager();

    void setDataDirectory(const std::string& dataDirectory);
    const std::string& getDataDirectory() const;

    // Orchestrated full-state persistence (Shared)
    bool loadAll(
        DepartmentGraph& departmentGraph,
        PatientManager& patientManager,
        DoctorManager& doctorManager,
        AppointmentManager& appointmentManager,
        EmergencyManager& emergencyManager,
        PersistenceReport& outReport
    );

    bool saveAll(
        const DepartmentGraph& departmentGraph,
        const PatientManager& patientManager,
        const DoctorManager& doctorManager,
        const AppointmentManager& appointmentManager,
        const EmergencyManager& emergencyManager,
        PersistenceReport& outReport
    );

    // Per-module persistence contracts — Member A
    bool loadPatients(PatientManager& patientManager, PersistenceReport& report);
    bool savePatients(const PatientManager& patientManager, PersistenceReport& report) const;
    bool loadDoctors(DoctorManager& doctorManager, PersistenceReport& report);
    bool saveDoctors(const DoctorManager& doctorManager, PersistenceReport& report) const;

    // Per-module persistence contracts — Member B
    bool loadAppointments(AppointmentManager& appointmentManager, PersistenceReport& report);
    bool saveAppointments(const AppointmentManager& appointmentManager, PersistenceReport& report) const;
    bool loadEmergencies(EmergencyManager& emergencyManager, PersistenceReport& report);
    bool saveEmergencies(const EmergencyManager& emergencyManager, PersistenceReport& report) const;

    // Per-module persistence contracts — Shared
    bool loadDepartments(DepartmentGraph& departmentGraph, PersistenceReport& report);
    bool saveDepartments(const DepartmentGraph& departmentGraph, PersistenceReport& report) const;
    bool loadDepartmentEdges(DepartmentGraph& departmentGraph, PersistenceReport& report);
    bool saveDepartmentEdges(const DepartmentGraph& departmentGraph, PersistenceReport& report) const;

    const std::string& getLastError() const;

    enum class PreviewFile { Patients, Doctors, Appointments, Emergencies };
    struct PreviewRow
    {
        std::string id;
        std::string details;
    };
    bool previewSavedCsv(PreviewFile file, PreviewRow* rows, int limit,
                         int& shown, int& total) const;

    // RFC 4180 CSV formatting/parsing helpers (no STL containers)
    static std::string escapeCsvField(const std::string& field);
    static int parseCsvLine(const std::string& line, std::string* outFields, int maxFields);

private:
    std::string dataDirectory_;
    std::string lastError_;
};

} // namespace medicore
