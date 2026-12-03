#include "BTree.h"

#include <algorithm>

BTree::Node::Node(bool isLeaf)
    : leaf(isLeaf)
{
}

BTree::~BTree()
{
    clear();
}

bool BTree::contains(const Node* node, int key)
{
    while (node != nullptr)
    {
        const auto iterator = std::lower_bound(node->keys.begin(), node->keys.end(), key);
        const int index = static_cast<int>(iterator - node->keys.begin());

        if (iterator != node->keys.end() && *iterator == key)
        {
            return true;
        }
        if (node->leaf)
        {
            return false;
        }
        node = node->children[index];
    }
    return false;
}

void BTree::splitChild(Node* parent, int childIndex)
{
    Node* fullChild = parent->children[childIndex];
    Node* rightChild = new Node(fullChild->leaf);

    const int middleKey = fullChild->keys[minimumDegree_ - 1];
    rightChild->keys.assign(
        fullChild->keys.begin() + minimumDegree_, fullChild->keys.end());
    fullChild->keys.resize(minimumDegree_ - 1);

    if (!fullChild->leaf)
    {
        rightChild->children.assign(
            fullChild->children.begin() + minimumDegree_, fullChild->children.end());
        fullChild->children.resize(minimumDegree_);
    }

    parent->children.insert(parent->children.begin() + childIndex + 1, rightChild);
    parent->keys.insert(parent->keys.begin() + childIndex, middleKey);
}

void BTree::insertNonFull(Node* node, int key)
{
    int index = static_cast<int>(node->keys.size()) - 1;

    if (node->leaf)
    {
        node->keys.insert(
            std::upper_bound(node->keys.begin(), node->keys.end(), key), key);
        return;
    }

    while (index >= 0 && key < node->keys[index])
    {
        --index;
    }
    ++index;

    if (node->children[index]->keys.size() == 2 * minimumDegree_ - 1)
    {
        splitChild(node, index);
        if (key > node->keys[index])
        {
            ++index;
        }
    }

    insertNonFull(node->children[index], key);
}

int BTree::findKeyIndex(const Node* node, int key)
{
    const auto iterator = std::lower_bound(node->keys.begin(), node->keys.end(), key);
    return static_cast<int>(iterator - node->keys.begin());
}

int BTree::predecessor(const Node* node)
{
    const Node* current = node;
    while (!current->leaf)
    {
        current = current->children.back();
    }
    return current->keys.back();
}

int BTree::successor(const Node* node)
{
    const Node* current = node;
    while (!current->leaf)
    {
        current = current->children.front();
    }
    return current->keys.front();
}

void BTree::removeFromNonLeaf(Node* node, int keyIndex)
{
    const int key = node->keys[keyIndex];
    Node* leftChild = node->children[keyIndex];
    Node* rightChild = node->children[keyIndex + 1];

    if (leftChild->keys.size() >= minimumDegree_)
    {
        const int previousKey = predecessor(leftChild);
        node->keys[keyIndex] = previousKey;
        remove(leftChild, previousKey);
    }
    else if (rightChild->keys.size() >= minimumDegree_)
    {
        const int nextKey = successor(rightChild);
        node->keys[keyIndex] = nextKey;
        remove(rightChild, nextKey);
    }
    else
    {
        mergeChildren(node, keyIndex);
        remove(leftChild, key);
    }
}

void BTree::borrowFromPrevious(Node* node, int childIndex)
{
    Node* child = node->children[childIndex];
    Node* sibling = node->children[childIndex - 1];

    child->keys.insert(child->keys.begin(), node->keys[childIndex - 1]);
    if (!child->leaf)
    {
        child->children.insert(child->children.begin(), sibling->children.back());
        sibling->children.pop_back();
    }

    node->keys[childIndex - 1] = sibling->keys.back();
    sibling->keys.pop_back();
}

void BTree::borrowFromNext(Node* node, int childIndex)
{
    Node* child = node->children[childIndex];
    Node* sibling = node->children[childIndex + 1];

    child->keys.push_back(node->keys[childIndex]);
    if (!child->leaf)
    {
        child->children.push_back(sibling->children.front());
        sibling->children.erase(sibling->children.begin());
    }

    node->keys[childIndex] = sibling->keys.front();
    sibling->keys.erase(sibling->keys.begin());
}

