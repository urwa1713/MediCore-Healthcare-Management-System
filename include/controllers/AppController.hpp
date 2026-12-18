#pragma once

#include "controllers/ScreenManager.hpp"
#include "dsa/DepartmentGraph.hpp"
#include "managers/AppointmentManager.hpp"
#include "managers/DoctorManager.hpp"
#include "managers/EmergencyManager.hpp"
#include "managers/PatientManager.hpp"
#include "persistence/FileManager.hpp"

#include <string>

namespace medicore
{

/**
 * @brief Top-level application facade coordinating managers, DepartmentGraph BFS routing,
 *        persistence, and GUI screen state (Shared ownership).
 *
 * Workflows Coordinated:
 * - Patient management:    PatientManager -> AVLTree
 * - Doctor management:     DoctorManager -> HashTable (default 10 buckets)
 * - Appointment queue:     AppointmentManager -> CircularQueue
 * - Emergency simulation:  EmergencyManager -> MaxHeap
 * - Department routing:    AppController -> DepartmentGraph -> BFS
 * - Post-dispatch routing: After EmergencyManager::dispatchNextCase(), callers may invoke
 *                          findDepartmentRoute(DEFAULT_EMERGENCY_START_DEPT_ID, dispatched.destinationDeptID, ...).
 */
class AppController
{
public:
    static constexpr int DEFAULT_EMERGENCY_START_DEPT_ID = 0; ///< Emergency department vertex

    explicit AppController(const std::string& dataDirectory = "data");
    ~AppController();

    AppController(const AppController&) = delete;
    AppController& operator=(const AppController&) = delete;

    bool initialize();
    bool saveState(PersistenceReport& outReport);
    bool reloadState(PersistenceReport& outReport);
    bool resetDemoData(PersistenceReport& outReport);
    void seedDefaultDepartments();

    /**
     * @brief Computes shortest hop path between two departments using DepartmentGraph::BFS().
     * @return Number of vertices in `outPath` (1 if start == target, 0 if invalid or unreachable).
     */
    int findDepartmentRoute(int startDeptID, int targetDeptID, int* outPath, int maxPathLength);
    bool patientHasPendingWork(int patientID) const;

    PatientManager& patients();
    DoctorManager& doctors();
    AppointmentManager& appointments();
    EmergencyManager& emergencies();
    DepartmentGraph& departments();
    ScreenManager& screens();
    FileManager& files();

    const std::string& getLastError() const;

private:
    DepartmentGraph departmentGraph_;
    PatientManager patientManager_;
    DoctorManager doctorManager_;
    AppointmentManager appointmentManager_;
    EmergencyManager emergencyManager_;
    ScreenManager screenManager_;
    FileManager fileManager_;
    std::string lastError_;
};

} // namespace medicore
