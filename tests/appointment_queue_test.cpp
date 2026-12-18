#include "controllers/AppController.hpp"
#include "dsa/CircularQueue.hpp"
#include "managers/AppointmentManager.hpp"
#include "managers/PatientManager.hpp"
#include "persistence/FileManager.hpp"

#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>

using namespace std;
using namespace medicore;

namespace
{

void testQ01CircularReuse()
{
    CircularQueue<char> q(3);
    assert(q.capacity() == 3);
    assert(q.isEmpty());

    assert(q.enqueue('A'));
    assert(q.enqueue('B'));

    char out = '\0';
    assert(q.dequeue(out));
    assert(out == 'A');

    assert(q.enqueue('C'));
    assert(q.enqueue('D'));
    assert(q.isFull());
    assert(q.size() == 3);

    char snap[3] = {};
    assert(q.snapshot(snap, 3) == 3);
    assert(snap[0] == 'B');
    assert(snap[1] == 'C');
    assert(snap[2] == 'D');
}

void testQ02DequeueEmptyQueue()
{
    CircularQueue<int> q(4);
    assert(q.isEmpty());
    int out = 999;
    assert(!q.dequeue(out));
    assert(out == 999);
    assert(!q.peek(out));
    assert(out == 999);
    assert(q.isEmpty());
    assert(q.size() == 0);
}

void testQ03OverflowPreservesExisting()
{
    CircularQueue<int> q(3);
    assert(q.enqueue(10));
    assert(q.enqueue(20));
    assert(q.enqueue(30));
    assert(q.isFull());

    // Overflow must fail safely without overwriting existing elements
    assert(!q.enqueue(40));
    assert(q.size() == 3);

    int snap[3] = {};
    assert(q.snapshot(snap, 3) == 3);
    assert(snap[0] == 10 && snap[1] == 20 && snap[2] == 30);
}

void testQ04WrapAroundAndBoundaryCases()
{
    // Single-element enqueue / repeated peek / dequeue back to empty
    {
        CircularQueue<int> single(2);
        assert(single.enqueue(77));
        assert(single.size() == 1);
        int val = 0;
        for (int i = 0; i < 5; ++i)
        {
            assert(single.peek(val));
            assert(val == 77);
            assert(single.size() == 1);
        }
        assert(single.dequeue(val));
        assert(val == 77);
        assert(single.isEmpty());
        assert(!single.dequeue(val));
    }

    // Repeated wrap-around + full-after-wrap + drain to empty + clear()
    CircularQueue<int> q(4);
    int nextPush = 1;
    int nextPop = 1;
    for (int cycle = 0; cycle < 15; ++cycle)
    {
        assert(q.enqueue(nextPush++));
        assert(q.enqueue(nextPush++));
        int popped = 0;
        assert(q.dequeue(popped));
        assert(popped == nextPop++);

        // Drain occasionally or keep bounded
        if (q.size() >= 3)
        {
            assert(q.dequeue(popped));
            assert(popped == nextPop++);
        }
    }

    while (!q.isEmpty())
    {
        int popped = 0;
        assert(q.dequeue(popped));
        assert(popped == nextPop++);
    }
    assert(q.isEmpty());

    // Fill to full after wrap-around
    q.enqueue(100);
    q.enqueue(200);
    int tmp = 0;
    assert(q.dequeue(tmp));
    assert(q.enqueue(300));
    assert(q.enqueue(400));
    assert(q.enqueue(500)); // now front!=0 and queue is full (4/4)
    assert(q.isFull());
    assert(!q.enqueue(600));

    int snap[4] = {};
    assert(q.snapshot(snap, 4) == 4);
    assert(snap[0] == 200 && snap[1] == 300 && snap[2] == 400 && snap[3] == 500);

    q.clear();
    assert(q.isEmpty());
    assert(q.size() == 0);
    assert(q.enqueue(9));
    assert(q.peek(tmp) && tmp == 9);
}

void testDefaultCapacity64AndInvalidCapacity()
{
    CircularQueue<int> badZero(0);
    assert(badZero.capacity() == 0);
    assert(!badZero.enqueue(1));

    CircularQueue<Appointment> defaultQueue;
    assert(defaultQueue.capacity() == 64);

    for (int i = 1; i <= 64; ++i)
    {
        Appointment a;
        a.appointmentID = i;
        a.patientID = 2000 + i;
        a.arrivalSequence = i;
        assert(defaultQueue.enqueue(a));
    }
    assert(defaultQueue.isFull());
    Appointment overflow{65, 2065, 65, AppointmentStatus::Waiting};
    assert(!defaultQueue.enqueue(overflow));

    // Serve 20, wrap-around 20 more
    for (int i = 1; i <= 20; ++i)
    {
        Appointment out;
        assert(defaultQueue.dequeue(out));
        assert(out.appointmentID == i);
    }
    for (int i = 65; i <= 84; ++i)
    {
        Appointment a{i, 2000 + i, i, AppointmentStatus::Waiting};
        assert(defaultQueue.enqueue(a));
    }
    assert(defaultQueue.isFull());
    Appointment front;
    assert(defaultQueue.peek(front));
    assert(front.appointmentID == 21);
}

void testAppointmentManagerAndPersistence()
{
    PatientManager pm;
    assert(pm.addPatient(PatientRecord{2001, "Ali Khan", 22, "0300-1111111", "Routine"}));
    assert(pm.addPatient(PatientRecord{2002, "Sara Ahmed", 29, "0300-2222222", ""}));
    assert(pm.addPatient(PatientRecord{2003, "Bilal Tariq", 35, "", "Checkup"}));

    AppointmentManager am(&pm, 4);
    Appointment created;

    // Invalid patient reference rejected
    assert(!am.enqueueAppointmentWithID(1, 9999, created));
    assert(am.isQueueEmpty());

    // Valid check-ins
    assert(am.enqueueAppointmentWithID(1, 2001, created));
    assert(created.appointmentID == 1 && created.arrivalSequence == 1);
    assert(am.enqueueAppointmentWithID(2, 2002, created));
    assert(created.appointmentID == 2 && created.arrivalSequence == 2);

    // Duplicate appointment ID rejected
    assert(!am.enqueueAppointmentWithID(1, 2003, created));
    assert(am.getQueuedCount() == 2);

    // Preview does not remove
    Appointment peeked;
    assert(am.peekNextAppointment(peeked));
    assert(peeked.appointmentID == 1 && am.getQueuedCount() == 2);

    // Serve first -> second becomes front, duplicate served ID still rejected
    Appointment served;
    assert(am.callNextAppointment(served));
    assert(served.appointmentID == 1 && served.status == AppointmentStatus::Served);
    assert(am.peekNextAppointment(peeked) && peeked.appointmentID == 2);
    assert(!am.enqueueAppointmentWithID(1, 2003, created));

    // Check in 3 and 4, cancel 3 -> 2 and 4 remain in FIFO order
    assert(am.enqueueAppointmentWithID(3, 2003, created));
    assert(am.enqueueAppointmentWithID(4, 2001, created));
    assert(am.cancelAppointment(3));
    assert(am.getQueuedCount() == 2);

    Appointment waiting[4];
    assert(am.listQueuedAppointments(waiting, 4) == 2);
    assert(waiting[0].appointmentID == 2 && waiting[1].appointmentID == 4);

    // Persistence round-trip + malformed row diagnostics
    const string testDir = "medicore_test_output/appt_unit_data";
    std::error_code ec;
    std::filesystem::remove_all(testDir, ec);

    FileManager fm(testDir);
    PersistenceReport missingReport;
    AppointmentManager emptyCheck(&pm);
    assert(fm.loadAppointments(emptyCheck, missingReport));
    assert(missingReport.missingFilesCreatedOrDefaulted);

    PersistenceReport savePatReport;
    assert(fm.savePatients(pm, savePatReport));
    PersistenceReport saveApptReport;
    assert(fm.saveAppointments(am, saveApptReport));
    assert(saveApptReport.recordsSaved == 4); // 2 waiting + 2 historical (Served, Cancelled)

    // Reload into fresh managers
    PatientManager pmReload;
    PersistenceReport loadPatReport;
    assert(fm.loadPatients(pmReload, loadPatReport));
    AppointmentManager amReload(&pmReload, 4);
    PersistenceReport loadApptReport;
    assert(fm.loadAppointments(amReload, loadApptReport));

    assert(amReload.getQueuedCount() == 2);
    assert(amReload.getHistoryCount() == 2);
    Appointment reloadedWaiting[4];
    assert(amReload.listQueuedAppointments(reloadedWaiting, 4) == 2);
    assert(reloadedWaiting[0].appointmentID == 2);
    assert(reloadedWaiting[1].appointmentID == 4);
    assert(amReload.getNextSuggestedAppointmentID() >= 5);

    // Out-of-order + malformed CSV diagnostics test
    {
        std::ofstream badOut(testDir + "/appointments.csv", std::ios::binary | std::ios::trunc);
        badOut << "appointmentID,patientID,arrivalSequence,status\n";
        badOut << "12,2002,20,Waiting\n";
        badOut << "bad_id,2001,21,Waiting\n";      // malformed ID
        badOut << "13,9999,22,Waiting\n";        // missing patient
        badOut << "13,2002,22,Waiting\n";        // corrected row should be accepted
        badOut << "12,2001,23,Waiting\n";        // duplicate ID
        badOut << "11,2001,10,Waiting\n";        // earlier arrivalSequence listed later
        badOut << "14,2003,24,UnknownState\n";   // invalid status
    }

    AppointmentManager amDiag(&pmReload, 8);
    PersistenceReport diagReport;
    assert(fm.loadAppointments(amDiag, diagReport));
    assert(amDiag.getQueuedCount() == 3);
    assert(diagReport.skippedInvalidRows == 2);
    assert(diagReport.skippedInvalidReferences == 1);
    assert(diagReport.skippedDuplicateIDs == 1);
    assert(diagReport.diagnosticCount == 4);
    assert(diagReport.diagnostics[0].filename == "appointments.csv");
    assert(diagReport.diagnostics[0].rowNumber == 3);

    Appointment ordered[4];
    assert(amDiag.listQueuedAppointments(ordered, 4) == 3);
    assert(ordered[0].appointmentID == 11); // seq 10 first
    assert(ordered[1].appointmentID == 12); // seq 20 second
    assert(ordered[2].appointmentID == 13);

    for (int i = 0; i < 300; ++i)
    {
        Appointment item;
        assert(amDiag.enqueueAppointment(2001, item));
        assert(amDiag.cancelAppointment(item.appointmentID));
    }
    assert(fm.saveAppointments(amDiag, diagReport));
    AppointmentManager historyReloaded(&pmReload, 8);
    assert(fm.loadAppointments(historyReloaded, diagReport));
    assert(historyReloaded.getHistoryCount() == 300);
    assert(historyReloaded.countHistory(AppointmentStatus::Cancelled) == 300);
    FileManager::PreviewRow preview[10];
    int shown = 0;
    int total = 0;
    assert(fm.previewSavedCsv(FileManager::PreviewFile::Appointments, preview, 10, shown, total));
    assert(shown == 10 && total == 303);
    assert(preview[3].details.find("Cancelled") != string::npos);

    std::filesystem::remove_all(testDir, ec);
}

void testEmergencyHeapAndSavedState()
{
    MaxHeap heap(4);
    const EmergencyCase examples[] = {
        {1, 7, DemoEmergencyCategory::RoutineCheck, 20, 1},
        {2, 7, DemoEmergencyCategory::RoutineCheck, 50, 2},
        {3, 7, DemoEmergencyCategory::RoutineCheck, 30, 3},
        {4, 7, DemoEmergencyCategory::RoutineCheck, 50, 4}
    };
    EmergencyCase item;
    assert(!heap.extractMax(item));
    for (const auto& example : examples) assert(heap.insert(example));
    assert(!heap.insert(examples[0]));
    assert(heap.peekMax(item) && item.caseID == 2);
    EmergencyCase ordered[4];
    assert(heap.collectPriorityOrdered(ordered, 4) == 4 && heap.size() == 4);
    assert(ordered[0].caseID == 2 && ordered[1].caseID == 4);
    assert(ordered[2].caseID == 3 && ordered[3].caseID == 1);
    for (const auto& expected : ordered)
        assert(heap.extractMax(item) && item.caseID == expected.caseID);
    assert(!heap.extractMax(item));
    assert(heap.buildHeap(examples, 4));
    assert(heap.peekMax(item) && item.caseID == 2);

    const string directory = "medicore_test_output/full_state";
    std::filesystem::create_directories(directory);
    AppController state(directory);
    state.seedDefaultDepartments();
    assert(state.patients().addPatient({7, "Demo Patient", 24, "", ""}));
    assert(state.doctors().addDoctor({102, "Demo Doctor", "Radiology", 5}));
    Appointment appointment;
    assert(state.appointments().enqueueAppointment(7, appointment));
    assert(state.patientHasPendingWork(7) && !state.patientHasPendingWork(8));
    assert(!state.emergencies().addSimulationCase(8, DemoEmergencyCategory::CriticalSimulation, 5, item));
    assert(!state.emergencies().addSimulationCase(7, DemoEmergencyCategory::CriticalSimulation, 31, item));
    assert(state.emergencies().addSimulationCase(7, DemoEmergencyCategory::MinorInjury, 6, item));
    assert(state.emergencies().addSimulationCase(7, DemoEmergencyCategory::CriticalSimulation, 3, item));
    assert(item.caseID == 2 && item.priorityScore == 100);
    assert(!state.emergencies().addLoadedCase(item));
    assert(state.emergencies().addSimulationCase(7, DemoEmergencyCategory::CriticalSimulation, 5, item));

    PersistenceReport report;
    assert(state.saveState(report) && report.recordsSaved == 23);
    {
        std::ofstream duplicate(directory + "/emergencies.csv", std::ios::app);
        duplicate << "2,7,4,100,2,Pending,3\n";
        duplicate << "9,8,4,100,9,Pending,3\n";
        duplicate << "10,7,4,50,10,Pending,3\n";
    }

    AppController reloaded(directory);
    assert(reloaded.reloadState(report) && report.recordsLoaded == 23);
    assert(report.skippedDuplicateIDs == 1 && report.skippedInvalidReferences == 1 && report.skippedInvalidRows == 1);
    assert(reloaded.patients().patientExists(7) && reloaded.doctors().doctorExists(102));
    assert(reloaded.appointments().getQueuedCount() == 1 && reloaded.emergencies().getActiveCaseCount() == 3);
    assert(reloaded.emergencies().dispatchNextCase(item));
    assert(item.caseID == 2 && item.status == EmergencyStatus::Dispatched);
    int route[DepartmentGraph::MAX_DEPARTMENTS];
    assert(reloaded.findDepartmentRoute(0, item.destinationDeptID, route, DepartmentGraph::MAX_DEPARTMENTS) == 3);
    assert(route[0] == 0 && route[1] == 1 && route[2] == 3);
    assert(reloaded.emergencies().addSimulationCase(7, DemoEmergencyCategory::RoutineCheck, 0, item));
    assert(item.caseID == 4 && item.intakeSequence == 4);
    assert(reloaded.emergencies().dispatchNextCase(item) && item.caseID == 3);
    assert(reloaded.saveState(report) && report.recordsSaved == 22);
    AppController afterDispatch(directory);
    assert(afterDispatch.reloadState(report) && afterDispatch.emergencies().getActiveCaseCount() == 2);
    assert(afterDispatch.emergencies().peekHighestPriorityCase(item) && item.caseID == 1);
    while (afterDispatch.emergencies().dispatchNextCase(item)) {}
    assert(afterDispatch.saveState(report));
    AppController emptyHeap(directory);
    assert(emptyHeap.reloadState(report) && emptyHeap.emergencies().isHeapEmpty());
    assert(emptyHeap.emergencies().addSimulationCase(7, DemoEmergencyCategory::RoutineCheck, 0, item));
    assert(item.caseID == 5 && item.intakeSequence == 5);

    assert(afterDispatch.resetDemoData(report) && report.recordsSaved == 17);
    AppController afterReset(directory);
    assert(afterReset.reloadState(report) && afterReset.departments().departmentCount() == 7);
    assert(afterReset.patients().getPatientCount() == 0 && afterReset.doctors().getDoctorCount() == 0);
    assert(afterReset.appointments().isQueueEmpty() && afterReset.emergencies().isHeapEmpty());

    // If a later CSV cannot be backed up, Save All keeps the earlier files.
    const auto blocked = std::filesystem::path(directory) / "emergencies.csv";
    assert(std::filesystem::remove(blocked));
    assert(std::filesystem::create_directory(blocked));
    assert(!state.saveState(report) && report.recordsSaved == 0);
    PatientManager unchanged;
    assert(state.files().loadPatients(unchanged, report) && unchanged.getPatientCount() == 0);
    assert(std::filesystem::remove(blocked));
}

void testInterruptedSaveRecovery()
{
    namespace fs = std::filesystem;
    const fs::path directory = "medicore_test_output/interrupted_save";
    const auto stage = directory / ".medicore-save";
    fs::create_directories(directory);
    AppController original(directory.u8string());
    original.seedDefaultDepartments();
    assert(original.patients().addPatient({7, "Before Save", 24, "", ""}));
    PersistenceReport report;
    assert(original.saveState(report));

    for (bool committed : {false, true})
    {
        assert(fs::create_directory(stage));
        std::ofstream(stage / "managed-v1").close();
        std::ofstream(stage / "prepared") << "111111";
        for (const auto* file : {"departments.csv", "department_edges.csv", "doctors.csv",
                                 "appointments.csv", "emergencies.csv"})
            std::ofstream(stage / file).close();
        fs::copy_file(directory / "patients.csv", stage / "patients.csv.bak");
        std::ofstream(directory / "patients.csv") << "patientID,name,age,contact,notes\n8,After Save,25,,\n";
        if (committed) std::ofstream(stage / "committed") << "done";

        AppController recovered(directory.u8string());
        assert(recovered.reloadState(report));
        assert(recovered.patients().getPatientCount() == 1);
        assert(recovered.patients().patientExists(committed ? 8 : 7));
        assert(!fs::exists(stage));
    }
}

} // namespace

int main()
{
    for (int run = 0; run < 2; ++run)
    {
        testQ01CircularReuse();
        testQ02DequeueEmptyQueue();
        testQ03OverflowPreservesExisting();
        testQ04WrapAroundAndBoundaryCases();
        testDefaultCapacity64AndInvalidCapacity();
        testAppointmentManagerAndPersistence();
    }

    testEmergencyHeapAndSavedState();
    testInterruptedSaveRecovery();
    std::cout << "EMERGENCY_HEAP_AND_FULL_STATE_TESTS_PASSED\n";
    std::cout << "ALL_APPOINTMENT_QUEUE_TESTS_PASSED\n";
    return 0;
}
