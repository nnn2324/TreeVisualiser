#pragma once

#include "AbstractTree.h"

#include <vector>

class BTree : public AbstractTree
{
public:
    BTree() = default;
    ~BTree() override;

    void insert(int key) override;
    void erase(int key) override;
    void clear() override;
    int size() const override;
    TreeNodeView snapshot() const override;

private:
    static constexpr int minimumDegree_ = 2;

    struct Node
    {
        explicit Node(bool isLeaf);

        bool leaf;
        std::vector<int> keys;
        std::vector<Node*> children;
    };

    Node* root_ = nullptr;
    int size_ = 0;

    static bool contains(const Node* node, int key);
    static void splitChild(Node* parent, int childIndex);
    static void insertNonFull(Node* node, int key);
    static int findKeyIndex(const Node* node, int key);
    static int predecessor(const Node* node);
    static int successor(const Node* node);
    static void removeFromNonLeaf(Node* node, int keyIndex);
    static void borrowFromPrevious(Node* node, int childIndex);
    static void borrowFromNext(Node* node, int childIndex);
    static void mergeChildren(Node* node, int childIndex);
    static void fillChild(Node* node, int childIndex);
    static void remove(Node* node, int key);
    static void destroy(Node* node);
    static TreeNodeView makeView(const Node* node);
};
