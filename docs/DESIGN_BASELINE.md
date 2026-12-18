# MediCore Design Baseline and Current Behavior

## SRS and implementation

The [original SRS v2.0](MediCore_Detailed_SRS_v2_HashTable.docx) records the requirements baseline. This guide describes the implemented data structures, workflows and file formats.

---

## 1. Data Models, ID Conventions, and Validation Rules

All record definitions reside in `include/models/`. Stored identifiers are strictly integers; presentation prefixes (`A-01`, `E-01`) are formatted only in the GUI layer.

| Model | Header | Key Field | ID Convention | Validation & Constraints |
| --- | --- | --- | --- | --- |
| `PatientRecord` | [PatientRecord.hpp](../include/models/PatientRecord.hpp) | `patientID` | Positive `int >= 1` | Unique; `name` non-empty; `age` in `[0, 150]`; `contact` **optional**; `notes` optional |
| `DoctorRecord` | [DoctorRecord.hpp](../include/models/DoctorRecord.hpp) | `doctorID` | Non-negative `int >= 0` | Unique; `name` & `specialty` non-empty; `departmentID` must exist in `DepartmentGraph` |
| `Appointment` | [Appointment.hpp](../include/models/Appointment.hpp) | `appointmentID` | Positive `int >= 1` (GUI: `A-01`…) | Unique; waiting rows must reference an existing patient; history can retain a removed patient's ID; `arrivalSequence >= 1`; `status` in `{Waiting, Served, Cancelled}` |
| `EmergencyCase` | [EmergencyCase.hpp](../include/models/EmergencyCase.hpp) | `caseID` | Auto-generated `int >= 1` (GUI: `E-01`…) | Unique; `patientID` exists in `AVLTree`; `demoCategory` in `[0, 4]`; `priorityScore` in `[1, 100]`; `intakeSequence >= 1`; `status` in `{Pending, Dispatched, Completed}`; `destinationDeptID` valid in `DepartmentGraph` (`-1` allowed in standalone `MaxHeap` unit tests) |
| `Department` | [Department.hpp](../include/models/Department.hpp) | `departmentID` | Non-negative `int >= 0` (`0..31`) | Unique vertex index; `name` non-empty and unique |

### Exact Status Enumerations (SRS §8.1 Aligned)

- **`AppointmentStatus`**: `Waiting (0)`, `Served (1)`, `Cancelled (2)`
- **`DemoEmergencyCategory`**: `RoutineCheck (0)`, `MinorInjury (1)`, `UrgentObservation (2)`, `AcuteSimulation (3)`, `CriticalSimulation (4)`
- **`EmergencyStatus`**: `Pending (0)`, `Dispatched (1)`, `Completed (2)`

---

## 2. Healthcare Workflows & Data Structure Contracts

1. **Patient Management (`PatientManager -> AVLTree`, Member A)**
   - Registers, searches, updates, and deletes `PatientRecord` entries keyed by `patientID >= 1`.
   - `AVLTree` maintains balance factors `{-1, 0, +1}` via **LL** (`rotateRight`), **RR** (`rotateLeft`), **LR** (`rotateLeftRight`), and **RL** (`rotateRightLeft`) rotations (`O(log N)` worst-case operations, `O(N)` in-order traversal).
2. **Doctor Management (`DoctorManager -> HashTable`, Member B backend / Member A GUI)**
   - Registers, searches, updates, and removes `DoctorRecord` entries keyed by `doctorID >= 0`.
   - Uses custom modulo hashing `hashIndex = doctorID % bucketCount_` with separate chaining.
   - Configurable bucket count; **`DEFAULT_BUCKET_COUNT = 10`** for the teaching demonstration so doctor IDs **`102`, `112`, and `132`** all collide at **bucket `2`** (`102 % 10 = 2`, `112 % 10 = 2`, `132 % 10 = 2`).
   - Validates `departmentID` via `DepartmentGraph::isValidDepartment()`.
3. **Appointment Management (`AppointmentManager -> CircularQueue<Appointment>`, Member B)**
   - Fixed-capacity circular array (`DEFAULT_CAPACITY = 64`), `O(1)` `enqueue`, `dequeue`, `peek`.
   - Non-destructive `display()` and `snapshot()` iterate `i = 0 .. count_ - 1` using `(frontIndex_ + i) % capacity_` so waiting appointments are shown in FIFO order without altering `frontIndex_`, `rearIndex_`, or `count_`.
