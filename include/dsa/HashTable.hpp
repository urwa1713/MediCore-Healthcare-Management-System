#pragma once

#include "models/DoctorRecord.hpp"

namespace medicore
{

/**
 * @brief Manually implemented Hash Table using Separate Chaining (singly-linked bucket lists)
 *        storing DoctorRecord items keyed by unique non-negative `doctorID` (>= 0).
 *
 * Custom Hash Function (SRS v2.0 Teaching Baseline):
 * - Uses modulo division hashing over configurable `bucketCount_`:
 *   `hashIndex = doctorID % bucketCount_`
 * - Default teaching configuration uses `DEFAULT_BUCKET_COUNT = 10`, which directly
 *   demonstrates collision chaining for doctor IDs 102, 112, and 132 (all map to bucket 2).
 *
 * Memory Ownership:
 * - Owns the bucket pointer array `buckets_` (`new BucketNode*[bucketCount_]`) and every
 *   linked `BucketNode` allocated inside chains (`new BucketNode`).
 * - Destructor (`~HashTable()`) frees all chain nodes and `delete[] buckets_`.
 * - Copy/move operations are disabled.
 *
 * Error Handling:
 * - Non-throwing `bool` return convention:
 *   - `insert()` returns `false` if `doctorID < 0` or `doctorID` already exists.
 *   - `search()`, `update()`, `remove()` return `false` if `doctorID < 0` or not found.
 *   - `displayBucket()` safely ignores out-of-range bucket indices (`< 0` or `>= bucketCount_`).
 *   - Constructor clamps/enforces positive bucket count [1, MAX_BUCKET_COUNT].
 *
 * Capacity Limitations:
 * - Configurable bucket array size (`DEFAULT_BUCKET_COUNT = 10` for teaching demo, up to `MAX_BUCKET_COUNT = 1009`).
 * - Separate chaining supports arbitrary record counts without overflow.
 *
 * Expected Time Complexity:
 * - insert, search, update, remove: O(1 + alpha) average where alpha = N / B;
 *   O(N) worst-case if all keys collide into one bucket.
 * - displayBucket(b): O(chain length of bucket b)
 * - clear, collectAll, displayStatistics: O(B + N)
 */
class HashTable
{
public:
    static constexpr int DEFAULT_BUCKET_COUNT = 10;
    static constexpr int MAX_BUCKET_COUNT = 1009;

    /**
     * @brief Constructs a hash table with `bucketCount` separate-chaining buckets.
     * @param bucketCount Number of buckets [1, MAX_BUCKET_COUNT] (default 10 for collision demo).
     */
    explicit HashTable(int bucketCount = DEFAULT_BUCKET_COUNT);

    /**
     * @brief Frees all chained bucket nodes and the bucket pointer array.
     */
    ~HashTable();

    HashTable(const HashTable&) = delete;
    HashTable& operator=(const HashTable&) = delete;
    HashTable(HashTable&&) = delete;
    HashTable& operator=(HashTable&&) = delete;

    /**
     * @brief Inserts a new DoctorRecord in O(1 + alpha) average time.
     * @param record DoctorRecord with unique non-negative `doctorID` (>= 0).
     * @return true if inserted; false if duplicate ID or doctorID < 0.
     */
    bool insert(const DoctorRecord& record);

    /**
     * @brief Looks up a doctor by non-negative `doctorID` in O(1 + alpha) average time.
     * @param doctorID Doctor identifier (>= 0).
     * @param outRecord Receives a copy of the record when found.
     * @return true if found; false otherwise.
     */
    bool search(int doctorID, DoctorRecord& outRecord) const;

    /**
     * @brief Updates an existing doctor's name, specialty, or departmentID without changing key.
     * @param updatedRecord DoctorRecord whose `doctorID` identifies the target entry.
     * @return true if found and updated; false if not found or invalid ID.
     */
    bool update(const DoctorRecord& updatedRecord);

    /**
     * @brief Removes a doctor entry by `doctorID` (handling head, middle, and tail chain nodes).
     * @param doctorID Doctor identifier (>= 0) to remove.
     * @return true if removed; false if not found.
     */
    bool remove(int doctorID);

    /**
     * @brief Prints the chain contents of a specific bucket for collision demonstration.
     * @param bucketIndex Target bucket index [0, bucketCount_ - 1].
     */
    void displayBucket(int bucketIndex) const;

    /**
     * @brief Prints summary metrics (record count, bucketCount, non-empty buckets, load factor).
     */
    void displayStatistics() const;

    /**
     * @brief Copies entries from a specific bucket into a caller-allocated array.
     * @param bucketIndex Target bucket index [0, bucketCount_ - 1].
     * @param outRecords Destination buffer allocated by caller.
     * @param maxRecords Capacity of outRecords.
     * @return Number of entries copied from the bucket.
     */
    int getBucketEntries(int bucketIndex, DoctorRecord* outRecords, int maxRecords) const;

    /**
     * @brief Copies all stored DoctorRecord items into a caller-allocated array in O(B + N) time.
     * @param outRecords Destination buffer allocated by caller.
     * @param maxRecords Capacity of outRecords.
     * @return Number of entries copied.
     */
    int collectAll(DoctorRecord* outRecords, int maxRecords) const;

    /**
     * @brief Computes `doctorID % bucketCount_` for a non-negative doctorID.
     * @param doctorID Non-negative integer key.
     * @return Bucket index in [0, bucketCount_ - 1], or -1 if doctorID < 0.
     */
    int hashFunction(int doctorID) const;

    /**
     * @brief Returns total number of stored doctors in O(1) time.
     */
    int size() const;

    /**
     * @brief Returns configured number of buckets in O(1) time.
     */
    int bucketCount() const;

    /**
     * @brief Returns the number of buckets containing at least one node in O(B) time.
     */
    int nonEmptyBucketCount() const;

    /**
     * @brief Returns current load factor (size() / bucketCount()) in O(1) time.
     */
    double loadFactor() const;

    /**
     * @brief Checks whether the hash table contains zero records in O(1) time.
     */
    bool isEmpty() const;

    /**
     * @brief Deletes all chained nodes across all buckets in O(B + N) time.
     */
    void clear();

private:
    struct BucketNode
    {
        DoctorRecord data;
        BucketNode* next = nullptr;
    };

    BucketNode* findNode(int doctorID) const;

    BucketNode** buckets_ = nullptr; ///< Owned array of bucket head pointers
    int bucketCount_ = 0;            ///< Number of hash buckets (default 10)
    int count_ = 0;                  ///< Total number of DoctorRecord entries
};

} // namespace medicore
