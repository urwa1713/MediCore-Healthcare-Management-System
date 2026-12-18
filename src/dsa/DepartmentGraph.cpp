#include "dsa/DepartmentGraph.hpp"

#include <iostream>

namespace medicore
{

DepartmentGraph::DepartmentGraph() = default;
DepartmentGraph::~DepartmentGraph() = default;

bool DepartmentGraph::addDepartment(const Department& dept)
{
    const int id = dept.departmentID;
    if (id < 0 || id >= MAX_DEPARTMENTS || active_[id] ||
        dept.name.find_first_not_of(" \t\r\n") == std::string::npos)
    {
        return false;
    }
    for (int i = 0; i < MAX_DEPARTMENTS; ++i)
    {
        if (active_[i] && departments_[i].name == dept.name) return false;
    }
    departments_[id] = dept;
    active_[id] = true;
    ++departmentCount_;
    return true;
}

bool DepartmentGraph::addEdge(int from, int to, bool bidirectional)
{
    if (!isValidDepartment(from) || !isValidDepartment(to) || from == to) return false;
    adjMatrix_[from][to] = true;
    if (bidirectional) adjMatrix_[to][from] = true;
    return true;
}

bool DepartmentGraph::removeEdge(int from, int to, bool bidirectional)
{
    if (!isValidDepartment(from) || !isValidDepartment(to)) return false;
    adjMatrix_[from][to] = false;
    if (bidirectional) adjMatrix_[to][from] = false;
    return true;
}

bool DepartmentGraph::isValidDepartment(int id) const
{
    return id >= 0 && id < MAX_DEPARTMENTS && active_[id];
}

bool DepartmentGraph::BFS(int start, int target, int* parent, int parentCapacity, VisitTrace* trace) const
{
    if (trace) trace->count = 0;
    if (!parent || parentCapacity < MAX_DEPARTMENTS) return false;
    for (int i = 0; i < MAX_DEPARTMENTS; ++i) parent[i] = -1;
    if (!isValidDepartment(start) || !isValidDepartment(target)) return false;

    bool visited[MAX_DEPARTMENTS] = {};
    int queue[MAX_DEPARTMENTS];
    int front = 0;
    int rear = 0;
    queue[rear++] = start;
    visited[start] = true;

    while (front < rear)
    {
        const int current = queue[front++];
        if (trace) trace->order[trace->count++] = current;
        if (current == target) return true;
        for (int next = 0; next < MAX_DEPARTMENTS; ++next)
        {
            if (adjMatrix_[current][next] && !visited[next])
            {
                visited[next] = true;
                parent[next] = current;
                queue[rear++] = next;
            }
        }
    }
    return false;
}

int DepartmentGraph::reconstructPath(int start, int target, const int* parent,
                                     int* path, int capacity) const
{
    if (!isValidDepartment(start) || !isValidDepartment(target) ||
        !path || capacity <= 0 || (!parent && start != target))
    {
        return 0;
    }
    int reverse[MAX_DEPARTMENTS];
    int length = 0;
    int current = target;
    while (length < MAX_DEPARTMENTS && isValidDepartment(current))
    {
        reverse[length++] = current;
        if (current == start)
        {
            if (length > capacity) return 0;
            for (int i = 0; i < length; ++i) path[i] = reverse[length - 1 - i];
            return length;
        }
        const int previous = parent[current];
        if (!hasEdge(previous, current)) return 0;
        current = previous;
    }
    return 0;
}

int DepartmentGraph::findShortestPath(int start, int target, int* path, int capacity) const
{
    int parent[MAX_DEPARTMENTS];
    if (!BFS(start, target, parent, MAX_DEPARTMENTS)) return 0;
    return reconstructPath(start, target, parent, path, capacity);
}

void DepartmentGraph::displayGraph() const
{
    for (int from = 0; from < MAX_DEPARTMENTS; ++from)
    {
        if (!active_[from]) continue;
        std::cout << from << " " << departments_[from].name << ":";
        for (int to = 0; to < MAX_DEPARTMENTS; ++to)
        {
            if (adjMatrix_[from][to]) std::cout << ' ' << to;
        }
        std::cout << '\n';
    }
}

bool DepartmentGraph::getDepartment(int id, Department& out) const
{
    if (!isValidDepartment(id)) return false;
    out = departments_[id];
    return true;
}

bool DepartmentGraph::hasEdge(int from, int to) const
{
    return isValidDepartment(from) && isValidDepartment(to) && adjMatrix_[from][to];
}

int DepartmentGraph::collectDepartments(Department* out, int capacity) const
{
    if (!out) return 0;
    int count = 0;
    for (int id = 0; id < MAX_DEPARTMENTS && count < capacity; ++id)
    {
        if (active_[id]) out[count++] = departments_[id];
    }
    return count;
}

int DepartmentGraph::departmentCount() const { return departmentCount_; }

void DepartmentGraph::seedDefaultDepartments()
{
    clear();
    const char* names[] = {"Emergency", "Reception", "General Medicine", "Cardiology",
                           "Neurology", "Radiology", "Laboratory"};
    int id = 0;
    for (const char* name : names) addDepartment({id++, name});
}

int DepartmentGraph::seedDefaultEdges()
{
    for (auto& row : adjMatrix_)
        for (bool& connected : row) connected = false;
    // Each pair is one two-way connection, regardless of the number of corridor turns.
    const int defaults[][2] = {{0, 1}, {0, 2}, {1, 2}, {1, 3}, {1, 6},
                               {2, 4}, {2, 5}, {3, 5}, {3, 6}, {4, 5}};
    int count = 0;
    for (const auto& edge : defaults)
        if (addEdge(edge[0], edge[1])) ++count;
    return count;
}

void DepartmentGraph::clear()
{
    for (int id = 0; id < MAX_DEPARTMENTS; ++id)
    {
        active_[id] = false;
        departments_[id] = Department{};
        for (bool& connected : adjMatrix_[id]) connected = false;
    }
    departmentCount_ = 0;
}

} // namespace medicore
