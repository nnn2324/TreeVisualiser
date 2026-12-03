#pragma once

#include "AbstractTree.h"

class RedBlackTree : public AbstractTree
{
public:
    RedBlackTree();
    ~RedBlackTree() override;

    void insert(int key) override;
    void erase(int key) override;
    void clear() override;
    int size() const override;
    TreeNodeView snapshot() const override;

private:
    struct Node
    {
        explicit Node(int value, bool isRed);

        int key;
        bool red;
        Node* parent;
        Node* left;
        Node* right;
    };

    Node* nil_ = nullptr;
    Node* root_ = nullptr;
    int size_ = 0;

    Node* findNode(int key) const;
    Node* minimum(Node* node) const;
    void leftRotate(Node* node);
    void rightRotate(Node* node);
    void insertFixup(Node* node);
    void transplant(Node* oldNode, Node* newNode);
    void eraseFixup(Node* node);
    void destroy(Node* node);
    TreeNodeView makeView(const Node* node) const;
};
