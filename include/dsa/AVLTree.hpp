#pragma once

#include "models/PatientRecord.hpp"

namespace medicore
{

/**
 * @brief Manually implemented height-balanced Binary Search Tree (AVL Tree)
 *        storing PatientRecord objects keyed by unique positive `patientID`.
 *
 * Balance Invariant & Rotations:
 * - For every node N, balanceFactor(N) = height(N->left) - height(N->right) in {-1, 0, +1}.
 * - Imbalance cases handled after insertion/deletion:
 *   1. LL Case (bf > +1 and key < left->key): Single right rotation (`rotateRight`).
 *   2. RR Case (bf < -1 and key > right->key): Single left rotation (`rotateLeft`).
 *   3. LR Case (bf > +1 and key > left->key): Left rotation on left child, then right rotation (`rotateLeftRight`).
 *   4. RL Case (bf < -1 and key < right->key): Right rotation on right child, then left rotation (`rotateRightLeft`).
 *
 * Memory Ownership:
 * - Owns all dynamically allocated `Node` structs (`new Node` / `delete`).
 * - Destructor performs post-order subtree deletion (`destroySubtree`).
 * - Copy/move operations are disabled to enforce single ownership.
 *
 * Error Handling:
 * - Non-throwing `bool` return convention:
 *   - `insert()` returns `false` if `patientID <= 0` or `patientID` already exists.
 *   - `search()`, `update()`, and `remove()` return `false` if `patientID` is not found or invalid.
 *
 * Capacity Limitations:
 * - Unbounded by fixed array limits; bounded only by available heap memory.
 *
 * Expected Time Complexity:
 * - insert, search, update, remove: O(log N) worst-case (guaranteed by AVL height bound <= 1.44 * log2(N))
 * - inorderTraversal, collectInorder, clear: O(N)
 * - size, height, isEmpty: O(1)
 */
class AVLTree
{
public:
    /**
     * @brief Function pointer type used for visiting PatientRecord nodes in-order.
     */
    using VisitorFn = void (*)(const PatientRecord& record, void* context);

    AVLTree();
    ~AVLTree();

    AVLTree(const AVLTree&) = delete;
    AVLTree& operator=(const AVLTree&) = delete;
    AVLTree(AVLTree&&) = delete;
    AVLTree& operator=(AVLTree&&) = delete;

    /**
     * @brief Inserts a new patient record in O(log N) time and rebalances if needed.
     * @param record PatientRecord with unique positive patientID (>= 1).
     * @return true if inserted; false if duplicate ID or invalid ID (<= 0).
     */
    bool insert(const PatientRecord& record);

    /**
     * @brief Searches for a patient by patientID in O(log N) time.
     * @param patientID Positive patient identifier to locate.
     * @param outRecord Receives a copy of the found record when successful.
     * @return true if found; false otherwise.
     */
    bool search(int patientID, PatientRecord& outRecord) const;

    /**
     * @brief Updates an existing patient's non-key fields in O(log N) time.
     * @param updatedRecord Record whose `patientID` identifies the target node.
     * @return true if found and updated; false if patientID does not exist.
     */
    bool update(const PatientRecord& updatedRecord);

    /**
     * @brief Removes a patient record by patientID in O(log N) time and rebalances.
     * @param patientID Positive patient identifier to remove.
     * @return true if removed; false if patientID was not found.
     */
    bool remove(int patientID);

    /**
     * @brief Traverses all records in ascending patientID order in O(N) time.
     * @param visitor Callback invoked for each record in sorted order.
     * @param context Optional opaque user pointer forwarded to visitor.
     */
    void inorderTraversal(VisitorFn visitor, void* context = nullptr) const;

    /**
     * @brief Copies up to `maxRecords` sorted records into a caller-allocated array in O(N) time.
     * @param outRecords Destination buffer allocated by the caller.
     * @param maxRecords Capacity of outRecords.
     * @return Number of records copied.
     */
    int collectInorder(PatientRecord* outRecords, int maxRecords) const;

    /**
     * @brief Returns the number of patient records currently in the tree in O(1) time.
     */
    int size() const;

    /**
     * @brief Returns the current height of the root node (0 for empty tree) in O(1) time.
     */
    int height() const;

    // Array position 0 is the root. Children of position i are 2*i+1 and 2*i+2.
    void snapshotLevels(int* patientIds, int capacity) const;
    int lastRotationCount() const;

    /**
     * @brief Checks whether the tree contains zero nodes in O(1) time.
     */
    bool isEmpty() const;

    /**
     * @brief Deletes all nodes and resets size to 0 in O(N) time.
     */
    void clear();

private:
    struct Node
    {
        PatientRecord data;
        Node* left = nullptr;
        Node* right = nullptr;
        int height = 1;
    };

    Node* root_ = nullptr; ///< Root of the AVL tree
    int nodeCount_ = 0;    ///< Cached total node count
    int lastRotations_ = 0;

    // Balance & rotation helpers (declarations only for Phase 1)
    int getHeight(const Node* node) const;
    int getBalanceFactor(const Node* node) const;
    Node* rotateRight(Node* y);       ///< Handles LL imbalance
    Node* rotateLeft(Node* x);        ///< Handles RR imbalance
    Node* rotateLeftRight(Node* node); ///< Handles LR imbalance
    Node* rotateRightLeft(Node* node); ///< Handles RL imbalance

    Node* insertNode(Node* node, const PatientRecord& record, bool& inserted);
    Node* removeNode(Node* node, int patientID, bool& removed);
    Node* findMinNode(Node* node) const;
    const Node* searchNode(const Node* node, int patientID) const;
    void inorderHelper(const Node* node, VisitorFn visitor, void* context) const;
    void collectHelper(const Node* node, PatientRecord* outRecords, int maxRecords, int& index) const;
    void destroySubtree(Node* node);
    static void copyLevel(const Node* node, int* ids, int capacity, int index);
};

} // namespace medicore
