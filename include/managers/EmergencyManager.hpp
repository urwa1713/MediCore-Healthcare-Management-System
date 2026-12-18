#pragma once

#include "dsa/DepartmentGraph.hpp"
#include "dsa/MaxHeap.hpp"
#include "managers/PatientManager.hpp"
#include "models/EmergencyCase.hpp"

#include <memory>
#include <string>

namespace medicore
{

/**
 * @brief Coordinates academic emergency dispatch simulation backed by MaxHeap (Member B ownership).
 *
 * Workflow: EmergencyManager -> MaxHeap
 *
 * Academic Simulation Notice:
 * - Simulation only — not a clinical triage tool.
 * - `caseID` is auto-generated (>= 1); GUI formats display IDs such as "E-01", "E-02".
 * - `priorityScore` is derived transparently from `DemoEmergencyCategory`:
 *   RoutineCheck=20, MinorInjury=40, UrgentObservation=65, AcuteSimulation=85, CriticalSimulation=100.
 * - Requires an operator-selected valid `destinationDeptID` checked via `DepartmentGraph`.
 * - During CSV reload (`addLoadedCase`), advances `nextCaseID_` and `nextIntakeSequence_` past
 *   loaded values to prevent duplicate IDs or sequence inversions after restart.
 */
class EmergencyManager
{
public:
    explicit EmergencyManager(const PatientManager* patientManager = nullptr,
                              const DepartmentGraph* departmentGraph = nullptr,
                              int heapCapacity = MaxHeap::DEFAULT_CAPACITY);
    ~EmergencyManager();

    EmergencyManager(const EmergencyManager&) = delete;
    EmergencyManager& operator=(const EmergencyManager&) = delete;

    void setPatientManager(const PatientManager* patientManager);
    void setDepartmentGraph(const DepartmentGraph* departmentGraph);

    bool addSimulationCase(int patientID,
                           DemoEmergencyCategory category,
                           int destinationDeptID,
                           EmergencyCase& outCreated);
    bool addLoadedCase(const EmergencyCase& emergencyCase);
    bool peekHighestPriorityCase(EmergencyCase& outCase) const;
    bool dispatchNextCase(EmergencyCase& outDispatched);

    int listPriorityOrderedCases(EmergencyCase* outCases, int maxCount) const;
    int listActiveCases(EmergencyCase* outCases, int maxCount) const;
    bool isHeapFull() const;
    bool isHeapEmpty() const;
    int getActiveCaseCount() const;
    int getHeapCapacity() const;
    int getLastHeapSwapCount() const;
    void clear();

    class Snapshot
    {
        friend class EmergencyManager;
        std::unique_ptr<EmergencyCase[]> cases_;
        int count_ = 0;
        long long nextID_ = 1;
        long long nextSequence_ = 1;
    };
    Snapshot captureState() const;
    void restoreState(const Snapshot& snapshot);
    int lastAssignedCaseID() const;
    int lastAssignedIntakeSequence() const;
    void advanceSavedCounters(int lastCaseID, int lastIntakeSequence);

    static int defaultPriorityForCategory(DemoEmergencyCategory category);
    static const char* getScoreExplanation(DemoEmergencyCategory category);
    const std::string& getLastError() const;

private:
    MaxHeap heap_;
    const PatientManager* patientManager_ = nullptr;   ///< Non-owning pointer
    const DepartmentGraph* departmentGraph_ = nullptr; ///< Non-owning pointer
    long long nextCaseID_ = 1;
    long long nextIntakeSequence_ = 1;
    std::string lastError_;
    bool validateCase(const EmergencyCase& item);
};

} // namespace medicore
