#include "RedBlackTree.h"

RedBlackTree::Node::Node(int value, bool isRed)
    : key(value), red(isRed), parent(nullptr), left(nullptr), right(nullptr)
{
}

RedBlackTree::RedBlackTree()
{
    nil_ = new Node(0, false);
    nil_->parent = nil_;
    nil_->left = nil_;
    nil_->right = nil_;
    root_ = nil_;
}

RedBlackTree::~RedBlackTree()
{
    clear();
    delete nil_;
}

RedBlackTree::Node* RedBlackTree::findNode(int key) const
{
    Node* current = root_;
    while (current != nil_)
    {
        if (key == current->key)
        {
            return current;
        }
        current = key < current->key ? current->left : current->right;
    }
    return nil_;
}

RedBlackTree::Node* RedBlackTree::minimum(Node* node) const
{
    while (node->left != nil_)
    {
        node = node->left;
    }
    return node;
}

void RedBlackTree::leftRotate(Node* node)
{
    Node* pivot = node->right;
    node->right = pivot->left;

    if (pivot->left != nil_)
    {
        pivot->left->parent = node;
    }

    pivot->parent = node->parent;
    if (node->parent == nil_)
    {
        root_ = pivot;
    }
    else if (node == node->parent->left)
    {
        node->parent->left = pivot;
    }
    else
    {
        node->parent->right = pivot;
    }

    pivot->left = node;
    node->parent = pivot;
}

void RedBlackTree::rightRotate(Node* node)
{
    Node* pivot = node->left;
    node->left = pivot->right;

    if (pivot->right != nil_)
    {
        pivot->right->parent = node;
    }

    pivot->parent = node->parent;
    if (node->parent == nil_)
    {
        root_ = pivot;
    }
    else if (node == node->parent->right)
    {
        node->parent->right = pivot;
    }
    else
    {
        node->parent->left = pivot;
    }

    pivot->right = node;
    node->parent = pivot;
}

void RedBlackTree::insertFixup(Node* node)
{
    while (node->parent->red)
    {
        if (node->parent == node->parent->parent->left)
        {
            Node* uncle = node->parent->parent->right;
            if (uncle->red)
            {
                node->parent->red = false;
                uncle->red = false;
                node->parent->parent->red = true;
                node = node->parent->parent;
            }
            else
            {
                if (node == node->parent->right)
                {
                    node = node->parent;
                    leftRotate(node);
                }
                node->parent->red = false;
                node->parent->parent->red = true;
                rightRotate(node->parent->parent);
            }
        }
        else
        {
            Node* uncle = node->parent->parent->left;
            if (uncle->red)
            {
                node->parent->red = false;
                uncle->red = false;
                node->parent->parent->red = true;
                node = node->parent->parent;
            }
            else
            {
                if (node == node->parent->left)
                {
                    node = node->parent;
                    rightRotate(node);
                }
                node->parent->red = false;
                node->parent->parent->red = true;
                leftRotate(node->parent->parent);
            }
        }
    }

    root_->red = false;
}

void RedBlackTree::transplant(Node* oldNode, Node* newNode)
{
    if (oldNode->parent == nil_)
    {
        root_ = newNode;
    }
    else if (oldNode == oldNode->parent->left)
    {
        oldNode->parent->left = newNode;
    }
    else
    {
        oldNode->parent->right = newNode;
    }
    newNode->parent = oldNode->parent;
}

void RedBlackTree::eraseFixup(Node* node)
{
    while (node != root_ && !node->red)
    {
        if (node == node->parent->left)
        {
            Node* sibling = node->parent->right;
            if (sibling->red)
            {
                sibling->red = false;
                node->parent->red = true;
                leftRotate(node->parent);
                sibling = node->parent->right;
            }

            if (!sibling->left->red && !sibling->right->red)
            {
                sibling->red = true;
                node = node->parent;
            }
            else
            {
                if (!sibling->right->red)
                {
                    sibling->left->red = false;
                    sibling->red = true;
                    rightRotate(sibling);
                    sibling = node->parent->right;
                }

                sibling->red = node->parent->red;
                node->parent->red = false;
                sibling->right->red = false;
                leftRotate(node->parent);
                node = root_;
            }
        }
        else
        {
            Node* sibling = node->parent->left;
            if (sibling->red)
            {
                sibling->red = false;
                node->parent->red = true;
                rightRotate(node->parent);
                sibling = node->parent->left;
            }

            if (!sibling->right->red && !sibling->left->red)
            {
                sibling->red = true;
                node = node->parent;
            }
            else
            {
                if (!sibling->left->red)
                {
                    sibling->right->red = false;
                    sibling->red = true;
                    leftRotate(sibling);
                    sibling = node->parent->left;
                }

                sibling->red = node->parent->red;
                node->parent->red = false;
                sibling->left->red = false;
                rightRotate(node->parent);
                node = root_;
            }
        }
    }

    node->red = false;
}

void RedBlackTree::destroy(Node* node)
{
    if (node == nil_)
    {
        return;
    }

    destroy(node->left);
    destroy(node->right);
    delete node;
}

TreeNodeView RedBlackTree::makeView(const Node* node) const
{
    TreeNodeView view;
    if (node == nil_)
    {
        return view;
    }

    view.keys.push_back(node->key);
    view.color = node->red ? NodeColor::Red : NodeColor::Black;
    view.children.push_back(makeView(node->left));
    view.children.push_back(makeView(node->right));
    return view;
}

void RedBlackTree::insert(int key)
{
    Node* parent = nil_;
    Node* current = root_;

    while (current != nil_)
    {
        parent = current;
        if (key == current->key)
        {
            return;
        }
        current = key < current->key ? current->left : current->right;
    }

    Node* node = new Node(key, true);
    node->left = nil_;
    node->right = nil_;
    node->parent = parent;

    if (parent == nil_)
    {
        root_ = node;
    }
    else if (key < parent->key)
    {
        parent->left = node;
    }
    else
    {
        parent->right = node;
    }

    ++size_;
    insertFixup(node);
}

void RedBlackTree::erase(int key)
{
    Node* nodeToErase = findNode(key);
    if (nodeToErase == nil_)
    {
        return;
    }

    Node* movedNode = nodeToErase;
    bool movedNodeWasRed = movedNode->red;
    Node* fixNode = nil_;

    if (nodeToErase->left == nil_)
    {
        fixNode = nodeToErase->right;
        transplant(nodeToErase, nodeToErase->right);
    }
    else if (nodeToErase->right == nil_)
    {
        fixNode = nodeToErase->left;
        transplant(nodeToErase, nodeToErase->left);
    }
    else
    {
        movedNode = minimum(nodeToErase->right);
        movedNodeWasRed = movedNode->red;
        fixNode = movedNode->right;

        if (movedNode->parent == nodeToErase)
        {
            fixNode->parent = movedNode;
        }
        else
        {
            transplant(movedNode, movedNode->right);
            movedNode->right = nodeToErase->right;
            movedNode->right->parent = movedNode;
        }

        transplant(nodeToErase, movedNode);
        movedNode->left = nodeToErase->left;
        movedNode->left->parent = movedNode;
        movedNode->red = nodeToErase->red;
    }

    delete nodeToErase;
    --size_;

    if (!movedNodeWasRed)
    {
        eraseFixup(fixNode);
    }
}

void RedBlackTree::clear()
{
    if (nil_ != nullptr)
    {
        destroy(root_);
        root_ = nil_;
        nil_->parent = nil_;
        size_ = 0;
    }
}

int RedBlackTree::size() const
{
    return size_;
}

TreeNodeView RedBlackTree::snapshot() const
{
    return makeView(root_);
}