4. **Emergency Simulation (`EmergencyManager -> MaxHeap`, Member B)**
   - Fixed-capacity array-based binary max-heap (`DEFAULT_CAPACITY = 128`).
   - `EmergencyManager` derives `priorityScore` from `DemoEmergencyCategory` and validates `patientID` and `destinationDeptID`.
   - `MaxHeap` directly supports testing arbitrary integer scores in `[1, 100]` (e.g., SRS Test H-01 scores `20, 50, 30`).
   - Deterministic tie-breaking: higher `priorityScore` first; if equal, smaller `intakeSequence` first.
   - Priority-ordered display (`displayPriorityOrder()`, `collectPriorityOrdered()`) operates on a temporary heap copy in `O(N log N)` time so the live heap remains intact.
5. **Department Routing (`AppController -> DepartmentGraph -> BFS`, Shared)**
   - Adjacency matrix supporting up to `MAX_DEPARTMENTS = 32` vertices (`0..31`).
   - `BFS()` uses a manually implemented array-based queue plus `visited` and `parent` arrays reset on every call.
   - When `startDeptID == targetDeptID` (and valid), `BFS()` succeeds immediately and `reconstructPath()` returns a 1-department route (`[startDeptID]`, length `1`).

---

## 3. Emergency Simulation & Post-Dispatch Routing Workflow

> **Simulation only — not a clinical triage tool.**
> These categories and scores are fictional software-testing examples, not medical triage classifications, diagnoses, or clinical recommendations.

| `DemoEmergencyCategory` | Enum Value | Derived `priorityScore` | Simulation Label |
| --- | --- | --- | --- |
| `RoutineCheck` | `0` | `20` | Routine Simulation Check |
| `MinorInjury` | `1` | `40` | Minor Simulation Case |
| `UrgentObservation` | `2` | `65` | Urgent Simulation Observation |
| `AcuteSimulation` | `3` | `85` | Acute Simulation Dispatch |
| `CriticalSimulation` | `4` | `100` | Critical Simulation Priority |

### Post-Dispatch Routing Flow
1. Operator selects `patientID`, `DemoEmergencyCategory`, and `destinationDeptID` (`0..6`).
2. `EmergencyManager::addSimulationCase()` auto-generates `caseID` (`>= 1`, GUI displays `E-01`, `E-02`, `E-03`), computes `priorityScore`, assigns `intakeSequence`, and inserts into `MaxHeap`.
3. Operator clicks **Dispatch Next**: `EmergencyManager::dispatchNextCase(dispatched)` calls `MaxHeap::extractMax()` and transitions status to `EmergencyStatus::Dispatched`.
4. After a successful dispatch, **Route After Dispatch** opens Department Routing and starts a route from Emergency (`departmentID = 0`) to the case's destination. The operator can choose any valid start and destination separately on the routing screen.

---

## 4. Finalized Default Departments & Undirected Graph

Default fictional hospital graph seeded when `departments.csv` / `department_edges.csv` are absent (`7` vertices, connected, undirected, unweighted):

### Default Departments (`0..6`)

| `departmentID` | `name` |
| --- | --- |
| `0` | `Emergency` |
| `1` | `Reception` |
| `2` | `General Medicine` |
| `3` | `Cardiology` |
| `4` | `Neurology` |
| `5` | `Radiology` |
| `6` | `Laboratory` |

### Default Undirected Edges (`department_edges.csv`)

| Edge | Connected Departments | Bidirectional |
| --- | --- | --- |
| `0 <-> 1` | `Emergency` <-> `Reception` | Yes (`1`) |
| `0 <-> 2` | `Emergency` <-> `General Medicine` | Yes (`1`) |
| `1 <-> 2` | `Reception` <-> `General Medicine` | Yes (`1`) |
| `1 <-> 3` | `Reception` <-> `Cardiology` | Yes (`1`) |
| `1 <-> 6` | `Reception` <-> `Laboratory` | Yes (`1`) |
| `2 <-> 4` | `General Medicine` <-> `Neurology` | Yes (`1`) |
| `2 <-> 5` | `General Medicine` <-> `Radiology` | Yes (`1`) |
| `3 <-> 5` | `Cardiology` <-> `Radiology` | Yes (`1`) |
| `3 <-> 6` | `Cardiology` <-> `Laboratory` | Yes (`1`) |
| `4 <-> 5` | `Neurology` <-> `Radiology` | Yes (`1`) |

