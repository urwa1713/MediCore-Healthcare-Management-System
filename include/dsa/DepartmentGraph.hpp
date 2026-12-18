#pragma once

#include "models/Department.hpp"

namespace medicore
{

/**
 * @brief Manually implemented Graph using an Adjacency Matrix and custom BFS routing
 *        over hospital departments.
 *
 * BFS Implementation Rule:
 * - Breadth-First Search (`BFS()`) MUST use a custom array-based queue (manual `int` ring/linear
 *   queue or `CircularQueue<int>`) along with manual `visited[MAX_DEPARTMENTS]` and `parent` arrays,
 *   all reset on every BFS invocation.
 * - Built-in `std::queue` and `std::vector` are strictly prohibited.
 * - Boundary rule: when `startDeptID == targetDeptID` and `isValidDepartment(startDeptID)` is true,
 *   `BFS()` returns `true` (`outParent[startDeptID] = -1`) and `reconstructPath()` yields a
 *   1-department route `[startDeptID]` of length 1.
 *
 * Memory Ownership:
 * - Uses fixed-size internal arrays bounded by `MAX_DEPARTMENTS` (no heap leaks).
 * - Copy/move operations are disabled for consistency across DSA classes.
 *
 * Error Handling:
 * - `isValidDepartment(id)` verifies `0 <= id < MAX_DEPARTMENTS` and active registration.
 * - `addEdge(u, v)` returns `false` if either vertex is invalid or `u == v`.
 * - `BFS()` returns `false` if start/target is invalid or unreachable.
 *
 * Capacity Limitations:
 * - Supports up to `MAX_DEPARTMENTS = 32` departments (0-based vertex IDs `0..31`).
 *
 * Expected Time Complexity:
 * - addDepartment: O(V) to enforce unique department names.
 * - addEdge, removeEdge, isValidDepartment, getDepartment: O(1)
 * - BFS (adjacency matrix): O(V^2) where V = MAX_DEPARTMENTS
 * - reconstructPath: O(V)
 * - displayGraph, clear: O(V^2)
 */
class DepartmentGraph
{
public:
    static constexpr int MAX_DEPARTMENTS = 32;
    struct VisitTrace
    {
        int order[MAX_DEPARTMENTS] = {};
        int count = 0;
    };

    DepartmentGraph();
    ~DepartmentGraph();

    DepartmentGraph(const DepartmentGraph&) = delete;
    DepartmentGraph& operator=(const DepartmentGraph&) = delete;
    DepartmentGraph(DepartmentGraph&&) = delete;
    DepartmentGraph& operator=(DepartmentGraph&&) = delete;

    /**
     * @brief Registers a department vertex, checking existing names in O(V).
     * @param dept Department with `0 <= departmentID < MAX_DEPARTMENTS` and unique non-empty name.
     * @return true if added; false if ID out of range, duplicate ID, or duplicate/empty name.
     */
    bool addDepartment(const Department& dept);

    /**
     * @brief Adds an unweighted corridor/routing edge between two active departments in O(1) time.
     * @param fromDeptID Source department ID.
     * @param toDeptID Destination department ID.
     * @param bidirectional If true, adds both (from->to) and (to->from) edges.
     * @return true if edge was added; false if either ID is invalid or self-loop (from == to).
     */
    bool addEdge(int fromDeptID, int toDeptID, bool bidirectional = true);

    /**
     * @brief Removes an edge between two departments in O(1) time.
     * @param fromDeptID Source department ID.
     * @param toDeptID Destination department ID.
     * @param bidirectional If true, removes both (from->to) and (to->from) edges.
     * @return true if both IDs are valid; false otherwise.
     */
    bool removeEdge(int fromDeptID, int toDeptID, bool bidirectional = true);

    /**
     * @brief Checks whether `departmentID` is in range and registered as an active department in O(1).
     * @param departmentID Department vertex ID to validate.
     * @return true if valid and active.
     */
    bool isValidDepartment(int departmentID) const;

    /**
     * @brief Performs Breadth-First Search from `startDeptID` toward `targetDeptID` using a manual
     *        array-based queue in O(V^2) time, populating `outParent` for path reconstruction.
     *        If `startDeptID == targetDeptID` and valid, returns true immediately.
     * @param startDeptID Valid starting department ID.
     * @param targetDeptID Valid destination department ID.
     * @param outParent Caller-allocated array of length >= MAX_DEPARTMENTS receiving parent vertex IDs
     *                  (-1 for start/unvisited vertices).
     * @param parentCapacity Size of `outParent` array (must be >= MAX_DEPARTMENTS).
     * @return true if `targetDeptID` is reachable from `startDeptID`; false otherwise.
     */
    bool BFS(int startDeptID, int targetDeptID, int* outParent, int parentCapacity, VisitTrace* trace = nullptr) const;

    /**
     * @brief Reconstructs the shortest hop path from `startDeptID` to `targetDeptID` in O(V) time
     *        using the parent array produced by `BFS()`.
     *        When `startDeptID == targetDeptID`, writes 1 element (`outPath[0] = startDeptID`).
     * @param startDeptID Starting department ID.
     * @param targetDeptID Destination department ID.
     * @param parentArray Parent array populated by `BFS()`.
     * @param outPath Caller-allocated array receiving ordered department IDs [start ... target].
     * @param maxPathLength Capacity of `outPath`.
     * @return Number of vertices in the reconstructed path (0 if unreachable or buffer too small).
     */
    int reconstructPath(
        int startDeptID,
        int targetDeptID,
        const int* parentArray,
        int* outPath,
        int maxPathLength
    ) const;

    int findShortestPath(int startDeptID, int targetDeptID, int* outPath, int maxPathLength) const;

    /**
     * @brief Prints the registered departments and adjacency matrix/connections for inspection.
     */
    void displayGraph() const;

    /**
     * @brief Retrieves department metadata by ID in O(1) time.
     * @param departmentID Department ID to look up.
     * @param outDept Receives a copy of the Department when valid.
     * @return true if active and found; false otherwise.
     */
    bool getDepartment(int departmentID, Department& outDept) const;

    /**
     * @brief Checks whether a direct edge exists between two departments in O(1) time.
     */
    bool hasEdge(int fromDeptID, int toDeptID) const;

    /**
     * @brief Copies all active departments into a caller-allocated array in O(V) time.
     * @param outDepartments Destination buffer allocated by caller.
     * @param maxCount Capacity of outDepartments.
     * @return Number of active departments copied.
     */
    int collectDepartments(Department* outDepartments, int maxCount) const;

    /**
     * @brief Returns the number of active registered departments in O(1) time.
     */
    int departmentCount() const;
    void seedDefaultDepartments();
    int seedDefaultEdges();

    /**
     * @brief Clears all departments and adjacency edges in O(V^2) time.
     */
    void clear();

private:
    Department departments_[MAX_DEPARTMENTS];               ///< Vertex metadata indexed by departmentID
    bool active_[MAX_DEPARTMENTS] = {};                     ///< Active vertex flags
    bool adjMatrix_[MAX_DEPARTMENTS][MAX_DEPARTMENTS] = {}; ///< Adjacency matrix
    int departmentCount_ = 0;                               ///< Count of active vertices
};

} // namespace medicore
