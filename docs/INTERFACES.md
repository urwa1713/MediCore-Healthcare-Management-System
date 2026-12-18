# MediCore Interface Specifications

This guide describes the main public operations, ownership rules and complexity. The linked headers contain the complete signatures.

---

## 1. Data Structure Interfaces (`include/dsa/`)

### 1.1 `CircularQueue<T>` ([CircularQueue.hpp](../include/dsa/CircularQueue.hpp)) — Member B

- **Backing Store:** Manually allocated contiguous array `T* buffer_` (`DEFAULT_CAPACITY = 64`, `MAX_CAPACITY = 4096`).
- **Non-Destructive Display:** `display()` and `snapshot()` traverse `i = 0 .. count_ - 1` via `(frontIndex_ + i) % capacity_` without mutating `frontIndex_`, `rearIndex_`, or `count_`.
- **Memory Ownership:** Owns `buffer_` via `new T[capacity_]` / `delete[] buffer_`. Copy/move deleted.
- **Error Handling:** Non-throwing `bool` returns (`false` when full on `enqueue`, empty on `dequeue`/`peek`).

| Method | Parameters | Return Type | Expected Complexity |
| --- | --- | --- | --- |
| `CircularQueue(int capacity = 64)` | `int capacity` `[1..4096]` | Constructor | `O(capacity)` |
| `enqueue(const T& item)` | `const T& item` | `bool` | `O(1)` |
| `dequeue(T& outItem)` | `T& outItem` | `bool` | `O(1)` |
| `peek(T& outItem) const` | `T& outItem` | `bool` | `O(1)` |
| `isEmpty() const` / `isFull() const` | — | `bool` | `O(1)` |
| `size() const` / `capacity() const` | — | `int` | `O(1)` |
| `clear()` | — | `void` | `O(N)`, clears the active slots |
| `display() const` | — | `void` | `O(N)` |
| `snapshot(T* outArray, int maxCount) const` | `T* outArray`, `int maxCount` | `int` | `O(N)` |

---

### 1.2 `AVLTree` ([AVLTree.hpp](../include/dsa/AVLTree.hpp)) — Member A

- **Backing Store:** Binary nodes (`PatientRecord data`, `Node* left`, `Node* right`, `int height`) keyed by `patientID >= 1`.
- **Rotations:** LL (`rotateRight`), RR (`rotateLeft`), LR (`rotateLeftRight`), RL (`rotateRightLeft`).
- **Memory Ownership:** Owns all `Node*` allocations; post-order cleanup in `~AVLTree()`.
- **Error Handling:** `insert()` returns `false` on `patientID <= 0` or duplicate key; `search`/`update`/`remove` return `false` when `patientID` is missing.

| Method | Parameters | Return Type | Expected Complexity |
| --- | --- | --- | --- |
| `insert(const PatientRecord& record)` | `const PatientRecord&` | `bool` | `O(log N)` |
| `search(int patientID, PatientRecord& outRecord) const` | `int`, `PatientRecord&` | `bool` | `O(log N)` |
| `update(const PatientRecord& updatedRecord)` | `const PatientRecord&` | `bool` | `O(log N)` |
| `remove(int patientID)` | `int` | `bool` | `O(log N)` |
| `inorderTraversal(VisitorFn visitor, void* context = nullptr) const` | callback + context | `void` | `O(N)` |
| `collectInorder(PatientRecord* outRecords, int maxRecords) const` | buffer + max | `int` | `O(N)` |
| `size() const` / `height() const` / `isEmpty() const` | — | `int` / `int` / `bool` | `O(1)` |
| `clear()` | — | `void` | `O(N)` |

---

### 1.3 `MaxHeap` ([MaxHeap.hpp](../include/dsa/MaxHeap.hpp)) — Member B

- **Backing Store:** Manually allocated array `EmergencyCase* heap_` (`DEFAULT_CAPACITY = 128`, `MAX_CAPACITY = 4096`).
- **Score Support & Tie-Breaking:** Supports arbitrary integer `priorityScore` values in `[1, 100]` for DSA tests; orders by `(priorityScore desc, intakeSequence asc)`.
- **Memory Ownership:** Owns `heap_` via `new EmergencyCase[capacity_]` / `delete[] heap_`.
- **Error Handling:** `insert()` returns `false` if full or invalid; `peekMax()`/`extractMax()` return `false` if empty.

