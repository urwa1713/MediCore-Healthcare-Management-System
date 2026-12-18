#include "controllers/AppController.hpp"

#include <memory>

namespace medicore
{

AppController::AppController(const std::string& dataDirectory)
    : doctorManager_(&departmentGraph_), appointmentManager_(&patientManager_),
      emergencyManager_(&patientManager_, &departmentGraph_), fileManager_(dataDirectory)
{
}

AppController::~AppController() = default;

bool AppController::initialize()
{
    PersistenceReport report;
    return reloadState(report);
}

bool AppController::saveState(PersistenceReport& report)
{
    const bool ok = fileManager_.saveAll(departmentGraph_, patientManager_, doctorManager_,
                                         appointmentManager_, emergencyManager_, report);
    lastError_ = fileManager_.getLastError();
    return ok;
}

bool AppController::reloadState(PersistenceReport& report)
{
    const bool ok = fileManager_.loadAll(departmentGraph_, patientManager_, doctorManager_,
                                         appointmentManager_, emergencyManager_, report);
    lastError_ = fileManager_.getLastError();
    return ok;
}

bool AppController::resetDemoData(PersistenceReport& report)
{
    seedDefaultDepartments();
    patientManager_.clear();
    doctorManager_.clear();
    appointmentManager_.clear();
    emergencyManager_.clear();
    return saveState(report);
}

void AppController::seedDefaultDepartments()
{
    departmentGraph_.seedDefaultDepartments();
    departmentGraph_.seedDefaultEdges();
}

int AppController::findDepartmentRoute(int start, int target, int* outPath, int maxPathLength)
{
    return departmentGraph_.findShortestPath(start, target, outPath, maxPathLength);
}

bool AppController::patientHasPendingWork(int patientID) const
{
    const int queued = appointmentManager_.getQueuedCount();
    std::unique_ptr<Appointment[]> appointments(new Appointment[queued]);
    const int appointmentCount = appointmentManager_.listQueuedAppointments(appointments.get(), queued);
    for (int i = 0; i < appointmentCount; ++i)
        if (appointments[i].patientID == patientID) return true;

    const int active = emergencyManager_.getActiveCaseCount();
    std::unique_ptr<EmergencyCase[]> cases(new EmergencyCase[active]);
    const int caseCount = emergencyManager_.listActiveCases(cases.get(), active);
    for (int i = 0; i < caseCount; ++i)
        if (cases[i].patientID == patientID) return true;
    return false;
}

PatientManager& AppController::patients() { return patientManager_; }
DoctorManager& AppController::doctors() { return doctorManager_; }
AppointmentManager& AppController::appointments() { return appointmentManager_; }
EmergencyManager& AppController::emergencies() { return emergencyManager_; }
DepartmentGraph& AppController::departments() { return departmentGraph_; }
ScreenManager& AppController::screens() { return screenManager_; }
FileManager& AppController::files() { return fileManager_; }
const std::string& AppController::getLastError() const { return lastError_; }

} // namespace medicore