void BTree::mergeChildren(Node* node, int childIndex)
{
    Node* leftChild = node->children[childIndex];
    Node* rightChild = node->children[childIndex + 1];

    leftChild->keys.push_back(node->keys[childIndex]);
    leftChild->keys.insert(
        leftChild->keys.end(), rightChild->keys.begin(), rightChild->keys.end());

    if (!leftChild->leaf)
    {
        leftChild->children.insert(
            leftChild->children.end(),
            rightChild->children.begin(),
            rightChild->children.end());
    }

    node->keys.erase(node->keys.begin() + childIndex);
    node->children.erase(node->children.begin() + childIndex + 1);
    delete rightChild;
}

void BTree::fillChild(Node* node, int childIndex)
{
    if (childIndex > 0
        && node->children[childIndex - 1]->keys.size() >= minimumDegree_)
    {
        borrowFromPrevious(node, childIndex);
    }
    else if (childIndex < static_cast<int>(node->keys.size())
             && node->children[childIndex + 1]->keys.size() >= minimumDegree_)
    {
        borrowFromNext(node, childIndex);
    }
    else
    {
        if (childIndex < static_cast<int>(node->keys.size()))
        {
            mergeChildren(node, childIndex);
        }
        else
        {
            mergeChildren(node, childIndex - 1);
        }
    }
}

void BTree::remove(Node* node, int key)
{
    const int keyIndex = findKeyIndex(node, key);

    if (keyIndex < static_cast<int>(node->keys.size())
        && node->keys[keyIndex] == key)
    {
        if (node->leaf)
        {
            node->keys.erase(node->keys.begin() + keyIndex);
        }
        else
        {
            removeFromNonLeaf(node, keyIndex);
        }
        return;
    }

    if (node->leaf)
    {
        return;
    }

    const bool wasLastChild = keyIndex == static_cast<int>(node->keys.size());
    if (node->children[keyIndex]->keys.size() < minimumDegree_)
    {
        fillChild(node, keyIndex);
    }

    if (wasLastChild && keyIndex > static_cast<int>(node->keys.size()))
    {
        remove(node->children[keyIndex - 1], key);
    }
    else
    {
        remove(node->children[keyIndex], key);
    }
}

void BTree::destroy(Node* node)
{
    if (node == nullptr)
    {
        return;
    }

    for (Node* child : node->children)
    {
        destroy(child);
    }
    delete node;
}

TreeNodeView BTree::makeView(const Node* node)
{
    TreeNodeView view;
    if (node == nullptr)
    {
        return view;
    }

    view.keys = node->keys;
    for (const Node* child : node->children)
    {
        view.children.push_back(makeView(child));
    }
    return view;
}

void BTree::insert(int key)
{
    if (contains(root_, key))
    {
        return;
    }

    if (root_ == nullptr)
    {
        root_ = new Node(true);
        root_->keys.push_back(key);
        ++size_;
        return;
    }

    if (root_->keys.size() == 2 * minimumDegree_ - 1)
    {
        Node* newRoot = new Node(false);
        newRoot->children.push_back(root_);
        splitChild(newRoot, 0);
        root_ = newRoot;
    }

    insertNonFull(root_, key);
    ++size_;
}

void BTree::erase(int key)
{
    if (!contains(root_, key))
    {
        return;
    }

    remove(root_, key);
    if (root_->keys.empty())
    {
        Node* oldRoot = root_;
        if (root_->leaf)
        {
            root_ = nullptr;
        }
        else
        {
            root_ = root_->children.front();
            oldRoot->children.clear();
        }
        delete oldRoot;
    }
    --size_;
}

void BTree::clear()
{
    destroy(root_);
    root_ = nullptr;
    size_ = 0;
}

int BTree::size() const
{
    return size_;
}

TreeNodeView BTree::snapshot() const
{
    return makeView(root_);
}