| Method | Parameters | Return Type | Expected Complexity |
| --- | --- | --- | --- |
| `MaxHeap(int capacity = 128)` | `int capacity` `[1..4096]` | Constructor | `O(capacity)` |
| `insert(const EmergencyCase& item)` | `const EmergencyCase&` | `bool` | `O(log N)` |
| `peekMax(EmergencyCase& outCase) const` | `EmergencyCase&` | `bool` | `O(1)` |
| `extractMax(EmergencyCase& outCase)` | `EmergencyCase&` | `bool` | `O(log N)` |
| `buildHeap(const EmergencyCase* items, int count)` | array + count | `bool` | `O(N)` |
| `siftUp(int index)` / `siftDown(int index)` | `int` | `void` | `O(log N)` |
| `size() const` / `capacity() const` / `isEmpty() const` / `isFull() const` | — | `int` / `bool` | `O(1)` |
| `clear()` | — | `void` | `O(1)` |
| `displayPriorityOrder() const` | — | `void` | `O(N log N)` |
| `collectPriorityOrdered(EmergencyCase* outArray, int maxCount) const` | buffer + max | `int` | `O(N log N)` |
| `snapshot(EmergencyCase* outArray, int maxCount) const` | buffer + max | `int` | `O(N)` |

---

### 1.4 `HashTable` ([HashTable.hpp](../include/dsa/HashTable.hpp)) — Member B

- **Backing Store:** Array of bucket heads `BucketNode** buckets_` (`DEFAULT_BUCKET_COUNT = 10` for teaching collision demo, configurable `[1, 1009]`) with singly-linked `BucketNode` chains.
- **Custom Hash Function:** `hashIndex = doctorID % bucketCount_` (demonstrates collisions for `102, 112, 132` at bucket `2` when `bucketCount = 10`).
- **Memory Ownership:** Owns `buckets_` and every `BucketNode`; freed in `~HashTable()`.
- **Error Handling:** `insert()` returns `false` on `doctorID < 0` or duplicate `doctorID`; `search`/`update`/`remove` return `false` when absent or `doctorID < 0`.

| Method | Parameters | Return Type | Expected Complexity |
| --- | --- | --- | --- |
| `HashTable(int bucketCount = 10)` | `int bucketCount` `[1..1009]` | Constructor | `O(B)` |
| `insert(const DoctorRecord& record)` | `const DoctorRecord&` | `bool` | `O(1+α)` avg, `O(N)` worst |
| `search(int doctorID, DoctorRecord& outRecord) const` | `int`, `DoctorRecord&` | `bool` | `O(1+α)` avg, `O(N)` worst |
| `update(const DoctorRecord& updatedRecord)` | `const DoctorRecord&` | `bool` | `O(1+α)` avg, `O(N)` worst |
| `remove(int doctorID)` | `int` | `bool` | `O(1+α)` avg, `O(N)` worst |
| `displayBucket(int bucketIndex) const` | `int` | `void` | `O(chain length)` |
| `displayStatistics() const` | — | `void` | `O(B)` |
| `getBucketEntries(int bucketIndex, DoctorRecord* outRecords, int maxRecords) const` | `int`, buffer, max | `int` | `O(chain length)` |
| `collectAll(DoctorRecord* outRecords, int maxRecords) const` | buffer, max | `int` | `O(B + N)` |
| `hashFunction(int doctorID) const` | `int` | `int` | `O(1)` |
| `size() const` / `bucketCount() const` / `loadFactor() const` / `isEmpty() const` | — | `int` / `double` / `bool` | `O(1)` |
| `nonEmptyBucketCount() const` | — | `int` | `O(B)` |
| `clear()` | — | `void` | `O(B + N)` |

---

### 1.5 `DepartmentGraph` ([DepartmentGraph.hpp](../include/dsa/DepartmentGraph.hpp)) — Shared

- **Backing Store:** Fixed `MAX_DEPARTMENTS = 32` adjacency matrix `bool adjMatrix_[32][32]`, `Department departments_[32]`, and `bool active_[32]`.
- **Manual BFS Rule:** `BFS()` uses a custom array-based `int` queue, `visited[32]`, and `outParent[32]` reset on every call — never `std::queue`. When `startDeptID == targetDeptID` (and valid), returns a 1-department route `[startDeptID]`.
- **Error Handling:** Returns `false` / `0` on invalid vertex IDs, self-loops, duplicate vertices, or unreachable targets.

