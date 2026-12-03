#include "SplayTree.h"

SplayTree::Node::Node(int value)
    : key(value), left(nullptr), right(nullptr)
{
}

SplayTree::~SplayTree()
{
    clear();
}

SplayTree::Node* SplayTree::rotateRight(Node* node)
{
    Node* newRoot = node->left;
    node->left = newRoot->right;
    newRoot->right = node;
    return newRoot;
}

SplayTree::Node* SplayTree::rotateLeft(Node* node)
{
    Node* newRoot = node->right;
    node->right = newRoot->left;
    newRoot->left = node;
    return newRoot;
}

SplayTree::Node* SplayTree::splay(Node* node, int key)
{
    if (node == nullptr || node->key == key)
    {
        return node;
    }

    if (key < node->key)
    {
        if (node->left == nullptr)
        {
            return node;
        }

        if (key < node->left->key)
        {
            node->left->left = splay(node->left->left, key);
            node = rotateRight(node);
        }
        else if (key > node->left->key)
        {
            node->left->right = splay(node->left->right, key);
            if (node->left->right != nullptr)
            {
                node->left = rotateLeft(node->left);
            }
        }

        return node->left == nullptr ? node : rotateRight(node);
    }

    if (node->right == nullptr)
    {
        return node;
    }

    if (key > node->right->key)
    {
        node->right->right = splay(node->right->right, key);
        node = rotateLeft(node);
    }
    else if (key < node->right->key)
    {
        node->right->left = splay(node->right->left, key);
        if (node->right->left != nullptr)
        {
            node->right = rotateRight(node->right);
        }
    }

    return node->right == nullptr ? node : rotateLeft(node);
}

void SplayTree::destroy(Node* node)
{
    if (node == nullptr)
    {
        return;
    }

    destroy(node->left);
    destroy(node->right);
    delete node;
}

TreeNodeView SplayTree::makeView(const Node* node)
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

void SplayTree::insert(int key)
{
    if (root_ == nullptr)
    {
        root_ = new Node(key);
        size_ = 1;
        return;
    }

    root_ = splay(root_, key);
    if (root_->key == key)
    {
        return;
    }

    Node* newNode = new Node(key);
    if (key < root_->key)
    {
        newNode->left = root_->left;
        newNode->right = root_;
        root_->left = nullptr;
    }
    else
    {
        newNode->right = root_->right;
        newNode->left = root_;
        root_->right = nullptr;
    }

    root_ = newNode;
    ++size_;
}

void SplayTree::erase(int key)
{
    if (root_ == nullptr)
    {
        return;
    }

    root_ = splay(root_, key);
    if (root_->key != key)
    {
        return;
    }

    Node* oldRoot = root_;
    if (root_->left == nullptr)
    {
        root_ = root_->right;
    }
    else
    {
        Node* rightSubtree = root_->right;
        root_ = splay(root_->left, key);
        root_->right = rightSubtree;
    }

    delete oldRoot;
    --size_;
}

void SplayTree::clear()
{
    destroy(root_);
    root_ = nullptr;
    size_ = 0;
}

int SplayTree::size() const
{
    return size_;
}

TreeNodeView SplayTree::snapshot() const
{
    return makeView(root_);
}
