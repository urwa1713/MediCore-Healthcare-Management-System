#pragma once

#include <iostream>

namespace medicore
{

/**
 * @brief Manually implemented fixed-capacity FIFO circular queue using a contiguous array.
 *
 * @tparam T Element type stored in the queue (e.g., Appointment or int).
 *
 * Non-Destructive Display & Queue Order Preservation:
 * - `display()` and `snapshot()` iterate `i = 0 .. count_ - 1` using index
 *   `(frontIndex_ + i) % capacity_` without modifying `frontIndex_`, `rearIndex_`, or `count_`.
 * - This guarantees waiting appointments can be inspected in GUI tables or console output
 *   while leaving FIFO queue order intact.
 *
 * Memory Ownership:
 * - Owns a heap-allocated array `buffer_` of `capacity_` elements (`new T[capacity_]`).
 * - Released deterministically in `~CircularQueue()` via `delete[] buffer_`.
 * - Copy construction and copy assignment are disabled to prevent accidental shallow copies.
 *
 * Error Handling:
 * - Non-throwing API: mutating/query operations return `bool` (`false` on full/empty/invalid state).
 * - Output parameters (`outItem`) are left unmodified when an operation returns `false`.
 *
 * Capacity Limitations:
 * - Fixed capacity set at construction (`DEFAULT_CAPACITY = 64`, bounded by `MAX_CAPACITY = 4096`).
 * - Does not dynamically resize; `enqueue()` fails cleanly with `false` when `isFull()`.
 *
 * Expected Time Complexity:
 * - enqueue, dequeue, peek, isEmpty, isFull, size, capacity, clear: O(1)
 * - display, snapshot: O(N)
 */
template <typename T>
class CircularQueue
{
public:
    static constexpr int DEFAULT_CAPACITY = 64;
    static constexpr int MAX_CAPACITY = 4096;

    /**
     * @brief Constructs a circular queue with the given fixed capacity.
     * @param capacity Maximum number of elements [1, MAX_CAPACITY].
     */
    explicit CircularQueue(int capacity = DEFAULT_CAPACITY);

    /**
     * @brief Releases the owned array buffer.
     */
    ~CircularQueue();

    CircularQueue(const CircularQueue&) = delete;
    CircularQueue& operator=(const CircularQueue&) = delete;
    CircularQueue(CircularQueue&&) = delete;
    CircularQueue& operator=(CircularQueue&&) = delete;

    /**
     * @brief Appends an element to the rear of the queue in O(1) time.
     * @param item Element to copy into the rear slot.
     * @return true if enqueued; false if the queue is full or uninitialized.
     */
    bool enqueue(const T& item);

    /**
     * @brief Removes and outputs the front element in O(1) time.
     * @param outItem Receives the removed front element when successful.
     * @return true if dequeued; false if the queue is empty.
     */
    bool dequeue(T& outItem);

    /**
     * @brief Reads the front element without removing it in O(1) time.
     * @param outItem Receives a copy of the front element when successful.
     * @return true if non-empty; false if the queue is empty.
     */
    bool peek(T& outItem) const;

    /**
     * @brief Checks whether the queue holds zero elements in O(1) time.
     * @return true if count_ == 0.
     */
    bool isEmpty() const;

    /**
     * @brief Checks whether the queue has reached capacity in O(1) time.
     * @return true if count_ == capacity_.
     */
    bool isFull() const;

    /**
     * @brief Returns the current number of stored elements in O(1) time.
     * @return Current element count [0, capacity_].
     */
    int size() const;

    /**
     * @brief Returns the maximum capacity of the queue in O(1) time.
     * @return Fixed capacity configured at construction.
     */
    int capacity() const;

    /**
     * @brief Resets front, rear, and count to empty state in O(1) time.
     */
    void clear();

    /**
     * @brief Prints all active elements in FIFO order without mutating queue state in O(N) time.
     */
    void display() const;