**Example BFS Shortest-Hop Routes:**
- `Emergency (0)` -> `Cardiology (3)`: `0 -> 1 -> 3` (`Emergency -> Reception -> Cardiology`, 2 hops)
- `Emergency (0)` -> `Radiology (5)`: `0 -> 2 -> 5` (`Emergency -> General Medicine -> Radiology`, 2 hops)
- `Reception (1)` -> `Neurology (4)`: `1 -> 2 -> 4` (`Reception -> General Medicine -> Neurology`, 2 hops)
- `Emergency (0)` -> `Emergency (0)`: `0` (`Emergency`, 1-department route, 0 hops)

---

## 5. Persistence Contracts (CSV)

Persistence uses `std::ifstream` and `std::ofstream` with comma `,` delimiters and RFC 4180 quoting/escaping (`escapeCsvField` wraps fields containing `,`, `"`, `\n`, `\r` in `"..."` and escapes `"` as `""`; `parseCsvLine` parses quoted fields without STL containers).

### 5.1 File Schemas & Ownership

| File | Header Schema | Scope & Behavior | Owner |
| --- | --- | --- | --- |
| `data/patients.csv` | `patientID,name,age,contact,notes` | All active patients in `AVLTree` | **Member A** |
| `data/doctors.csv` | `doctorID,name,specialty,departmentID` | All active doctors in `HashTable` | **Member A** |
| `data/appointments.csv` | `appointmentID,patientID,arrivalSequence,status` | Waiting queue and Served/Cancelled history. On load, Waiting rows are ordered by arrival sequence. | **Member B** |
| `data/emergencies.csv` | `caseID,patientID,demoCategory,priorityScore,intakeSequence,status,destinationDeptID` | Pending cases plus a `#last_assigned` metadata row for restart-safe case IDs and intake sequences. | **Member B** |
| `data/departments.csv` | `departmentID,name` | Registered department vertices (`0..6` default) | **Shared** |
| `data/department_edges.csv` | `fromDeptID,toDeptID,bidirectional` | Undirected/directed graph edges | **Shared** |

### 5.2 Restart Safety and Diagnostics

- **History:** Appointment reports use the retained served and cancelled rows. Dispatch removes an emergency from the pending heap and from the pending CSV data.
- **Counters:** Appointment counters advance past accepted waiting and historical rows. Emergency counters advance past the saved metadata or valid pending rows, whichever is higher.
- **Saving and recovery:** Record changes are rolled back when their module save fails. Save All uses staging and backups so the next load or save can recover an interrupted replacement.
- **Load order:** `departments` -> `department_edges` -> `patients` -> `doctors` -> `appointments` -> `emergencies`.
- **Missing files:** Missing department files trigger the built-in default layout. Missing entity CSVs start with empty records. Runtime data files are kept out of source control.
- **Duplicate IDs & invalid foreign keys:** First valid record wins; duplicate primary keys and invalid `patientID`/`departmentID` references are skipped and logged.
- **Malformed row diagnostics:** The app counts skipped rows and retains up to 64 row diagnostics per operation, each with the file, row number and reason. Details can be scrolled in Data & Settings.

---

## 6. SFML 3.1.0 GUI Screens

Nine screen modules implement [IScreen](../include/gui/IScreen.hpp). The [GUI architecture guide](GUI_ARCHITECTURE.md) describes their layout and shared rendering.

### Global UX & Validation Rules (SRS §9.2 & §11)
- Visible field labels beside every input box (never placeholder-only).
- Clear non-color-only validation and status messages (text + icon/prefix, e.g., `[Error]` / `[OK]`).
- Primary actions disabled or safely rejected when preconditions fail (e.g., `Serve Next` on empty queue).
- **Stale result clearing:** Any failed search (`PatientScreen`, `DoctorScreen`) immediately clears the previous detail panel before displaying not-found feedback.
- **Confirmation prompts:** Deleting a patient, deleting a doctor, or resetting demo data requires explicit operator confirmation before mutating state.

### Screen Specifications

1. **`DashboardScreen`** ([DashboardScreen.hpp](../include/gui/DashboardScreen.hpp) — **Shared**)
   - **Layout:** Hologram hero, four stacked KPI cards, activity, staffing and status cards, and navigation shortcuts.
   - **Outputs:** Live patients, doctors, waiting appointments and pending emergency counts.
   - **Actions:** Register Patient, Refresh, Doctor Directory, Appointment Queue and Department Routing.
