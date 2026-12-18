#include "dsa/AVLTree.hpp"

namespace medicore
{

namespace
{

int maxInt(int a, int b)
{
    return (a > b) ? a : b;
}

} // namespace

AVLTree::AVLTree() = default;

AVLTree::~AVLTree()
{
    clear();
}

int AVLTree::getHeight(const Node* node) const
{
    return (node != nullptr) ? node->height : 0;
}

int AVLTree::getBalanceFactor(const Node* node) const
{
    if (node == nullptr)
    {
        return 0;
    }
    return getHeight(node->left) - getHeight(node->right);
}

AVLTree::Node* AVLTree::rotateRight(Node* y)
{
    ++lastRotations_;
    Node* x = y->left;
    Node* t2 = x->right;

    x->right = y;
    y->left = t2;

    y->height = 1 + maxInt(getHeight(y->left), getHeight(y->right));
    x->height = 1 + maxInt(getHeight(x->left), getHeight(x->right));

    return x;
}

AVLTree::Node* AVLTree::rotateLeft(Node* x)
{
    ++lastRotations_;
    Node* y = x->right;
    Node* t2 = y->left;

    y->left = x;
    x->right = t2;

    x->height = 1 + maxInt(getHeight(x->left), getHeight(x->right));
    y->height = 1 + maxInt(getHeight(y->left), getHeight(y->right));

    return y;
}

AVLTree::Node* AVLTree::rotateLeftRight(Node* node)
{
    node->left = rotateLeft(node->left);
    return rotateRight(node);
}

AVLTree::Node* AVLTree::rotateRightLeft(Node* node)
{
    node->right = rotateRight(node->right);
    return rotateLeft(node);
}

AVLTree::Node* AVLTree::insertNode(Node* node, const PatientRecord& record, bool& inserted)
{
    if (node == nullptr)
    {
        Node* created = new Node();
        created->data = record;
        created->left = nullptr;
        created->right = nullptr;
        created->height = 1;
        inserted = true;
        return created;
    }

    if (record.patientID < node->data.patientID)
    {
        node->left = insertNode(node->left, record, inserted);
    }
    else if (record.patientID > node->data.patientID)
    {
        node->right = insertNode(node->right, record, inserted);
    }
    else
    {
        inserted = false;
        return node;
    }

    if (!inserted)
    {
        return node;
    }

    node->height = 1 + maxInt(getHeight(node->left), getHeight(node->right));
    const int bf = getBalanceFactor(node);

    // LL Case
    if (bf > 1 && record.patientID < node->left->data.patientID)
    {
        return rotateRight(node);
    }

    // RR Case
    if (bf < -1 && record.patientID > node->right->data.patientID)
    {
        return rotateLeft(node);
    }

    // LR Case
    if (bf > 1 && record.patientID > node->left->data.patientID)
    {
        return rotateLeftRight(node);
    }

    // RL Case
    if (bf < -1 && record.patientID < node->right->data.patientID)
    {
        return rotateRightLeft(node);
    }

    return node;
}

AVLTree::Node* AVLTree::findMinNode(Node* node) const
{
    Node* current = node;
    while (current != nullptr && current->left != nullptr)
    {
        current = current->left;
    }
    return current;
}

AVLTree::Node* AVLTree::removeNode(Node* node, int patientID, bool& removed)
{
    if (node == nullptr)
    {
        removed = false;
        return nullptr;
    }

    if (patientID < node->data.patientID)
    {
        node->left = removeNode(node->left, patientID, removed);
    }
    else if (patientID > node->data.patientID)
    {
        node->right = removeNode(node->right, patientID, removed);
    }
    else
    {
        removed = true;
        if (node->left == nullptr || node->right == nullptr)
        {
            Node* child = (node->left != nullptr) ? node->left : node->right;
            delete node;
            return child;
        }

        Node* successor = findMinNode(node->right);
        node->data = successor->data;
        bool dummyRemoved = false;
        node->right = removeNode(node->right, successor->data.patientID, dummyRemoved);
    }

    if (!removed || node == nullptr)
    {
        return node;
    }

    node->height = 1 + maxInt(getHeight(node->left), getHeight(node->right));
    const int bf = getBalanceFactor(node);

    // LL Case
    if (bf > 1 && getBalanceFactor(node->left) >= 0)
    {
        return rotateRight(node);
    }

    // LR Case
    if (bf > 1 && getBalanceFactor(node->left) < 0)
    {
        return rotateLeftRight(node);
    }

    // RR Case
    if (bf < -1 && getBalanceFactor(node->right) <= 0)
    {
        return rotateLeft(node);
    }

    // RL Case
    if (bf < -1 && getBalanceFactor(node->right) > 0)
    {
        return rotateRightLeft(node);
    }

    return node;
}

const AVLTree::Node* AVLTree::searchNode(const Node* node, int patientID) const
{
    const Node* current = node;
    while (current != nullptr)
    {
        if (patientID < current->data.patientID)
        {
            current = current->left;
        }
        else if (patientID > current->data.patientID)
        {
            current = current->right;
        }
        else
        {
            return current;
        }
    }
    return nullptr;
}

void AVLTree::inorderHelper(const Node* node, VisitorFn visitor, void* context) const
{
    if (node == nullptr || visitor == nullptr)
    {
        return;
    }

    inorderHelper(node->left, visitor, context);
    visitor(node->data, context);
    inorderHelper(node->right, visitor, context);
}

void AVLTree::collectHelper(const Node* node, PatientRecord* outRecords, int maxRecords, int& index) const
{
    if (node == nullptr || outRecords == nullptr || index >= maxRecords)
    {
        return;
    }

    collectHelper(node->left, outRecords, maxRecords, index);
    if (index < maxRecords)
    {
        outRecords[index++] = node->data;
    }
    collectHelper(node->right, outRecords, maxRecords, index);
}

void AVLTree::destroySubtree(Node* node)
{
    if (node == nullptr)
    {
        return;
    }
    destroySubtree(node->left);
    destroySubtree(node->right);
    delete node;
}

bool AVLTree::insert(const PatientRecord& record)
{
    lastRotations_ = 0;
    if (record.patientID <= 0)
    {
        return false;
    }

    bool inserted = false;
    root_ = insertNode(root_, record, inserted);
    if (inserted)
    {
        ++nodeCount_;
    }
    return inserted;
}

bool AVLTree::search(int patientID, PatientRecord& outRecord) const
{
    if (patientID <= 0)
    {
        return false;
    }

    const Node* match = searchNode(root_, patientID);
    if (match == nullptr)
    {
        return false;
    }
    outRecord = match->data;
    return true;
}

bool AVLTree::update(const PatientRecord& updatedRecord)
{
    if (updatedRecord.patientID <= 0)
    {
        return false;
    }

    Node* current = root_;
    while (current != nullptr)
    {
        if (updatedRecord.patientID < current->data.patientID)
        {
            current = current->left;
        }
        else if (updatedRecord.patientID > current->data.patientID)
        {
            current = current->right;
        }
        else
        {
            current->data.name = updatedRecord.name;
            current->data.age = updatedRecord.age;
            current->data.contact = updatedRecord.contact;
            current->data.notes = updatedRecord.notes;
            return true;
        }
    }
    return false;
}

bool AVLTree::remove(int patientID)
{
    lastRotations_ = 0;
    if (patientID <= 0)
    {
        return false;
    }

    bool removed = false;
    root_ = removeNode(root_, patientID, removed);
    if (removed)
    {
        --nodeCount_;
    }
    return removed;
}

void AVLTree::inorderTraversal(VisitorFn visitor, void* context) const
{
    if (visitor == nullptr)
    {
        return;
    }
    inorderHelper(root_, visitor, context);
}

int AVLTree::collectInorder(PatientRecord* outRecords, int maxRecords) const
{
    if (outRecords == nullptr || maxRecords <= 0)
    {
        return 0;
    }

    int count = 0;
    collectHelper(root_, outRecords, maxRecords, count);
    return count;
}

int AVLTree::size() const
{
    return nodeCount_;
}

int AVLTree::height() const
{
    return getHeight(root_);
}

bool AVLTree::isEmpty() const
{
    return nodeCount_ == 0;
}

void AVLTree::clear()
{
    destroySubtree(root_);
    root_ = nullptr;
    nodeCount_ = 0;
    lastRotations_ = 0;
}

void AVLTree::snapshotLevels(int* ids, int capacity) const
{
    if (!ids) return;
    for (int i = 0; i < capacity; ++i) ids[i] = 0;
    copyLevel(root_, ids, capacity, 0);
}

void AVLTree::copyLevel(const Node* node, int* ids, int capacity, int index)
{
    if (!node || index >= capacity) return;
    ids[index] = node->data.patientID;
    if (index >= capacity / 2) return;
    copyLevel(node->left, ids, capacity, 2 * index + 1);
    copyLevel(node->right, ids, capacity, 2 * index + 2);
}

int AVLTree::lastRotationCount() const { return lastRotations_; }
} // namespace medicore
