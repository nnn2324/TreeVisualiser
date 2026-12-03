#pragma once

#include "AbstractTree.h"

class SplayTree : public AbstractTree
{
public:
    SplayTree() = default;
    ~SplayTree() override;

    void insert(int key) override;
    void erase(int key) override;
    void clear() override;
    int size() const override;
    TreeNodeView snapshot() const override;

private:
    struct Node
    {
        explicit Node(int value);

        int key;
        Node* left;
        Node* right;
    };

    Node* root_ = nullptr;
    int size_ = 0;

    static Node* rotateRight(Node* node);
    static Node* rotateLeft(Node* node);
    static Node* splay(Node* node, int key);
    static void destroy(Node* node);
    static TreeNodeView makeView(const Node* node);
};
