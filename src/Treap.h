#pragma once

#include "AbstractTree.h"

#include <random>

class Treap : public AbstractTree
{
public:
    Treap();
    ~Treap() override;

    void insert(int key) override;
    void erase(int key) override;
    void clear() override;
    int size() const override;
    TreeNodeView snapshot() const override;

private:
    struct Node
    {
        Node(int value, unsigned int nodePriority);

        int key;
        unsigned int priority;
        Node* left;
        Node* right;
    };

    Node* root_ = nullptr;
    int size_ = 0;
    std::mt19937 randomGenerator_;
    std::uniform_int_distribution<unsigned int> priorityDistribution_;

    static bool contains(const Node* node, int key);
    static void split(Node* node, int key, Node*& leftTree, Node*& rightTree);
    static Node* merge(Node* leftTree, Node* rightTree);
    static Node* erase(Node* node, int key, bool& erased);
    static void destroy(Node* node);
    static TreeNodeView makeView(const Node* node);
};
