# MediCore — Intelligent Healthcare Management & Emergency Dispatch System

A university **Data Structures and Algorithms (DSA)** semester project built in **C++17** with **SFML 3.1.0** and **CMake + Ninja**.

> **Academic Simulation Notice:** MediCore's emergency dispatch module uses fictional demonstration data and a deterministic academic priority formula. **Simulation only — not a clinical triage tool.**

---

## What MediCore does

MediCore is a nine-screen desktop app. It includes patient and doctor records, appointment check-in, simulated emergency dispatch, department routing, a DSA Monitor, reports, and CSV storage.

The DSA Monitor shows the five structures behind these workflows. Use **Demo Mode** to try rotations, collisions, queue and heap operations, and BFS steps on separate in-memory fixtures. **Live Records** lets you inspect the running app's structures and explore routing.

The burgundy interface uses translucent cards, an image-based background blurred once at startup, and a sharp hologram on the dashboard. Headings use locally installed Georgia Bold when available. Buttons, tables, and other body text use the bundled Lato fonts.

**Data & Settings** previews saved CSV rows and reports invalid rows on reload. Appointment history is retained, and pending emergency cases preserve their ID counters across restarts. Save All uses a staging journal to recover from an interrupted save.

---

## Technology Stack

- **Language:** C++17 (`MinGW-w64 GCC 16.2.0`, POSIX threads, UCRT)
- **GUI Framework:** SFML `3.1.0` (fetched & statically linked via CMake `FetchContent`)
- **Build System:** CMake `4.4.4` + Ninja `1.13.2`
- **IDE:** Google Antigravity
- **Team Size:** 2
- **Repository:** <https://github.com/urwa1713/MediCore-Healthcare-Management-System>

---

## Core Data Structures (Manual Implementations Only)

| Subsystem | Manager / Coordinator | Data Structure | Purpose |
| --- | --- | --- | --- |
| Patient Records | `PatientManager` | `AVLTree` | Sorted storage & `O(log N)` lookup/update/delete by `patientID` |
| Doctor Directory | `DoctorManager` | `HashTable` | Separate chaining hash table keyed by `doctorID` |
| Appointment Queue | `AppointmentManager` | `CircularQueue<Appointment>` | Fixed-capacity FIFO waiting queue |
| Emergency Simulation | `EmergencyManager` | `MaxHeap` | Priority dispatch by `(priorityScore desc, intakeSequence asc)` |
| Department Routing | `AppController` | `DepartmentGraph` | Adjacency matrix + manual-queue BFS shortest path |

### STL Compliance Policy

The five structures under `include/dsa/` and `src/dsa/` use manually managed arrays and nodes. The appointment history and GUI diagnostic lines use `std::vector` outside the required DSA implementations.

---

## Documentation

- [ENVIRONMENT_SETUP.md](ENVIRONMENT_SETUP.md) — Toolchain installation, PATH setup, CMake build & run commands, teammate replication guide
- [docs/DESIGN_BASELINE.md](docs/DESIGN_BASELINE.md) — Data models, ID rules, workflows and CSV schemas
- [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) — Layered architecture, ownership rules, dependency boundaries, SFML 3.1.0 loop design
- [docs/INTERFACES.md](docs/INTERFACES.md) — DSA operations, complexity and module contracts
- [docs/GUI_ARCHITECTURE.md](docs/GUI_ARCHITECTURE.md) and [docs/UI_REVIEW.md](docs/UI_REVIEW.md) — Screen flow, shared styling, rendering and current limitations
- [docs/VIVA_GUIDE.md](docs/VIVA_GUIDE.md) — Demo steps and explanation of the five structures
- [Original SRS v2.0](docs/MediCore_Detailed_SRS_v2_HashTable.docx) — Requirements baseline. The Markdown guides describe the current implementation.

---

## Quick Build & Run

See [ENVIRONMENT_SETUP.md](ENVIRONMENT_SETUP.md) for full prerequisite installation instructions.

```powershell
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build --target MediCore
.\build\bin\MediCore.exe
```

The standard `build/bin/` executable uses the project's `data/` folder. A portable copy uses `data/` beside the executable. A fresh checkout starts with the default departments and empty patient, doctor, appointment, and emergency records. Use Demo Mode for preloaded DSA fixtures. Local CSV data and exported reports are ignored by Git.

Keep `assets/` next to the executable. To run a WinLibs build on a Windows PC without WinLibs on `PATH`, provide the matching MinGW runtime DLLs beside the executable. [Runtime setup](ENVIRONMENT_SETUP.md#5-run-command)

To build and run the automated checks:

```powershell
cmake --build build --target MediCoreAppointmentTests MediCoreGuiTests
ctest --test-dir build --output-on-failure
```

The GUI suite requires an interactive Windows desktop. The tests use fixture CSV files.
