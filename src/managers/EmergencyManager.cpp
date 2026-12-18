#include "managers/EmergencyManager.hpp"

#include <limits>
#include <memory>

namespace medicore
{

EmergencyManager::EmergencyManager(const PatientManager* patients, const DepartmentGraph* graph, int capacity)
    : heap_(capacity), patientManager_(patients), departmentGraph_(graph)
{
}

EmergencyManager::~EmergencyManager() = default;

void EmergencyManager::setPatientManager(const PatientManager* patients) { patientManager_ = patients; }
void EmergencyManager::setDepartmentGraph(const DepartmentGraph* graph) { departmentGraph_ = graph; }

int EmergencyManager::defaultPriorityForCategory(DemoEmergencyCategory category)
{
    constexpr int scores[] = {20, 40, 65, 85, 100};
    const int index = static_cast<int>(category);
    return index >= 0 && index < 5 ? scores[index] : 0;
}

const char* EmergencyManager::getScoreExplanation(DemoEmergencyCategory category)
{
    switch (category)
    {
    case DemoEmergencyCategory::RoutineCheck: return "Routine check: 20";
    case DemoEmergencyCategory::MinorInjury: return "Minor injury: 40";
    case DemoEmergencyCategory::UrgentObservation: return "Urgent observation: 65";
    case DemoEmergencyCategory::AcuteSimulation: return "Acute simulation: 85";
    case DemoEmergencyCategory::CriticalSimulation: return "Critical simulation: 100";
    }
    return "Select a demonstration category.";
}

bool EmergencyManager::validateCase(const EmergencyCase& item)
{
    if (item.caseID <= 0 || item.intakeSequence <= 0 || item.status != EmergencyStatus::Pending)
        lastError_ = "A pending case needs a positive case ID and intake sequence.";
    else if (item.priorityScore <= 0 || item.priorityScore != defaultPriorityForCategory(item.demoCategory))
        lastError_ = "The score must match the selected demonstration category.";
    else if (!patientManager_ || !patientManager_->patientExists(item.patientID))
        lastError_ = "Patient ID is not registered.";
    else if (!departmentGraph_ || !departmentGraph_->isValidDepartment(item.destinationDeptID))
        lastError_ = "Destination department ID is not registered.";
    else if (heap_.isFull())
        lastError_ = "The emergency heap is full.";
    else
        return true;
    return false;
}

bool EmergencyManager::addSimulationCase(int patientID, DemoEmergencyCategory category,
                                         int destination, EmergencyCase& out)
{
    if (nextCaseID_ > std::numeric_limits<int>::max() || nextIntakeSequence_ > std::numeric_limits<int>::max())
    {
        lastError_ = "No more emergency case IDs or intake sequences are available.";
        return false;
    }
    const EmergencyCase item{static_cast<int>(nextCaseID_), patientID, category,
                             defaultPriorityForCategory(category), static_cast<int>(nextIntakeSequence_),
                             EmergencyStatus::Pending, destination};
    if (!validateCase(item) || !heap_.insert(item)) return false;
    ++nextCaseID_;
    ++nextIntakeSequence_;
    out = item;
    lastError_.clear();
    return true;
}

bool EmergencyManager::addLoadedCase(const EmergencyCase& item)
{
    if (!validateCase(item)) return false;
    const int count = heap_.size();
    std::unique_ptr<EmergencyCase[]> active(new EmergencyCase[count]);
    heap_.snapshot(active.get(), count);
    for (int i = 0; i < count; ++i)
    {
        if (active[i].caseID == item.caseID || active[i].intakeSequence == item.intakeSequence)
        {
            lastError_ = "Duplicate emergency case ID or intake sequence.";
            return false;
        }
    }
    if (!heap_.insert(item)) return false;
    if (item.caseID >= nextCaseID_) nextCaseID_ = static_cast<long long>(item.caseID) + 1;
    if (item.intakeSequence >= nextIntakeSequence_) nextIntakeSequence_ = static_cast<long long>(item.intakeSequence) + 1;
    lastError_.clear();
    return true;
}

bool EmergencyManager::peekHighestPriorityCase(EmergencyCase& out) const { return heap_.peekMax(out); }

bool EmergencyManager::dispatchNextCase(EmergencyCase& out)
{
    if (!heap_.extractMax(out))
    {
        lastError_ = "No pending simulated cases.";
        return false;
    }
    out.status = EmergencyStatus::Dispatched;
    lastError_.clear();
    return true;
}

int EmergencyManager::listPriorityOrderedCases(EmergencyCase* out, int capacity) const
{
    return heap_.collectPriorityOrdered(out, capacity);
}

int EmergencyManager::listActiveCases(EmergencyCase* out, int capacity) const
{
    return heap_.snapshot(out, capacity);
}

bool EmergencyManager::isHeapFull() const { return heap_.isFull(); }
bool EmergencyManager::isHeapEmpty() const { return heap_.isEmpty(); }
int EmergencyManager::getActiveCaseCount() const { return heap_.size(); }
int EmergencyManager::getHeapCapacity() const { return heap_.capacity(); }
int EmergencyManager::getLastHeapSwapCount() const { return heap_.lastSwapCount(); }
const std::string& EmergencyManager::getLastError() const { return lastError_; }

void EmergencyManager::clear()
{
    heap_.clear();
    nextCaseID_ = nextIntakeSequence_ = 1;
    lastError_.clear();
}

EmergencyManager::Snapshot EmergencyManager::captureState() const
{
    Snapshot snapshot;
    snapshot.cases_ = std::make_unique<EmergencyCase[]>(heap_.size());
    snapshot.count_ = heap_.snapshot(snapshot.cases_.get(), heap_.size());
    snapshot.nextID_ = nextCaseID_;
    snapshot.nextSequence_ = nextIntakeSequence_;
    return snapshot;
}

void EmergencyManager::restoreState(const Snapshot& snapshot)
{
    heap_.buildHeap(snapshot.cases_.get(), snapshot.count_);
    nextCaseID_ = snapshot.nextID_;
    nextIntakeSequence_ = snapshot.nextSequence_;
}

int EmergencyManager::lastAssignedCaseID() const { return static_cast<int>(nextCaseID_ - 1); }
int EmergencyManager::lastAssignedIntakeSequence() const { return static_cast<int>(nextIntakeSequence_ - 1); }

void EmergencyManager::advanceSavedCounters(int lastCaseID, int lastIntakeSequence)
{
    if (lastCaseID >= nextCaseID_) nextCaseID_ = static_cast<long long>(lastCaseID) + 1;
    if (lastIntakeSequence >= nextIntakeSequence_)
        nextIntakeSequence_ = static_cast<long long>(lastIntakeSequence) + 1;
}

} // namespace medicore
