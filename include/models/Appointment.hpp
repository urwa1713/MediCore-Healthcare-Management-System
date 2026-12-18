#pragma once

namespace medicore
{

/**
 * @brief Lifecycle states for a queued patient appointment (SRS v2.0 aligned).
 */
enum class AppointmentStatus
{
    Waiting = 0,   ///< Enqueued in CircularQueue awaiting consultation
    Served = 1,    ///< Dequeued and served via Serve Next
    Cancelled = 2  ///< Cancelled prior to service
};

/**
 * @brief Represents a FIFO appointment entry managed by CircularQueue.
 *
 * Validation & Uniqueness Rules:
 * - appointmentID: Positive integer (>= 1), unique across all appointments.
 *   Presentation formatting (e.g., "A-01", "A-02") is handled separately in the GUI layer.
 * - patientID: Positive integer (>= 1), must reference an existing PatientRecord.
 * - arrivalSequence: Positive monotonically increasing integer (>= 1) indicating FIFO order.
 * - status: Valid AppointmentStatus enum value [0, 2] (Waiting, Served, Cancelled).
 */
struct Appointment
{
    int appointmentID = 0;                                 ///< Unique positive identifier (>= 1)
    int patientID = 0;                                     ///< Foreign key to PatientRecord::patientID (>= 1)
    int arrivalSequence = 0;                               ///< Monotonic FIFO arrival counter (>= 1)
    AppointmentStatus status = AppointmentStatus::Waiting; ///< Current appointment state
};

} // namespace medicore
