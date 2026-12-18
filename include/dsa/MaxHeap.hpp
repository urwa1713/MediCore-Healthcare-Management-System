#pragma once

#include "models/EmergencyCase.hpp"

namespace medicore
{

/**
 * @brief Manually implemented array-based Binary Max-Heap storing EmergencyCase items.
 *
 * Priority & Deterministic Tie-Breaking:
 * - Case A has strictly higher priority than Case B iff:
 *   1. A.priorityScore > B.priorityScore, OR
 *   2. A.priorityScore == B.priorityScore AND A.intakeSequence < B.intakeSequence
 *      (earlier arrival wins ties deterministically).
 * - Supports testing arbitrary integer `priorityScore` values in [1, 100] directly at the
 *   DSA layer (e.g., scores 20, 50, 30 in unit tests).
 *
 * Memory Ownership:
 * - Owns heap-allocated array `heap_` (`new EmergencyCase[capacity_]`).
 * - Released deterministically in `~MaxHeap()` via `delete[] heap_`.
 * - Copy/move operations are disabled.
 *
 * Error Handling:
 * - Non-throwing `bool` return convention:
 *   - `insert()` returns `false` if heap is full or case has invalid ID/score outside [1, 100].
 *   - `peekMax()` and `extractMax()` return `false` if heap is empty.
 *
 * Capacity Limitations:
 * - Fixed capacity set at construction (`DEFAULT_CAPACITY = 128`, bounded by `MAX_CAPACITY = 4096`).
 *
 * Expected Time Complexity:
 * - insert (siftUp): O(log N)
 * - extractMax (siftDown): O(log N)
 * - buildHeap: O(N)
 * - peekMax, isEmpty, isFull, size, capacity, clear: O(1)
 * - snapshot (raw heap array order): O(N)
 * - displayPriorityOrder / collectPriorityOrdered (non-destructive copy + extract): O(N log N)
 */
class MaxHeap
{
public:
    static constexpr int DEFAULT_CAPACITY = 128;
    static constexpr int MAX_CAPACITY = 4096;

    /**
     * @brief Constructs a fixed-capacity MaxHeap.
     * @param capacity Maximum number of active emergency cases [1, MAX_CAPACITY].
     */
    explicit MaxHeap(int capacity = DEFAULT_CAPACITY);

    /**
     * @brief Releases the owned heap array.
     */
    ~MaxHeap();

    MaxHeap(const MaxHeap&) = delete;
    MaxHeap& operator=(const MaxHeap&) = delete;
    MaxHeap(MaxHeap&&) = delete;
    MaxHeap& operator=(MaxHeap&&) = delete;

    /**
     * @brief Inserts a simulated emergency case and restores heap property via siftUp in O(log N).
     * @param item EmergencyCase with priorityScore in [1, 100].
     * @return true if inserted; false if heap is full or item is invalid.
     */
    bool insert(const EmergencyCase& item);

    /**
     * @brief Inspects the highest-priority emergency case without removing it in O(1) time.
     * @param outCase Receives the root EmergencyCase when non-empty.
     * @return true if heap is non-empty; false if empty.
     */
    bool peekMax(EmergencyCase& outCase) const;

    /**
     * @brief Removes and outputs the highest-priority case and restores heap order via siftDown in O(log N).
     * @param outCase Receives the extracted root EmergencyCase when successful.
     * @return true if extracted; false if heap is empty.
     */
    bool extractMax(EmergencyCase& outCase);

    /**
     * @brief Builds a valid max-heap in O(N) time from an array of loaded pending cases.
     * @param items Source array of EmergencyCase records.
     * @param count Number of elements in items [0, capacity_].
     * @return true if built; false if count invalid or exceeds capacity_.
     */
    bool buildHeap(const EmergencyCase* items, int count);

    /**
     * @brief Restores max-heap invariant upward from `index` in O(log N) time.
     * @param index Zero-based heap array index.
     */
    void siftUp(int index);

    /**
     * @brief Restores max-heap invariant downward from `index` in O(log N) time.
     * @param index Zero-based heap array index.
     */
    void siftDown(int index);

    /**
     * @brief Returns the number of queued cases in O(1) time.
     */
    int size() const;

    /**
     * @brief Returns the maximum heap capacity in O(1) time.
     */
    int capacity() const;

    /**
     * @brief Checks whether the heap is empty in O(1) time.
     */
    bool isEmpty() const;

    /**
     * @brief Checks whether the heap has reached capacity in O(1) time.
     */
    bool isFull() const;

    /**
     * @brief Resets size to 0 in O(1) time.
     */
    void clear();

    /**
     * @brief Prints all cases in descending priority order using a temporary copy in O(N log N)
     *        without mutating the live heap.
     */
    void displayPriorityOrder() const;

    /**
     * @brief Copies active cases into `outArray` in descending priority order (respecting tie-breaker)
     *        using a non-destructive temporary heap copy in O(N log N) time.
     * @param outArray Destination buffer allocated by the caller.
     * @param maxCount Maximum entries that fit in outArray.
     * @return Number of elements written in priority order.
     */
    int collectPriorityOrdered(EmergencyCase* outArray, int maxCount) const;

    /**
     * @brief Copies raw internal heap array entries (non-destructively) in O(N) time.
     * @param outArray Destination buffer allocated by the caller.
     * @param maxCount Maximum entries that fit in outArray.
     * @return Number of elements copied.
     */
    int snapshot(EmergencyCase* outArray, int maxCount) const;
    int lastSwapCount() const;

private:
    EmergencyCase* heap_ = nullptr; ///< Owned contiguous heap array
    int capacity_ = 0;              ///< Maximum number of elements
    int size_ = 0;                  ///< Current number of active elements
    int lastSwaps_ = 0;

    /**
     * @brief Deterministic comparator implementing (priorityScore desc, intakeSequence asc).
     */
    static bool hasHigherPriority(const EmergencyCase& a, const EmergencyCase& b);
};

} // namespace medicore
