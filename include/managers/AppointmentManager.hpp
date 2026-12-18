#pragma once

#include "dsa/CircularQueue.hpp"
#include "managers/PatientManager.hpp"
#include "models/Appointment.hpp"

#include <memory>
#include <string>
#include <vector>

namespace medicore
{

/**
 * @brief Coordinates FIFO appointment queueing backed by CircularQueue<Appointment> (Member B ownership).
 *
 * Workflow: AppointmentManager -> CircularQueue<Appointment>
 *
 * Validation & Error Handling:
 * - Verifies `patientID` exists in PatientManager before enqueueing.
 * - Assigns monotonic `appointmentID` (>= 1) and `arrivalSequence` (>= 1) when created live.
 * - During CSV reload (`enqueueLoadedAppointment`), validates uniqueness and advances
 *   `nextAppointmentID_` and `nextArrivalSequence_` past loaded values to prevent ID collisions
 *   after restarting the application.
 * - `listQueuedAppointments()` reads queue contents non-destructively in FIFO order.
 */
class AppointmentManager
{
public:
    explicit AppointmentManager(const PatientManager* patientManager = nullptr,
                                int queueCapacity = CircularQueue<Appointment>::DEFAULT_CAPACITY);
    ~AppointmentManager();

    AppointmentManager(const AppointmentManager&) = delete;
    AppointmentManager& operator=(const AppointmentManager&) = delete;

    void setPatientManager(const PatientManager* patientManager);
    const PatientManager* getPatientManager() const;

    bool enqueueAppointment(int patientID, Appointment& outCreated);
    bool enqueueAppointmentWithID(int appointmentID, int patientID, Appointment& outCreated);
    bool enqueueLoadedAppointment(const Appointment& appointment);
    bool addLoadedHistoryAppointment(const Appointment& appointment);
    bool callNextAppointment(Appointment& outAppointment);
    bool peekNextAppointment(Appointment& outAppointment) const;
    bool cancelAppointment(int appointmentID);

    int listQueuedAppointments(Appointment* outAppointments, int maxCount) const;
    int listHistoryAppointments(Appointment* outAppointments, int maxCount) const;
    int getHistoryCount() const;
    int countHistory(AppointmentStatus status) const;
    int getNextSuggestedAppointmentID() const;
    bool isAppointmentIDUsed(int appointmentID) const;

    bool isQueueFull() const;
    bool isQueueEmpty() const;
    int getQueuedCount() const;
    int getQueueCapacity() const;
    void clear();

    // Capture the queue, history and counters before a CSV-backed operation.
    class Snapshot
    {
        friend class AppointmentManager;
        std::unique_ptr<Appointment[]> waiting_;
        std::vector<Appointment> history_;
        int waitingCount_ = 0;
        long long nextID_ = 1;
        long long nextSequence_ = 1;
    };
    Snapshot captureState() const;
    void restoreState(Snapshot&& snapshot);

    const std::string& getLastError() const;
    static std::string formatDisplayID(int appointmentID);

private:
    CircularQueue<Appointment> queue_;
    const PatientManager* patientManager_ = nullptr; ///< Non-owning pointer
    std::vector<Appointment> history_;
    long long nextAppointmentID_ = 1;
    long long nextArrivalSequence_ = 1;
    std::string lastError_;

    void recordHistory(const Appointment& appointment);
};

} // namespace medicore