2. **`PatientScreen`** ([PatientScreen.hpp](../include/gui/PatientScreen.hpp) — **Member A**)
   - **Inputs:** `Patient ID` (`>= 1`), `Name`, `Age` (`0..150`), `Contact` (optional), `Notes` (optional), `Search ID`.
   - **Actions:** `Add`, `Search`, `Update`, `Delete` (with **confirmation prompt**), `Clear Form`.
   - **Outputs:** Sorted in-order table (`AVLTree::collectInorder`), AVL node count & height; clears stale details on not-found; empty state: **`"No patients registered"`**.
3. **`DoctorScreen`** ([DoctorScreen.hpp](../include/gui/DoctorScreen.hpp) — **Member A GUI** -> Member B `DoctorManager`)
   - **Inputs:** `Doctor ID` (`>= 0`), `Name`, `Specialty`, `Department ID` (`0..6`), `Search ID`, `Bucket Index` (`0..bucketCount-1`).
   - **Actions:** `Add`, `Search`, `Update`, `Delete` (with **confirmation prompt**), `View Bucket` (`FR-DOC-07`).
   - **Outputs:** Doctor details, hash index calculation (`doctorID % bucketCount`), separate-chaining bucket list visualization; clears stale details on not-found; empty state: **`"No doctors registered"`**.
4. **`AppointmentScreen`** ([AppointmentScreen.hpp](../include/gui/AppointmentScreen.hpp) — **Member B**)
   - **Inputs:** Positive `Appointment ID` and an existing `Patient ID`.
   - **Actions:** Check In, Preview Next, Serve Next, and Cancel Appointment by selected row or typed ID.
   - **Outputs:** Next appointment (`A-01`… display ID), queue size/capacity (`size / 64`), FIFO list rendered non-destructively; empty state: **`"No appointments waiting."`**; full state feedback.
5. **`EmergencyScreen`** ([EmergencyScreen.hpp](../include/gui/EmergencyScreen.hpp) — **Member B**)
   - **Mandatory Persistent Banner:** **`"Simulation only — not a clinical triage tool."`**
   - **Inputs:** `Patient ID` (`>= 1`), `Demo Category` selector (`RoutineCheck`..`CriticalSimulation`), `Destination Department` selector (`0..6`). Auto-generates `caseID` (displayed as `E-01`, `E-02`, `E-03`).
   - **Actions:** `Register Case`, `Preview Highest`, `Dispatch Next`, `Route After Dispatch` (triggers `AppController::findDepartmentRoute`).
   - **Outputs:** Score formula explanation (`category -> 20/40/65/85/100`), highest-priority root card, priority-ordered list (`collectPriorityOrdered`), post-dispatch route display; empty state: **`"No pending simulated cases."`**.
6. **`RoutingScreen`** ([RoutingScreen.hpp](../include/gui/RoutingScreen.hpp) — **Shared**)
   - **Inputs:** `Start Department`, `Destination Department`.
   - **Actions:** Find Route, Replay Animation and Reset.
   - **Outputs:** Shortest-hop BFS path on the default floor plan, with a diagram fallback for custom graphs. Shows the ordered route or a no-route message.
7. **`DataScreen`** ([DataScreen.hpp](../include/gui/DataScreen.hpp) — **Shared**)
   - **Actions:** Save All, Reload All and Reset Demo Data with confirmation.
   - **Outputs:** Resolved data directory, operation status, counts, row diagnostics and previews read from saved CSV files.
8. **DSA Monitor:** Shows live snapshots or lets users run operations on separate demo records, including stepping through BFS.
9. **Reports & Analytics:** Shows live counts, appointment statuses, pending case categories and doctor staffing. Exports the shown totals to CSV.

---

## 7. Remaining Open Instructor Confirmations (SRS §18.2)

All codebase design decisions for Phase 1 are resolved. The following external course/instructor confirmations from SRS §18.2 remain for your course viva/documentation alignment:
1. Confirm `CircularQueue` (linear) + `AVLTree`, `MaxHeap`, `HashTable`, `DepartmentGraph` (4 non-linear) satisfies the handbook's structure-count rule.
2. Confirm transparent rule-based simulation priority scoring is acceptable for the Healthcare AI project domain.
*(Note: Instructor permission for `std::string` and `std::ifstream`/`std::ofstream` and SFML 3.1.0 + MinGW-w64 GCC 16.2.0 setup is already confirmed.)*
