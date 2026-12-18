#include "dsa/HashTable.hpp"

#include <iostream>

namespace medicore
{

HashTable::HashTable(int bucketCount)
{
    if (bucketCount < 1) bucketCount = 1;
    if (bucketCount > MAX_BUCKET_COUNT) bucketCount = MAX_BUCKET_COUNT;
    bucketCount_ = bucketCount;
    buckets_ = new BucketNode*[bucketCount_]{};
}

HashTable::~HashTable()
{
    clear();
    delete[] buckets_;
}

bool HashTable::insert(const DoctorRecord& record)
{
    const int index = hashFunction(record.doctorID);
    if (index < 0) return false;
    BucketNode** link = &buckets_[index];
    while (*link)
    {
        if ((*link)->data.doctorID == record.doctorID) return false;
        link = &(*link)->next;
    }
    *link = new BucketNode{record, nullptr};
    ++count_;
    return true;
}

HashTable::BucketNode* HashTable::findNode(int doctorID) const
{
    const int index = hashFunction(doctorID);
    if (index < 0) return nullptr;
    for (BucketNode* node = buckets_[index]; node; node = node->next)
    {
        if (node->data.doctorID == doctorID) return node;
    }
    return nullptr;
}

bool HashTable::search(int doctorID, DoctorRecord& out) const
{
    const BucketNode* node = findNode(doctorID);
    if (!node) return false;
    out = node->data;
    return true;
}

bool HashTable::update(const DoctorRecord& record)
{
    BucketNode* node = findNode(record.doctorID);
    if (!node) return false;
    node->data = record;
    return true;
}

bool HashTable::remove(int doctorID)
{
    const int index = hashFunction(doctorID);
    if (index < 0) return false;
    BucketNode** link = &buckets_[index];
    while (*link && (*link)->data.doctorID != doctorID) link = &(*link)->next;
    if (!*link) return false;
    BucketNode* removed = *link;
    *link = removed->next;
    delete removed;
    --count_;
    return true;
}

void HashTable::displayBucket(int index) const
{
    if (index < 0 || index >= bucketCount_) return;
    std::cout << "Bucket " << index << ":";
    for (const BucketNode* node = buckets_[index]; node; node = node->next)
        std::cout << ' ' << node->data.doctorID;
    std::cout << '\n';
}

void HashTable::displayStatistics() const
{
    std::cout << size() << " doctor(s), " << bucketCount() << " buckets, "
              << nonEmptyBucketCount() << " non-empty, load factor " << loadFactor() << '\n';
}

int HashTable::getBucketEntries(int index, DoctorRecord* out, int capacity) const
{
    if (!out || index < 0 || index >= bucketCount_) return 0;
    int count = 0;
    for (const BucketNode* node = buckets_[index]; node && count < capacity; node = node->next)
        out[count++] = node->data;
    return count;
}

int HashTable::collectAll(DoctorRecord* out, int capacity) const
{
    if (!out) return 0;
    int count = 0;
    for (int i = 0; i < bucketCount_ && count < capacity; ++i)
        count += getBucketEntries(i, out + count, capacity - count);
    return count;
}

int HashTable::hashFunction(int id) const { return id < 0 ? -1 : id % bucketCount_; }
int HashTable::size() const { return count_; }
int HashTable::bucketCount() const { return bucketCount_; }

int HashTable::nonEmptyBucketCount() const
{
    int count = 0;
    for (int i = 0; i < bucketCount_; ++i)
        if (buckets_[i]) ++count;
    return count;
}

double HashTable::loadFactor() const { return static_cast<double>(count_) / bucketCount_; }
bool HashTable::isEmpty() const { return count_ == 0; }

void HashTable::clear()
{
    for (int i = 0; i < bucketCount_; ++i)
    {
        while (buckets_[i])
        {
            BucketNode* removed = buckets_[i];
            buckets_[i] = removed->next;
            delete removed;
        }
    }
    count_ = 0;
}

} // namespace medicore
