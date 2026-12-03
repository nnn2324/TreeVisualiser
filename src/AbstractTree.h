#pragma once

#include <string>
#include <vector>

enum class NodeColor
{
    Default,
    Red,
    Black
};

struct TreeNodeView
{
    std::vector<int> keys;
    std::vector<TreeNodeView> children;
    NodeColor color = NodeColor::Default;
    std::string annotation;
};

class AbstractTree
{
public:
    virtual ~AbstractTree() = default;

    virtual void insert(int key) = 0;
    virtual void erase(int key) = 0;
    virtual void clear() = 0;
    virtual int size() const = 0;
    virtual TreeNodeView snapshot() const = 0;
};
