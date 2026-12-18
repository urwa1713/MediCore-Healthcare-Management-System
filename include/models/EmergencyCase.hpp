#pragma once

namespace medicore
{

/**
 * @brief Fictional demonstration categories for academic priority-queue simulation.
 *
 * Disclaimer: Simulation only — not a clinical triage tool.
 * Predefined base priority score mapping (1..100 scale):
 * - RoutineCheck       (0) -> 20
 * - MinorInjury        (1) -> 40
 * - UrgentObservation  (2) -> 65
 * - AcuteSimulation    (3) -> 85
 * - CriticalSimulation (4) -> 100
 */
enum class DemoEmergencyCategory
{
    RoutineCheck = 0,
    MinorInjury = 1,
    UrgentObservation = 2,
    AcuteSimulation = 3,
    CriticalSimulation = 4
};

/**
 * @brief Lifecycle states for a simulated emergency dispatch case (SRS v2.0 aligned).
 */
enum class EmergencyStatus
{
    Pending = 0,    ///< Active in MaxHeap waiting for dispatch
    Dispatched = 1, ///< Extracted from MaxHeap as highest-priority case
    Completed = 2   ///< Simulation case completed
};

/**
 * @brief Represents a simulated emergency case stored in the MaxHeap.
 *
 * Validation & Uniqueness Rules:
 * - caseID: Auto-generated positive integer (>= 1), unique across all emergency cases.
 *   Presentation formatting (e.g., "E-01", "E-02") is handled separately in the GUI layer.
 * - patientID: Positive integer (>= 1), must reference an existing PatientRecord.
 * - demoCategory: Valid DemoEmergencyCategory enum value [0, 4].
 * - priorityScore: Integer in [1, 100]. EmergencyManager derives this from demoCategory;
 *   MaxHeap directly supports testing arbitrary scores in [1, 100].
 * - intakeSequence: Positive monotonically increasing integer (>= 1) used for deterministic
 *   FIFO tie-breaking when two cases have identical priorityScore (lower intakeSequence wins).
 * - status: Valid EmergencyStatus enum value [0, 2] (Pending, Dispatched, Completed).
 * - destinationDeptID: Operator-selected target Department ID (>= 0) for post-dispatch BFS routing;
 *   may be -1 in standalone MaxHeap DSA unit tests.
 */
struct EmergencyCase
{
    int caseID = 0;                                                   ///< Unique auto-generated positive identifier (>= 1)
    int patientID = 0;                                                ///< Foreign key to PatientRecord::patientID (>= 1)
    DemoEmergencyCategory demoCategory = DemoEmergencyCategory::RoutineCheck; ///< Academic simulation category
    int priorityScore = 0;                                            ///< Simulation priority score [1, 100]
    int intakeSequence = 0;                                           ///< Monotonic FIFO tie-breaker (>= 1)
    EmergencyStatus status = EmergencyStatus::Pending;                ///< Current case status
    int destinationDeptID = -1;                                       ///< Target Department::departmentID for routing (-1 if unset in unit tests)
};

} // namespace medicore
