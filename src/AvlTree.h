#pragma once

#include "AbstractTree.h"

class AvlTree : public AbstractTree
{
public:
    AvlTree() = default;
    ~AvlTree() override;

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
        int height;
        Node* left;
        Node* right;
    };

    Node* root_ = nullptr;
    int size_ = 0;

    static int height(const Node* node);
    static int balanceFactor(const Node* node);
    static void updateHeight(Node* node);
    static Node* rotateLeft(Node* node);
    static Node* rotateRight(Node* node);
    static Node* balance(Node* node);
    static Node* insert(Node* node, int key, bool& inserted);
    static Node* erase(Node* node, int key, bool& erased);
    static Node* findMinimum(Node* node);
    static void destroy(Node* node);
    static TreeNodeView makeView(const Node* node);
};