| Method | Parameters | Return Type | Expected Complexity |
| --- | --- | --- | --- |
| `addDepartment(const Department& dept)` | `const Department&` | `bool` | `O(1)` |
| `addEdge(int fromDeptID, int toDeptID, bool bidirectional = true)` | `int`, `int`, `bool` | `bool` | `O(1)` |
| `removeEdge(int fromDeptID, int toDeptID, bool bidirectional = true)` | `int`, `int`, `bool` | `bool` | `O(1)` |
| `isValidDepartment(int departmentID) const` | `int` | `bool` | `O(1)` |
| `BFS(int startDeptID, int targetDeptID, int* outParent, int parentCapacity) const` | start, target, parent buffer, cap | `bool` | `O(V^2)` |
| `reconstructPath(int startDeptID, int targetDeptID, const int* parentArray, int* outPath, int maxPathLength) const` | start, target, parents, path buffer, max | `int` | `O(V)` |
| `displayGraph() const` | — | `void` | `O(V^2)` |
| `getDepartment(int departmentID, Department& outDept) const` | `int`, `Department&` | `bool` | `O(1)` |
| `hasEdge(int fromDeptID, int toDeptID) const` | `int`, `int` | `bool` | `O(1)` |
| `collectDepartments(Department* outDepartments, int maxCount) const` | buffer, max | `int` | `O(V)` |
| `departmentCount() const` | — | `int` | `O(1)` |
| `clear()` | — | `void` | `O(V^2)` |

---

## 2. Managers, Controllers, Persistence, and GUI Modules

- **`PatientManager`** ([PatientManager.hpp](../include/managers/PatientManager.hpp), Member A): Wraps `AVLTree` (`addPatient`, `findPatient`, `updatePatient`, `removePatient`, `patientExists`, `listPatients`, `getPatientCount`, `getTreeHeight`). `contact` is optional.
- **`DoctorManager`** ([DoctorManager.hpp](../include/managers/DoctorManager.hpp), Member B): Wraps `HashTable` (`addDoctor`, `findDoctor`, `updateDoctor`, `removeDoctor`, `doctorExists`, `listDoctors`, `getBucketEntries`, `getBucketCount`, `getNonEmptyBucketCount`, `getLoadFactor`).
- **`AppointmentManager`** ([AppointmentManager.hpp](../include/managers/AppointmentManager.hpp), Member B): Wraps `CircularQueue<Appointment>` (`enqueueAppointment`, `enqueueLoadedAppointment`, `callNextAppointment`, `peekNextAppointment`, `cancelAppointment`, `listQueuedAppointments`).
- **`EmergencyManager`** ([EmergencyManager.hpp](../include/managers/EmergencyManager.hpp), Member B): Wraps `MaxHeap` (`addSimulationCase` with `destinationDeptID`, `addLoadedCase`, `peekHighestPriorityCase`, `dispatchNextCase`, `listPriorityOrderedCases`, `defaultPriorityForCategory`, `getScoreExplanation`).
- **`FileManager`** ([FileManager.hpp](../include/persistence/FileManager.hpp)): Split contracts for **Member A** (`loadPatients`/`savePatients`, `loadDoctors`/`saveDoctors`), **Member B** (`loadAppointments`/`saveAppointments`, `loadEmergencies`/`saveEmergencies`), and **Shared** (`loadDepartments`/`saveDepartments`, `loadDepartmentEdges`/`saveDepartmentEdges`, `loadAll`/`saveAll`), with `PersistenceDiagnostic` (`filename`, `rowNumber`, `reason`).
- **`ScreenManager`** ([ScreenManager.hpp](../include/controllers/ScreenManager.hpp), Shared) & **`AppController`** ([AppController.hpp](../include/controllers/AppController.hpp), Shared): Coordinates workflows, `seedDefaultDepartments()`, `resetDemoData()`, and `findDepartmentRoute()`.
- **`IScreen`** ([IScreen.hpp](../include/gui/IScreen.hpp)) supplies lifecycle, drawing and input hooks for the nine screens listed in [GUI_ARCHITECTURE.md](GUI_ARCHITECTURE.md). `Application` coordinates navigation, data actions and shared drawing.

The waiting queue's enqueue, dequeue and peek are O(1) operations. Appointment check-in additionally verifies the patient and scans for a duplicate ID, and cancellation scans and rebuilds the waiting queue. Saving also writes the current records, including appointment history, so end-to-end GUI actions have different costs from the underlying DSA operations.
