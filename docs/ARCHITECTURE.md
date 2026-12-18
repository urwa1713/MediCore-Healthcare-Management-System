# MediCore — System Architecture (SRS v2.0 Aligned)

## 1. Layered Architecture Overview

MediCore uses a strict layered architecture separating SFML screen modules, application coordination, domain managers, manual DSA containers, data models, and CSV persistence.

```mermaid
flowchart TD
    APP["GUI Shell<br/>medicore::Application (SFML 3.1.0)"] --> SCR["9 IScreen modules<br/>Dashboard, Patients, Doctors, Appointments,<br/>Emergency, Routing, DSA Monitor, Reports, Data"]
    SCR --> CTRL["Controller Layer<br/>AppController & ScreenManager"]
    CTRL --> PM["PatientManager (Member A)"]
    CTRL --> DM["DoctorManager (Member B)"]
    CTRL --> AM["AppointmentManager (Member B)"]
    CTRL --> EM["EmergencyManager (Member B)"]
    CTRL --> DG["DepartmentGraph / BFS (Shared)"]
    CTRL --> FM["FileManager (Split A/B/Shared)"]

    PM --> AVL["AVLTree (Member A)"]
    DM --> HT["HashTable (Member B)"]
    AM --> CQ["CircularQueue<Appointment> (Member B)"]
    EM --> MH["MaxHeap (Member B)"]

    AVL --> MOD["Models<br/>PatientRecord, DoctorRecord, Appointment,<br/>EmergencyCase, Department"]
    HT --> MOD
    CQ --> MOD
    MH --> MOD
    DG --> MOD
```

---

## 2. Layer Responsibilities & Team Ownership

1. **Models (`include/models/`) — Shared Baseline**
   - Plain C++17 structs and `enum class` status/category types (`AppointmentStatus` = `Waiting/Served/Cancelled`; `EmergencyStatus` = `Pending/Dispatched/Completed`).
   - Zero dependencies on DSA structures, managers, persistence, or SFML.
2. **DSA Layer (`include/dsa/` & `src/dsa/`)**
   - **Member A:** `AVLTree`
   - **Member B:** `CircularQueue<T>`, `MaxHeap`, `HashTable` (`doctorID % bucketCount_`, default 10 buckets)
   - **Shared:** `DepartmentGraph` (32-department adjacency matrix, manual array-queue BFS)
   - Strictly forbidden from using STL containers or `<algorithm>`.
3. **Managers (`include/managers/` & `src/managers/`)**
   - **Member A:** `PatientManager`
   - **Member B:** `DoctorManager`, `AppointmentManager`, `EmergencyManager`
   - Domain validation, monotonic ID/sequence assignment, cross-reference validation, and `lastError_` reporting.
4. **Persistence (`include/persistence/` & `src/persistence/`)**
   - `FileManager` uses `std::ifstream` and `std::ofstream` with RFC 4180 CSV escaping/parsing and per-row `PersistenceDiagnostic` reporting (`filename`, `rowNumber`, `reason`).
   - Individual CSV saves replace files through temporary files. Save All uses a staging journal and backups. The next load or save recovers an interrupted transaction.
   - Separate method contracts allow parallel implementation:
     - **Member A:** `loadPatients` / `savePatients`, `loadDoctors` / `saveDoctors`
     - **Member B:** `loadAppointments` / `saveAppointments`, `loadEmergencies` / `saveEmergencies`
     - **Shared:** `loadDepartments` / `saveDepartments`, `loadDepartmentEdges` / `saveDepartmentEdges`, `loadAll` / `saveAll`
5. **Controllers (`include/controllers/` & `src/controllers/`) — Shared**
   - `AppController` owns all managers, `DepartmentGraph`, `ScreenManager`, and `FileManager`, wiring non-owning pointers (`DoctorManager -> DepartmentGraph`, `AppointmentManager -> PatientManager`, `EmergencyManager -> PatientManager`, `EmergencyManager -> DepartmentGraph`) and coordinating post-dispatch BFS routing.
6. **GUI (`include/gui/` & `src/gui/`)**
   - `Application` owns `sf::RenderWindow`, `FontManager`, `AppController`, and an array of nine `IScreen*` modules sized by `ScreenManager::SCREEN_COUNT`:
     - **Member A:** `PatientScreen`, `DoctorScreen`
     - **Member B:** `AppointmentScreen`, `EmergencyScreen`
     - **Shared:** `DashboardScreen`, `RoutingScreen`, `DsaMonitorScreen`, `ReportsScreen`, `DataScreen`, `Application`

---

## 3. Memory Ownership & Lifetime Rules

- **Single Ownership:**
  - `CircularQueue<T>` owns `T* buffer_` (`new T[]` / `delete[]`).
  - `AVLTree` owns all `Node*` nodes (post-order `delete` in `~AVLTree()`).
  - `MaxHeap` owns `EmergencyCase* heap_` (`new EmergencyCase[]` / `delete[]`).
  - `HashTable` owns `BucketNode** buckets_` and all chained `BucketNode*` nodes (`delete` + `delete[]`).
  - `DepartmentGraph` owns fixed-size member arrays (`departments_`, `active_`, `adjMatrix_`).
- **Copy/Move Semantics:** All owning DSA classes, managers, `AppController`, and `Application` disable copy and move operations (`= delete`) to prevent shallow copies, double-frees, or dangling pointers.
- **Non-Owning References:** `DoctorManager` holds `const DepartmentGraph*`; `AppointmentManager` holds `const PatientManager*`; `EmergencyManager` holds `const PatientManager*` and `const DepartmentGraph*` — all owned by `AppController` for the full application lifetime.

---

## 4. C++17 & STL Boundary Rules

| Category | Status | Examples |
| --- | --- | --- |
| Text & File I/O | **Allowed** | `std::string`, `std::ifstream`, `std::ofstream`, `<iostream>` |
| Basic Utilities | **Allowed** | `<cmath>`, `<cstdlib>`, `<cctype>`, `<optional>` (SFML 3 `pollEvent`) |
| GUI Library | **Allowed** | `<SFML/Graphics.hpp>`, `<SFML/Window.hpp>`, `<SFML/System.hpp>` |
| STL Containers | **Outside the manual DSA layer** | Appointment history and GUI diagnostic text use `std::vector`. The five required structures use manual storage. |
| STL Adapters / Algorithms | **Excluded from core DSA implementations** | The queue, heap, hash chains, AVL rotations and BFS do not use STL containers or adapters to perform their core operations. |
