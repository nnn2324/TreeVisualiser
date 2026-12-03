#include "AvlTree.h"

#include <algorithm>

AvlTree::Node::Node(int value)
    : key(value), height(1), left(nullptr), right(nullptr)
{
}

AvlTree::~AvlTree()
{
    clear();
}

int AvlTree::height(const Node* node)
{
    return node == nullptr ? 0 : node->height;
}

int AvlTree::balanceFactor(const Node* node)
{
    return node == nullptr ? 0 : height(node->right) - height(node->left);
}

void AvlTree::updateHeight(Node* node)
{
    if (node != nullptr)
    {
        node->height = 1 + std::max(height(node->left), height(node->right));
    }
}

AvlTree::Node* AvlTree::rotateLeft(Node* node)
{
    Node* newRoot = node->right;
    node->right = newRoot->left;
    newRoot->left = node;
    updateHeight(node);
    updateHeight(newRoot);
    return newRoot;
}

AvlTree::Node* AvlTree::rotateRight(Node* node)
{
    Node* newRoot = node->left;
    node->left = newRoot->right;
    newRoot->right = node;
    updateHeight(node);
    updateHeight(newRoot);
    return newRoot;
}

AvlTree::Node* AvlTree::balance(Node* node)
{
    if (node == nullptr)
    {
        return nullptr;
    }

    updateHeight(node);
    const int factor = balanceFactor(node);

    if (factor == 2)
    {
        if (balanceFactor(node->right) < 0)
        {
            node->right = rotateRight(node->right);
        }
        return rotateLeft(node);
    }

    if (factor == -2)
    {
        if (balanceFactor(node->left) > 0)
        {
            node->left = rotateLeft(node->left);
        }
        return rotateRight(node);
    }

    return node;
}

AvlTree::Node* AvlTree::insert(Node* node, int key, bool& inserted)
{
    if (node == nullptr)
    {
        inserted = true;
        return new Node(key);
    }

    if (key < node->key)
    {
        node->left = insert(node->left, key, inserted);
    }
    else if (key > node->key)
    {
        node->right = insert(node->right, key, inserted);
    }

    return balance(node);
}

AvlTree::Node* AvlTree::findMinimum(Node* node)
{
    while (node->left != nullptr)
    {
        node = node->left;
    }
    return node;
}

AvlTree::Node* AvlTree::erase(Node* node, int key, bool& erased)
{
    if (node == nullptr)
    {
        return nullptr;
    }

    if (key < node->key)
    {
        node->left = erase(node->left, key, erased);
    }
    else if (key > node->key)
    {
        node->right = erase(node->right, key, erased);
    }
    else
    {
        erased = true;

        if (node->left == nullptr || node->right == nullptr)
        {
            Node* child = node->left != nullptr ? node->left : node->right;
            delete node;
            return child;
        }

        Node* successor = findMinimum(node->right);
        node->key = successor->key;
        bool successorErased = false;
        node->right = erase(node->right, successor->key, successorErased);
    }

    return balance(node);
}

void AvlTree::destroy(Node* node)
{
    if (node == nullptr)
    {
        return;
    }

    destroy(node->left);
    destroy(node->right);
    delete node;
}

TreeNodeView AvlTree::makeView(const Node* node)
{
    TreeNodeView view;
    if (node == nullptr)
    {
        return view;
    }

    view.keys.push_back(node->key);
    view.children.push_back(makeView(node->left));
    view.children.push_back(makeView(node->right));
    return view;
}

void AvlTree::insert(int key)
{
    bool inserted = false;
    root_ = insert(root_, key, inserted);
    if (inserted)
    {
        ++size_;
    }
}

void AvlTree::erase(int key)
{
    bool erased = false;
    root_ = erase(root_, key, erased);
    if (erased)
    {
        --size_;
    }
}

void AvlTree::clear()
{
    destroy(root_);
    root_ = nullptr;
    size_ = 0;
}

int AvlTree::size() const
{
    return size_;
}

TreeNodeView AvlTree::snapshot() const
{
    return makeView(root_);
}
