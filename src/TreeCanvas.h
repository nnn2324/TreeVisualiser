#pragma once

#include "AbstractTree.h"

#include <QElapsedTimer>
#include <QPointF>
#include <QSizeF>
#include <QWidget>

#include <functional>
#include <optional>
#include <unordered_map>
#include <vector>

class QPainter;
class QMouseEvent;
class QPaintEvent;
class QResizeEvent;
class QTimer;
class QWheelEvent;

class TreeCanvas : public QWidget
{
public:
    explicit TreeCanvas(QWidget* parent = nullptr);

    void setTree(const TreeNodeView& root);
    void setNodeClickHandler(std::function<void(int)> handler);
    void fitToView();

protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void wheelEvent(QWheelEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;

private:
    struct NodePosition
    {
        const TreeNodeView* node = nullptr;
        QPointF center;
        QPointF startCenter;
        QPointF targetCenter;
        QSizeF size;
        int depth = 0;
        double opacity = 1.0;
        double startOpacity = 1.0;
        double targetOpacity = 1.0;
        double scale = 1.0;
        double startScale = 1.0;
        double targetScale = 1.0;
    };

    struct RemovedKeyAnimation
    {
        int key = 0;
        QPointF startCenter;
        QPointF center;
        double opacity = 1.0;
        double scale = 1.0;
    };

    static constexpr double defaultNodeWidth_ = 78.0;
    static constexpr double nodeHeight_ = 70.0;
    static constexpr double levelGap_ = 166.0;
    static constexpr double siblingGap_ = 18.0;
    static constexpr double sceneTop_ = 82.0;
    static constexpr int animationDurationMs_ = 480;

    TreeNodeView root_;
    std::unordered_map<const TreeNodeView*, double> subtreeWidths_;
    std::unordered_map<const TreeNodeView*, std::size_t> positionIndices_;
    std::vector<NodePosition> nodePositions_;
    std::vector<RemovedKeyAnimation> removedKeyAnimations_;
    double treeWidth_ = 0.0;
    double treeHeight_ = 0.0;
    double zoom_ = 1.0;
    QPointF pan_;
    QPointF lastMousePosition_;
    QPointF pressPosition_;
    std::optional<int> pressedKey_;
    std::function<void(int)> nodeClickHandler_;
    QTimer* animationTimer_ = nullptr;
    QElapsedTimer animationClock_;
    bool hasInitialView_ = false;
    bool pointerPressed_ = false;
    bool dragging_ = false;

    QSizeF nodeSize(const TreeNodeView& node) const;
    double calculateSubtreeWidth(const TreeNodeView& node);
    void buildLayout();
    void addNodePositions(const TreeNodeView& node, double left, int depth);
    std::unordered_map<int, QPointF> currentKeyPositions() const;
    void startLayoutAnimation(const std::unordered_map<int, QPointF>& previousPositions);
    void updateAnimation();
    void drawBackground(QPainter& painter) const;
    void drawEdges(QPainter& painter) const;
    void drawNodes(QPainter& painter) const;
    void drawRemovedKeys(QPainter& painter) const;
    std::optional<int> keyAtPosition(const QPointF& position) const;
};
