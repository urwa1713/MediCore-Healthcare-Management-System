#include "dsa/MaxHeap.hpp"

#include <iostream>
#include <utility>

namespace medicore
{
namespace
{
bool validCase(const EmergencyCase& item)
{
    return item.caseID > 0 && item.priorityScore >= 1 && item.priorityScore <= 100;
}
}

MaxHeap::MaxHeap(int capacity)
{
    if (capacity < 1) capacity = 1;
    if (capacity > MAX_CAPACITY) capacity = MAX_CAPACITY;
    capacity_ = capacity;
    heap_ = new EmergencyCase[capacity_];
}

MaxHeap::~MaxHeap() { delete[] heap_; }

bool MaxHeap::hasHigherPriority(const EmergencyCase& a, const EmergencyCase& b)
{
    if (a.priorityScore != b.priorityScore) return a.priorityScore > b.priorityScore;
    return a.intakeSequence < b.intakeSequence;
}

bool MaxHeap::insert(const EmergencyCase& item)
{
    lastSwaps_ = 0;
    if (isFull() || !validCase(item)) return false;
    const int index = size_++;
    heap_[index] = item;
    siftUp(index);
    return true;
}

bool MaxHeap::peekMax(EmergencyCase& out) const
{
    if (isEmpty()) return false;
    out = heap_[0];
    return true;
}

bool MaxHeap::extractMax(EmergencyCase& out)
{
    lastSwaps_ = 0;
    if (!peekMax(out)) return false;
    heap_[0] = heap_[--size_];
    siftDown(0);
    return true;
}

bool MaxHeap::buildHeap(const EmergencyCase* items, int count)
{
    lastSwaps_ = 0;
    if (count < 0 || count > capacity_ || (!items && count > 0)) return false;
    for (int i = 0; i < count; ++i)
        if (!validCase(items[i])) return false;
    for (int i = 0; i < count; ++i) heap_[i] = items[i];
    size_ = count;
    for (int i = size_ / 2; i > 0; --i) siftDown(i - 1);
    return true;
}

void MaxHeap::siftUp(int index)
{
    if (index < 0 || index >= size_) return;
    while (index > 0)
    {
        const int parent = (index - 1) / 2;
        if (!hasHigherPriority(heap_[index], heap_[parent])) break;
        std::swap(heap_[index], heap_[parent]);
        ++lastSwaps_;
        index = parent;
    }
}

void MaxHeap::siftDown(int index)
{
    if (index < 0 || index >= size_) return;
    while (2 * index + 1 < size_)
    {
        int child = 2 * index + 1;
        const int right = child + 1;
        if (right < size_ && hasHigherPriority(heap_[right], heap_[child])) child = right;
        if (!hasHigherPriority(heap_[child], heap_[index])) break;
        std::swap(heap_[child], heap_[index]);
        ++lastSwaps_;
        index = child;
    }
}

int MaxHeap::size() const { return size_; }
int MaxHeap::capacity() const { return capacity_; }
bool MaxHeap::isEmpty() const { return size_ == 0; }
bool MaxHeap::isFull() const { return size_ == capacity_; }
void MaxHeap::clear() { size_ = lastSwaps_ = 0; }
int MaxHeap::lastSwapCount() const { return lastSwaps_; }

void MaxHeap::displayPriorityOrder() const
{
    if (isEmpty()) return;
    MaxHeap copy(size_);
    copy.buildHeap(heap_, size_);
    EmergencyCase item;
    while (copy.extractMax(item))
        std::cout << "E-" << item.caseID << " " << item.priorityScore << '\n';
}

int MaxHeap::collectPriorityOrdered(EmergencyCase* out, int capacity) const
{
    if (!out || capacity <= 0 || isEmpty()) return 0;
    MaxHeap copy(size_);
    copy.buildHeap(heap_, size_);
    int count = 0;
    while (count < capacity && copy.extractMax(out[count])) ++count;
    return count;
}

int MaxHeap::snapshot(EmergencyCase* out, int capacity) const
{
    if (!out) return 0;
    int count = 0;
    while (count < size_ && count < capacity)
    {
        out[count] = heap_[count];
        ++count;
    }
    return count;
}

} // namespace medicore
