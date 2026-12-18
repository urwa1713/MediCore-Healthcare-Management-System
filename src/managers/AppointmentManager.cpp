#include "managers/AppointmentManager.hpp"

#include <limits>

using namespace std;

namespace medicore
{

AppointmentManager::AppointmentManager(const PatientManager* patientManager, int queueCapacity)
    : queue_(queueCapacity),
      patientManager_(patientManager)
{
}

AppointmentManager::~AppointmentManager() = default;

void AppointmentManager::setPatientManager(const PatientManager* patientManager)
{
    patientManager_ = patientManager;
}

const PatientManager* AppointmentManager::getPatientManager() const
{
    return patientManager_;
}

bool AppointmentManager::isAppointmentIDUsed(int appointmentID) const
{
    if (appointmentID <= 0)
    {
        return false;
    }

    const int queued = queue_.size();
    if (queued > 0)
    {
        Appointment* active = new Appointment[queued];
        const int copied = queue_.snapshot(active, queued);
        bool found = false;
        for (int i = 0; i < copied; ++i)
        {
            if (active[i].appointmentID == appointmentID)
            {
                found = true;
                break;
            }
        }
        delete[] active;
        if (found)
        {
            return true;
        }
    }

    for (int i = 0; i < getHistoryCount(); ++i)
    {
        if (history_[i].appointmentID == appointmentID)
        {
            return true;
        }
    }

    return false;
}

void AppointmentManager::recordHistory(const Appointment& appointment)
{
    history_.push_back(appointment);
}

bool AppointmentManager::enqueueAppointment(int patientID, Appointment& outCreated)
{
    const int candidateID = getNextSuggestedAppointmentID();
    if (candidateID == 0)
    {
        lastError_ = "No more automatically assigned Appointment IDs are available.";
        return false;
    }
    return enqueueAppointmentWithID(candidateID, patientID, outCreated);
}

bool AppointmentManager::enqueueAppointmentWithID(int appointmentID, int patientID, Appointment& outCreated)
{
    if (appointmentID <= 0)
    {
        lastError_ = "Appointment ID must be a positive integer (>= 1).";
        return false;
    }

    if (patientID <= 0)
    {
        lastError_ = "Patient ID must be a positive integer (>= 1).";
        return false;
    }

    if (patientManager_ == nullptr)
    {
        lastError_ = "Patient directory is not connected to verify Patient ID.";
        return false;
    }

    if (!patientManager_->patientExists(patientID))
    {
        lastError_ = "Unknown Patient ID " + to_string(patientID) + ". Register the patient first.";
        return false;
    }

    if (isAppointmentIDUsed(appointmentID))
    {
        lastError_ = "Appointment ID " + formatDisplayID(appointmentID) +
                     " (" + to_string(appointmentID) + ") already exists.";
        return false;
    }

    if (queue_.isFull())
    {
        lastError_ = "Appointment queue is full (capacity " + to_string(queue_.capacity()) +
                     "). Serve or cancel an appointment before checking in more.";
        return false;
    }

    if (nextArrivalSequence_ > numeric_limits<int>::max())
    {
        lastError_ = "No more appointment arrival sequence numbers are available.";
        return false;
    }

    Appointment appt;
    appt.appointmentID = appointmentID;
    appt.patientID = patientID;
    appt.arrivalSequence = static_cast<int>(nextArrivalSequence_);
    appt.status = AppointmentStatus::Waiting;

    if (!queue_.enqueue(appt))
    {
        lastError_ = "Failed to enqueue appointment into circular queue.";
        return false;
    }

    if (appointmentID >= nextAppointmentID_)
    {
        nextAppointmentID_ = static_cast<long long>(appointmentID) + 1;
    }
    ++nextArrivalSequence_;

    outCreated = appt;
    lastError_.clear();
    return true;
}

bool AppointmentManager::enqueueLoadedAppointment(const Appointment& appointment)
{
    if (appointment.appointmentID <= 0)
    {
        lastError_ = "Loaded appointment must have a positive appointmentID.";
        return false;
    }

    if (appointment.patientID <= 0)
    {
        lastError_ = "Loaded appointment must have a positive patientID.";
        return false;
    }

    if (appointment.arrivalSequence <= 0)
    {
        lastError_ = "Loaded appointment must have a positive arrivalSequence.";
        return false;
    }

    if (appointment.status != AppointmentStatus::Waiting)
    {
        lastError_ = "Only Waiting appointments can be enqueued into the active CircularQueue.";
        return false;
    }

    if (patientManager_ != nullptr && !patientManager_->patientExists(appointment.patientID))
    {
        lastError_ = "Referenced Patient ID " + to_string(appointment.patientID) + " does not exist.";
        return false;
    }

    if (isAppointmentIDUsed(appointment.appointmentID))
    {
        lastError_ = "Duplicate appointmentID " + to_string(appointment.appointmentID) + " ignored.";
        return false;
    }

    if (queue_.isFull())
    {
        lastError_ = "Appointment queue capacity (" + to_string(queue_.capacity()) + ") reached while loading.";
        return false;
    }

    if (!queue_.enqueue(appointment))
    {
        lastError_ = "Circular queue rejected loaded appointment.";
        return false;
    }

    if (appointment.appointmentID >= nextAppointmentID_)
    {
        nextAppointmentID_ = static_cast<long long>(appointment.appointmentID) + 1;
    }
    if (appointment.arrivalSequence >= nextArrivalSequence_)
    {
        nextArrivalSequence_ = static_cast<long long>(appointment.arrivalSequence) + 1;
    }

    lastError_.clear();
    return true;
}

bool AppointmentManager::addLoadedHistoryAppointment(const Appointment& appointment)
{
    if (appointment.appointmentID <= 0 || appointment.patientID <= 0 || appointment.arrivalSequence <= 0)
    {
        lastError_ = "Loaded historical appointment has invalid non-positive identifier or sequence.";
        return false;
    }

    if (appointment.status != AppointmentStatus::Served &&
        appointment.status != AppointmentStatus::Cancelled)
    {
        lastError_ = "Historical appointment must have Served or Cancelled status.";
        return false;
    }

    if (isAppointmentIDUsed(appointment.appointmentID))
    {
        lastError_ = "Duplicate appointmentID " + to_string(appointment.appointmentID) + " ignored.";
        return false;
    }

    recordHistory(appointment);
    if (appointment.appointmentID >= nextAppointmentID_)
    {
        nextAppointmentID_ = static_cast<long long>(appointment.appointmentID) + 1;
    }
    if (appointment.arrivalSequence >= nextArrivalSequence_)
    {
        nextArrivalSequence_ = static_cast<long long>(appointment.arrivalSequence) + 1;
    }

    lastError_.clear();
    return true;
}

bool AppointmentManager::callNextAppointment(Appointment& outAppointment)
{
    Appointment nextAppt;
    if (!queue_.dequeue(nextAppt))
    {
        lastError_ = "No appointments waiting.";
        return false;
    }

    nextAppt.status = AppointmentStatus::Served;
    recordHistory(nextAppt);
    outAppointment = nextAppt;
    lastError_.clear();
    return true;
}

bool AppointmentManager::peekNextAppointment(Appointment& outAppointment) const
{
    return queue_.peek(outAppointment);
}

bool AppointmentManager::cancelAppointment(int appointmentID)
{
    if (appointmentID <= 0)
    {
        lastError_ = "Appointment ID must be a positive integer (>= 1).";
        return false;
    }

    const int currentSize = queue_.size();
    if (currentSize <= 0)
    {
        lastError_ = "No appointments waiting.";
        return false;
    }

    // Dequeue all elements and rebuild FIFO order without the cancelled appointment (O(N))
    Appointment* buffer = new Appointment[currentSize];
    int extractedCount = 0;
    bool cancelled = false;
    Appointment cancelledRecord;

    for (int i = 0; i < currentSize; ++i)
    {
        Appointment item;
        if (queue_.dequeue(item))
        {
            if (!cancelled && item.appointmentID == appointmentID)
            {
                cancelled = true;
                cancelledRecord = item;
                cancelledRecord.status = AppointmentStatus::Cancelled;
            }
            else
            {
                buffer[extractedCount++] = item;
            }
        }
    }

    for (int i = 0; i < extractedCount; ++i)
    {
        queue_.enqueue(buffer[i]);
    }
    delete[] buffer;

    if (!cancelled)
    {
        lastError_ = "Waiting appointment " + formatDisplayID(appointmentID) +
                     " (" + to_string(appointmentID) + ") not found in queue.";
        return false;
    }

    recordHistory(cancelledRecord);
    lastError_.clear();
    return true;
}

int AppointmentManager::listQueuedAppointments(Appointment* outAppointments, int maxCount) const
{
    return queue_.snapshot(outAppointments, maxCount);
}

int AppointmentManager::listHistoryAppointments(Appointment* outAppointments, int maxCount) const
{
    if (outAppointments == nullptr || maxCount <= 0 || history_.empty())
    {
        return 0;
    }

    const int limit = (getHistoryCount() < maxCount) ? getHistoryCount() : maxCount;
    for (int i = 0; i < limit; ++i)
    {
        outAppointments[i] = history_[i];
    }
    return limit;
}

int AppointmentManager::getHistoryCount() const
{
    return static_cast<int>(history_.size());
}

int AppointmentManager::countHistory(AppointmentStatus status) const
{
    int count = 0;
    for (const auto& appointment : history_)
        if (appointment.status == status) ++count;
    return count;
}

int AppointmentManager::getNextSuggestedAppointmentID() const
{
    long long candidate = nextAppointmentID_;
    while (candidate <= numeric_limits<int>::max() && isAppointmentIDUsed(static_cast<int>(candidate)))
    {
        ++candidate;
    }
    return candidate <= numeric_limits<int>::max() ? static_cast<int>(candidate) : 0;
}

AppointmentManager::Snapshot AppointmentManager::captureState() const
{
    Snapshot snapshot;
    snapshot.waiting_ = make_unique<Appointment[]>(queue_.size());
    snapshot.waitingCount_ = queue_.snapshot(snapshot.waiting_.get(), queue_.size());
    snapshot.history_ = history_;
    snapshot.nextID_ = nextAppointmentID_;
    snapshot.nextSequence_ = nextArrivalSequence_;
    return snapshot;
}

void AppointmentManager::restoreState(Snapshot&& snapshot)
{
    queue_.clear();
    for (int i = 0; i < snapshot.waitingCount_; ++i) queue_.enqueue(snapshot.waiting_[i]);
    history_.swap(snapshot.history_);
    nextAppointmentID_ = snapshot.nextID_;
    nextArrivalSequence_ = snapshot.nextSequence_;
}

bool AppointmentManager::isQueueFull() const
{
    return queue_.isFull();
}

bool AppointmentManager::isQueueEmpty() const
{
    return queue_.isEmpty();
}

int AppointmentManager::getQueuedCount() const
{
    return queue_.size();
}

int AppointmentManager::getQueueCapacity() const
{
    return queue_.capacity();
}

void AppointmentManager::clear()
{
    queue_.clear();
    history_.clear();
    nextAppointmentID_ = 1;
    nextArrivalSequence_ = 1;
    lastError_.clear();
}

const std::string& AppointmentManager::getLastError() const
{
    return lastError_;
}

std::string AppointmentManager::formatDisplayID(int appointmentID)
{
    if (appointmentID <= 0)
    {
        return "A-00";
    }
    if (appointmentID < 10)
    {
        return "A-0" + to_string(appointmentID);
    }
    return "A-" + to_string(appointmentID);
}

} // namespace medicore
