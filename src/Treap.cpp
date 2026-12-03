#include "Treap.h"

Treap::Node::Node(int value, unsigned int nodePriority)
    : key(value), priority(nodePriority), left(nullptr), right(nullptr)
{
}

Treap::Treap()
    : randomGenerator_(std::random_device{}()),
      priorityDistribution_(1U, 1000000000U)
{
}

Treap::~Treap()
{
    clear();
}

bool Treap::contains(const Node* node, int key)
{
    while (node != nullptr)
    {
        if (key == node->key)
        {
            return true;
        }
        node = key < node->key ? node->left : node->right;
    }
    return false;
}

void Treap::split(Node* node, int key, Node*& leftTree, Node*& rightTree)
{
    if (node == nullptr)
    {
        leftTree = nullptr;
        rightTree = nullptr;
        return;
    }

    if (node->key < key)
    {
        split(node->right, key, node->right, rightTree);
        leftTree = node;
    }
    else
    {
        split(node->left, key, leftTree, node->left);
        rightTree = node;
    }
}

Treap::Node* Treap::merge(Node* leftTree, Node* rightTree)
{
    if (leftTree == nullptr)
    {
        return rightTree;
    }
    if (rightTree == nullptr)
    {
        return leftTree;
    }

    if (leftTree->priority > rightTree->priority)
    {
        leftTree->right = merge(leftTree->right, rightTree);
        return leftTree;
    }

    rightTree->left = merge(leftTree, rightTree->left);
    return rightTree;
}

Treap::Node* Treap::erase(Node* node, int key, bool& erased)
{
    if (node == nullptr)
    {
        return nullptr;
    }

    if (key == node->key)
    {
        erased = true;
        Node* merged = merge(node->left, node->right);
        delete node;
        return merged;
    }

    if (key < node->key)
    {
        node->left = erase(node->left, key, erased);
    }
    else
    {
        node->right = erase(node->right, key, erased);
    }
    return node;
}

void Treap::destroy(Node* node)
{
    if (node == nullptr)
    {
        return;
    }

    destroy(node->left);
    destroy(node->right);
    delete node;
}

TreeNodeView Treap::makeView(const Node* node)
{
    TreeNodeView view;
    if (node == nullptr)
    {
        return view;
    }

    view.keys.push_back(node->key);
    view.annotation = "p: " + std::to_string(node->priority);
    view.children.push_back(makeView(node->left));
    view.children.push_back(makeView(node->right));
    return view;
}

void Treap::insert(int key)
{
    if (contains(root_, key))
    {
        return;
    }

    Node* node = new Node(key, priorityDistribution_(randomGenerator_));
    Node* leftTree = nullptr;
    Node* rightTree = nullptr;
    split(root_, key, leftTree, rightTree);
    root_ = merge(merge(leftTree, node), rightTree);
    ++size_;
}

void Treap::erase(int key)
{
    bool erased = false;
    root_ = erase(root_, key, erased);
    if (erased)
    {
        --size_;
    }
}

void Treap::clear()
{
    destroy(root_);
    root_ = nullptr;
    size_ = 0;
}

int Treap::size() const
{
    return size_;
}

TreeNodeView Treap::snapshot() const
{
    return makeView(root_);
}