    /**
     * @brief Copies active elements in FIFO order into a caller-provided array in O(N) time
     *        without modifying queue indices or size.
     * @param outArray Destination array allocated by caller.
     * @param maxCount Maximum number of elements that fit in outArray.
     * @return Number of elements written into outArray.
     */
    int snapshot(T* outArray, int maxCount) const;

private:
    T* buffer_ = nullptr;   ///< Owned contiguous storage array
    int capacity_ = 0;      ///< Fixed maximum element count
    int frontIndex_ = 0;    ///< Index of the current front element
    int rearIndex_ = 0;     ///< Index of the next insertion slot
    int count_ = 0;         ///< Current number of elements in the queue
};

template <typename T>
CircularQueue<T>::CircularQueue(int capacity)
{
    if (capacity < 1 || capacity > MAX_CAPACITY)
    {
        return;
    }

    buffer_ = new T[capacity];
    capacity_ = capacity;
    frontIndex_ = 0;
    rearIndex_ = 0;
    count_ = 0;
}

template <typename T>
CircularQueue<T>::~CircularQueue()
{
    delete[] buffer_;
    buffer_ = nullptr;
    capacity_ = 0;
    frontIndex_ = 0;
    rearIndex_ = 0;
    count_ = 0;
}

template <typename T>
bool CircularQueue<T>::enqueue(const T& item)
{
    if (buffer_ == nullptr || capacity_ <= 0 || count_ >= capacity_)
    {
        return false;
    }

    buffer_[rearIndex_] = item;
    rearIndex_ = (rearIndex_ + 1) % capacity_;
    ++count_;
    return true;
}

template <typename T>
bool CircularQueue<T>::dequeue(T& outItem)
{
    if (buffer_ == nullptr || capacity_ <= 0 || count_ <= 0)
    {
        return false;
    }

    outItem = buffer_[frontIndex_];
    buffer_[frontIndex_] = T{};
    frontIndex_ = (frontIndex_ + 1) % capacity_;
    --count_;

    // Reset indices cleanly when the queue becomes empty
    if (count_ == 0)
    {
        frontIndex_ = 0;
        rearIndex_ = 0;
    }
    return true;
}

template <typename T>
bool CircularQueue<T>::peek(T& outItem) const
{
    if (buffer_ == nullptr || capacity_ <= 0 || count_ <= 0)
    {
        return false;
    }

    outItem = buffer_[frontIndex_];
    return true;
}

template <typename T>
bool CircularQueue<T>::isEmpty() const
{
    return count_ == 0;
}

template <typename T>
bool CircularQueue<T>::isFull() const
{
    return capacity_ <= 0 || count_ == capacity_;
}

template <typename T>
int CircularQueue<T>::size() const
{
    return count_;
}

template <typename T>
int CircularQueue<T>::capacity() const
{
    return capacity_;
}

template <typename T>
void CircularQueue<T>::clear()
{
    if (buffer_ != nullptr && capacity_ > 0)
    {
        for (int i = 0; i < count_; ++i)
        {
            const int idx = (frontIndex_ + i) % capacity_;
            buffer_[idx] = T{};
        }
    }
    frontIndex_ = 0;
    rearIndex_ = 0;
    count_ = 0;
}

template <typename T>
void CircularQueue<T>::display() const
{
    if (count_ <= 0 || buffer_ == nullptr)
    {
        std::cout << "[CircularQueue empty]\n";
        return;
    }

    std::cout << "[CircularQueue size=" << count_ << "/" << capacity_ << ": ";
    for (int i = 0; i < count_; ++i)
    {
        if (i > 0)
        {
            std::cout << ", ";
        }
        const int idx = (frontIndex_ + i) % capacity_;
        std::cout << "#" << (i + 1) << "@slot" << idx;
    }
    std::cout << "]\n";
}

template <typename T>
int CircularQueue<T>::snapshot(T* outArray, int maxCount) const
{
    if (buffer_ == nullptr || outArray == nullptr || maxCount <= 0 || count_ <= 0)
    {
        return 0;
    }

    const int limit = (count_ < maxCount) ? count_ : maxCount;
    for (int i = 0; i < limit; ++i)
    {
        const int idx = (frontIndex_ + i) % capacity_;
        outArray[i] = buffer_[idx];
    }
    return limit;
}

} // namespace medicore
