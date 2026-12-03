#include "TreeCanvas.h"

#include <QFont>
#include <QLinearGradient>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPaintEvent>
#include <QRadialGradient>
#include <QResizeEvent>
#include <QTimer>
#include <QWheelEvent>

#include <algorithm>
#include <cmath>
#include <unordered_set>
#include <utility>

TreeCanvas::TreeCanvas(QWidget* parent)
    : QWidget(parent)
{
    setMinimumSize(500, 360);
    setMouseTracking(true);
    setFocusPolicy(Qt::StrongFocus);
    setAttribute(Qt::WA_OpaquePaintEvent);
    setCursor(Qt::OpenHandCursor);
    setToolTip(QStringLiteral(
        "Нажмите на вершину, чтобы удалить ключ. В B-дереве нажмите на нужный ключ внутри узла."));

    animationTimer_ = new QTimer(this);
    animationTimer_->setInterval(16);
    connect(animationTimer_, &QTimer::timeout, this, [this]() { updateAnimation(); });
}

void TreeCanvas::setTree(const TreeNodeView& root)
{
    const std::unordered_map<int, QPointF> previousPositions = currentKeyPositions();

    if (animationTimer_->isActive())
    {
        animationTimer_->stop();
    }

    root_ = root;
    buildLayout();

    if (!hasInitialView_)
    {
        hasInitialView_ = true;
        fitToView();
        return;
    }

    startLayoutAnimation(previousPositions);
    update();
}

void TreeCanvas::setNodeClickHandler(std::function<void(int)> handler)
{
    nodeClickHandler_ = std::move(handler);
}

void TreeCanvas::fitToView()
{
    if (root_.keys.empty())
    {
        zoom_ = 1.0;
        pan_ = QPointF(width() / 2.0, height() / 2.0);
        update();
        return;
    }

    const double availableWidth = std::max(120.0, static_cast<double>(width()) - 130.0);
    const double availableHeight = std::max(120.0, static_cast<double>(height()) - 150.0);
    const double horizontalScale = availableWidth / std::max(1.0, treeWidth_);
    const double verticalScale = availableHeight / std::max(1.0, treeHeight_);

    zoom_ = std::clamp(std::min(horizontalScale, verticalScale), 0.075, 1.35);
    const double visibleTreeHeight = treeHeight_ * zoom_;
    const double verticalOffset = std::max(42.0,
        (static_cast<double>(height()) - visibleTreeHeight) / 2.0);
    pan_ = QPointF(width() / 2.0, verticalOffset);
    update();
}

QSizeF TreeCanvas::nodeSize(const TreeNodeView& node) const
{
    if (node.keys.size() > 1)
    {
        const double cellWidth = 66.0;
        return QSizeF(static_cast<double>(node.keys.size()) * cellWidth + 14.0, 60.0);
    }

    if (!node.annotation.empty())
    {
        return QSizeF(defaultNodeWidth_ + 12.0, 82.0);
    }

    return QSizeF(defaultNodeWidth_, nodeHeight_);
}

double TreeCanvas::calculateSubtreeWidth(const TreeNodeView& node)
{
    if (node.keys.empty())
    {
        const double placeholderWidth = 58.0;
        subtreeWidths_[&node] = placeholderWidth;
        return placeholderWidth;
    }

    const double ownWidth = nodeSize(node).width();
    if (node.children.empty())
    {
        subtreeWidths_[&node] = ownWidth;
        return ownWidth;
    }

    double childrenWidth = 0.0;
    for (const TreeNodeView& child : node.children)
    {
        childrenWidth += calculateSubtreeWidth(child);
    }

    if (node.children.size() > 1)
    {
        childrenWidth += siblingGap_ * static_cast<double>(node.children.size() - 1);
    }

    const double result = std::max(ownWidth, childrenWidth);
    subtreeWidths_[&node] = result;
    return result;
}

void TreeCanvas::addNodePositions(const TreeNodeView& node, double left, int depth)
{
    if (node.keys.empty())
    {
        return;
    }

    const double currentWidth = subtreeWidths_[&node];
    const QPointF center(left + currentWidth / 2.0,
                         sceneTop_ + static_cast<double>(depth) * levelGap_);
    const QSizeF size = nodeSize(node);
    positionIndices_[&node] = nodePositions_.size();
    NodePosition position;
    position.node = &node;
    position.center = center;
    position.startCenter = center;
    position.targetCenter = center;
    position.size = size;
    position.depth = depth;
    nodePositions_.push_back(position);
    treeHeight_ = std::max(treeHeight_, center.y() + size.height() / 2.0 + 42.0);

    if (node.children.empty())
    {
        return;
    }

    double childrenWidth = 0.0;
    for (const TreeNodeView& child : node.children)
    {
        childrenWidth += subtreeWidths_[&child];
    }
    childrenWidth += siblingGap_ * static_cast<double>(node.children.size() - 1);
    double childLeft = left + (currentWidth - childrenWidth) / 2.0;

    for (const TreeNodeView& child : node.children)
    {
        const double childWidth = subtreeWidths_[&child];
        addNodePositions(child, childLeft, depth + 1);
        childLeft += childWidth + siblingGap_;
    }
}

void TreeCanvas::buildLayout()
{
    subtreeWidths_.clear();
    positionIndices_.clear();
    nodePositions_.clear();
    treeWidth_ = 0.0;
    treeHeight_ = 0.0;

    if (root_.keys.empty())
    {
        return;
    }

    treeWidth_ = calculateSubtreeWidth(root_);
    addNodePositions(root_, -treeWidth_ / 2.0, 0);
}

std::unordered_map<int, QPointF> TreeCanvas::currentKeyPositions() const
{
    std::unordered_map<int, QPointF> keyPositions;

    for (const NodePosition& position : nodePositions_)
    {
        const std::size_t keyCount = position.node->keys.size();
        if (keyCount == 1)
        {
            keyPositions[position.node->keys.front()] = position.center;
            continue;
        }

        const double cellWidth = position.size.width() / static_cast<double>(keyCount);
        const double left = position.center.x() - position.size.width() / 2.0;
        for (std::size_t index = 0; index < keyCount; ++index)
        {
            const double cellCenter = left + cellWidth * (static_cast<double>(index) + 0.5);
            keyPositions[position.node->keys[index]] = QPointF(cellCenter, position.center.y());
        }
    }

    return keyPositions;
}

void TreeCanvas::startLayoutAnimation(
    const std::unordered_map<int, QPointF>& previousPositions)
{
    removedKeyAnimations_.clear();

    std::unordered_set<int> currentKeys;
    for (const NodePosition& position : nodePositions_)
    {
        for (int key : position.node->keys)
        {
            currentKeys.insert(key);
        }
    }

    for (const auto& entry : previousPositions)
    {
        if (currentKeys.find(entry.first) == currentKeys.end())
        {
            removedKeyAnimations_.push_back(
                {entry.first, entry.second, entry.second, 1.0, 1.0});
        }
    }

    for (NodePosition& position : nodePositions_)
    {
        position.targetCenter = position.center;
        position.targetOpacity = 1.0;
        position.targetScale = 1.0;

        QPointF startCenter;
        std::size_t matchingKeys = 0;
        for (int key : position.node->keys)
        {
            const auto previous = previousPositions.find(key);
            if (previous != previousPositions.end())
            {
                startCenter += previous->second;
                ++matchingKeys;
            }
        }

        if (matchingKeys > 0)
        {
            position.center = startCenter / static_cast<double>(matchingKeys);
            position.opacity = 1.0;
            position.scale = 1.0;
        }
        else
        {
            position.center -= QPointF(0.0, 48.0);
            position.opacity = 0.0;
            position.scale = 0.72;
        }

        position.startCenter = position.center;
        position.startOpacity = position.opacity;
        position.startScale = position.scale;
    }

    animationClock_.restart();
    if (nodePositions_.empty() && removedKeyAnimations_.empty())
    {
        animationTimer_->stop();
        return;
    }

    animationTimer_->start();
}

void TreeCanvas::updateAnimation()
{
    const double linearProgress = std::clamp(
        static_cast<double>(animationClock_.elapsed()) / animationDurationMs_, 0.0, 1.0);
    const double easedProgress = 1.0 - std::pow(1.0 - linearProgress, 3.0);

    for (NodePosition& position : nodePositions_)
    {
        position.center = position.startCenter +
            (position.targetCenter - position.startCenter) * easedProgress;
        position.opacity = position.startOpacity +
            (position.targetOpacity - position.startOpacity) * easedProgress;
        position.scale = position.startScale +
            (position.targetScale - position.startScale) * easedProgress;
    }

    for (RemovedKeyAnimation& removedKey : removedKeyAnimations_)
    {
        removedKey.center = removedKey.startCenter + QPointF(0.0, -26.0 * easedProgress);
        removedKey.opacity = 1.0 - easedProgress;
        removedKey.scale = 1.0 - 0.22 * easedProgress;
    }

    if (linearProgress >= 1.0)
    {
        for (NodePosition& position : nodePositions_)
        {
            position.center = position.targetCenter;
            position.opacity = position.targetOpacity;
            position.scale = position.targetScale;
        }
        removedKeyAnimations_.clear();
        animationTimer_->stop();
    }

    update();
}

void TreeCanvas::drawBackground(QPainter& painter) const
{
    QLinearGradient background(0.0, 0.0, width(), height());
    background.setColorAt(0.0, QColor(15, 10, 19));
    background.setColorAt(0.55, QColor(24, 14, 27));
    background.setColorAt(1.0, QColor(13, 10, 18));
    painter.fillRect(rect(), background);

    QRadialGradient glow(QPointF(width() * 0.76, height() * 0.12), width() * 0.70);
    glow.setColorAt(0.0, QColor(194, 48, 119, 62));
    glow.setColorAt(0.55, QColor(116, 35, 91, 24));
    glow.setColorAt(1.0, QColor(116, 35, 91, 0));
    painter.fillRect(rect(), glow);

    painter.setPen(QPen(QColor(246, 104, 173, 25), 1.0));
    constexpr int gridStep = 30;
    const int firstX = (static_cast<int>(pan_.x()) % gridStep + gridStep) % gridStep;
    const int firstY = (static_cast<int>(pan_.y()) % gridStep + gridStep) % gridStep;
    for (int x = firstX; x < width(); x += gridStep)
    {
        for (int y = firstY; y < height(); y += gridStep)
        {
            painter.drawPoint(x, y);
        }
    }

    painter.setPen(QColor(232, 153, 191));
    QFont smallFont(QStringLiteral("Segoe UI"), 8, QFont::DemiBold);
    smallFont.setLetterSpacing(QFont::AbsoluteSpacing, 1.1);
    painter.setFont(smallFont);
    painter.drawText(QRectF(24.0, 18.0, 230.0, 18.0), Qt::AlignLeft | Qt::AlignVCenter,
                     QStringLiteral("STRUCTURE VIEW"));

    painter.setPen(QColor(162, 137, 158));
    QFont hintFont(QStringLiteral("Segoe UI"), 8, QFont::Medium);
    painter.setFont(hintFont);
    painter.drawText(QRectF(width() - 280.0, 18.0, 254.0, 18.0),
                     Qt::AlignRight | Qt::AlignVCenter,
                     QStringLiteral("DRAG TO MOVE     SCROLL TO ZOOM"));
}

void TreeCanvas::drawEdges(QPainter& painter) const
{
    for (const NodePosition& parent : nodePositions_)
    {
        if (parent.node->children.empty())
        {
            continue;
        }

        for (const TreeNodeView& child : parent.node->children)
        {
            if (child.keys.empty())
            {
                continue;
            }

            const auto childPositionIndex = positionIndices_.find(&child);
            if (childPositionIndex == positionIndices_.end())
            {
                continue;
            }

            const NodePosition& childPosition = nodePositions_[childPositionIndex->second];
            const double horizontalDirection = childPosition.center.x() - parent.center.x();
            const QPointF start(parent.center.x() + horizontalDirection * 0.10,
                                parent.center.y() + parent.size.height() * parent.scale / 2.0 - 3.0);
            const QPointF finish(childPosition.center.x() - horizontalDirection * 0.06,
                                 childPosition.center.y() -
                                     childPosition.size.height() * childPosition.scale / 2.0 + 3.0);

            QPainterPath edge;
            edge.moveTo(start);
            const double curveHeight = std::max(24.0, (finish.y() - start.y()) * 0.46);
            edge.cubicTo(QPointF(start.x(), start.y() + curveHeight),
                         QPointF(finish.x(), finish.y() - curveHeight), finish);

            painter.save();
            painter.setOpacity(std::min(parent.opacity, childPosition.opacity));
            painter.setBrush(Qt::NoBrush);
            painter.setPen(QPen(QColor(239, 79, 159, 42), 8.0, Qt::SolidLine,
                                Qt::RoundCap, Qt::RoundJoin));
            painter.drawPath(edge);
            painter.setPen(QPen(QColor(218, 112, 166, 190), 2.2, Qt::SolidLine,
                                Qt::RoundCap, Qt::RoundJoin));
            painter.drawPath(edge);
            painter.restore();
        }
    }
}

void TreeCanvas::drawNodes(QPainter& painter) const
{
    for (const NodePosition& position : nodePositions_)
    {
        const QSizeF animatedSize(position.size.width() * position.scale,
                                  position.size.height() * position.scale);
        const QRectF nodeRectangle(position.center.x() - animatedSize.width() / 2.0,
                                   position.center.y() - animatedSize.height() / 2.0,
                                   animatedSize.width(), animatedSize.height());
        const bool multipleKeys = position.node->keys.size() > 1;
        const bool circular = !multipleKeys;

        QPainterPath nodePath;
        if (circular)
        {
            nodePath.addEllipse(nodeRectangle);
        }
        else
        {
            nodePath.addRoundedRect(nodeRectangle, 13.0, 13.0);
        }

        painter.save();
        painter.setOpacity(position.opacity);
        painter.setPen(Qt::NoPen);
        painter.setBrush(QColor(0, 0, 0, 105));
        painter.drawPath(nodePath.translated(0.0, 7.0));
        painter.setBrush(QColor(239, 65, 153, 32));
        painter.drawPath(nodePath.translated(0.0, 2.0));

        QLinearGradient nodeGradient(nodeRectangle.topLeft(), nodeRectangle.bottomRight());
        QColor borderColor;
        QColor textColor;

        if (position.node->color == NodeColor::Red)
        {
            nodeGradient.setColorAt(0.0, QColor(255, 103, 143));
            nodeGradient.setColorAt(1.0, QColor(176, 34, 79));
            borderColor = QColor(255, 160, 190);
            textColor = Qt::white;
        }
        else if (position.node->color == NodeColor::Black)
        {
            nodeGradient.setColorAt(0.0, QColor(49, 39, 53));
            nodeGradient.setColorAt(1.0, QColor(18, 14, 22));
            borderColor = QColor(220, 139, 179);
            textColor = QColor(255, 238, 247);
        }
        else if (position.depth == 0)
        {
            nodeGradient.setColorAt(0.0, QColor(255, 113, 181));
            nodeGradient.setColorAt(1.0, QColor(168, 48, 112));
            borderColor = QColor(255, 167, 207);
            textColor = QColor(255, 250, 253);
        }
        else
        {
            nodeGradient.setColorAt(0.0, QColor(65, 42, 63));
            nodeGradient.setColorAt(1.0, QColor(31, 22, 36));
            borderColor = QColor(173, 91, 139);
            textColor = QColor(255, 231, 244);
        }

        painter.setBrush(nodeGradient);
        painter.setPen(QPen(borderColor, position.depth == 0 ? 2.5 : 1.8));
        painter.drawPath(nodePath);

        if (!multipleKeys)
        {
            painter.setPen(textColor);
            if (!position.node->annotation.empty())
            {
                QFont keyFont(QStringLiteral("Segoe UI"), 12, QFont::Bold);
                painter.setFont(keyFont);
                const QRectF keyRectangle(nodeRectangle.left(), nodeRectangle.top() + 8.0,
                                          nodeRectangle.width(), 34.0);
                painter.drawText(keyRectangle, Qt::AlignCenter,
                                 QString::number(position.node->keys.front()));

                QFont annotationFont(QStringLiteral("Segoe UI"), 9, QFont::DemiBold);
                painter.setFont(annotationFont);
                painter.setPen(QColor(255, 190, 220));
                const QRectF annotationRectangle(nodeRectangle.left() + 4.0,
                    nodeRectangle.top() + 43.0, nodeRectangle.width() - 8.0, 25.0);
                painter.drawText(annotationRectangle, Qt::AlignCenter,
                    QString::fromStdString(position.node->annotation));
            }
            else
            {
                QFont nodeFont(QStringLiteral("Segoe UI"), 12, QFont::Bold);
                painter.setFont(nodeFont);
                painter.drawText(nodeRectangle, Qt::AlignCenter,
                                 QString::number(position.node->keys.front()));
            }
        }
        else
        {
            const double cellWidth = nodeRectangle.width() /
                static_cast<double>(position.node->keys.size());
            QFont nodeFont(QStringLiteral("Segoe UI"), 11, QFont::DemiBold);
            painter.setFont(nodeFont);
            for (std::size_t index = 0; index < position.node->keys.size(); ++index)
            {
                if (index > 0)
                {
                    const double separatorX = nodeRectangle.left() +
                        cellWidth * static_cast<double>(index);
                    painter.setPen(QPen(QColor(255, 177, 211, 105), 1.2));
                    painter.drawLine(QPointF(separatorX, nodeRectangle.top() + 8.0),
                                     QPointF(separatorX, nodeRectangle.bottom() - 8.0));
                }

                const QRectF cellRectangle(
                    nodeRectangle.left() + cellWidth * static_cast<double>(index),
                    nodeRectangle.top(), cellWidth, nodeRectangle.height());
                painter.setPen(textColor);
                painter.drawText(cellRectangle, Qt::AlignCenter,
                                 QString::number(position.node->keys[index]));
            }
        }

        painter.restore();
    }
}

void TreeCanvas::drawRemovedKeys(QPainter& painter) const
{
    for (const RemovedKeyAnimation& removedKey : removedKeyAnimations_)
    {
        const double diameter = 54.0 * removedKey.scale;
        const QRectF rectangle(removedKey.center.x() - diameter / 2.0,
                               removedKey.center.y() - diameter / 2.0,
                               diameter, diameter);

        painter.save();
        painter.setOpacity(removedKey.opacity);
        painter.setPen(QPen(QColor(255, 137, 190), 2.0));
        painter.setBrush(QColor(116, 34, 78, 235));
        painter.drawEllipse(rectangle);
        painter.setPen(QColor(255, 239, 248));
        painter.setFont(QFont(QStringLiteral("Segoe UI"), 10, QFont::Bold));
        painter.drawText(rectangle, Qt::AlignCenter, QString::number(removedKey.key));
        painter.restore();
    }
}

void TreeCanvas::paintEvent(QPaintEvent* event)
{
    Q_UNUSED(event);

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setRenderHint(QPainter::TextAntialiasing, true);
    drawBackground(painter);

    if (root_.keys.empty())
    {
        const QPointF center(width() / 2.0, height() / 2.0 - 8.0);
        painter.setPen(Qt::NoPen);
        painter.setBrush(QColor(231, 69, 150, 18));
        painter.drawEllipse(center, 86.0, 86.0);
        painter.setBrush(QColor(231, 69, 150, 35));
        painter.drawEllipse(center, 64.0, 64.0);

        painter.setPen(QPen(QColor(234, 117, 177), 3.0, Qt::SolidLine, Qt::RoundCap));
        painter.drawLine(center + QPointF(-32.0, 10.0), center + QPointF(0.0, -22.0));
        painter.drawLine(center + QPointF(0.0, -22.0), center + QPointF(32.0, 10.0));
        painter.drawLine(center + QPointF(-32.0, 10.0), center + QPointF(-32.0, 36.0));
        painter.drawLine(center + QPointF(32.0, 10.0), center + QPointF(32.0, 36.0));

        painter.setPen(QPen(QColor(255, 157, 205), 2.0));
        painter.setBrush(QColor(39, 24, 42));
        painter.drawEllipse(center + QPointF(-11.0, -33.0), 11.0, 11.0);
        painter.drawEllipse(center + QPointF(-43.0, 25.0), 11.0, 11.0);
        painter.drawEllipse(center + QPointF(21.0, 25.0), 11.0, 11.0);

        painter.setPen(QColor(255, 218, 237));
        painter.setFont(QFont(QStringLiteral("Segoe UI"), 15, QFont::DemiBold));
        painter.drawText(QRectF(0.0, center.y() + 108.0, width(), 28.0),
                         Qt::AlignCenter, QStringLiteral("Здесь появится ваше дерево"));
        painter.setPen(QColor(185, 151, 174));
        painter.setFont(QFont(QStringLiteral("Segoe UI"), 10));
        painter.drawText(QRectF(0.0, center.y() + 139.0, width(), 22.0),
                         Qt::AlignCenter,
                         QStringLiteral("Введите ключ или добавьте случайные элементы"));

        painter.save();
        painter.translate(pan_);
        painter.scale(zoom_, zoom_);
        drawRemovedKeys(painter);
        painter.restore();
        return;
    }

    painter.save();
    painter.translate(pan_);
    painter.scale(zoom_, zoom_);
    drawEdges(painter);
    drawNodes(painter);
    drawRemovedKeys(painter);
    painter.restore();
}

std::optional<int> TreeCanvas::keyAtPosition(const QPointF& position) const
{
    const QPointF scenePosition = (position - pan_) / zoom_;

    for (auto iterator = nodePositions_.rbegin(); iterator != nodePositions_.rend(); ++iterator)
    {
        if (iterator->opacity < 0.25)
        {
            continue;
        }

        const QSizeF animatedSize(iterator->size.width() * iterator->scale,
                                  iterator->size.height() * iterator->scale);
        const QRectF nodeRectangle(iterator->center.x() - animatedSize.width() / 2.0,
                                   iterator->center.y() - animatedSize.height() / 2.0,
                                   animatedSize.width(), animatedSize.height());
        if (!nodeRectangle.contains(scenePosition))
        {
            continue;
        }

        if (iterator->node->keys.size() == 1)
        {
            return iterator->node->keys.front();
        }

        const double cellWidth = nodeRectangle.width() /
            static_cast<double>(iterator->node->keys.size());
        const double relativePosition = scenePosition.x() - nodeRectangle.left();
        const std::size_t keyIndex = std::min(
            iterator->node->keys.size() - 1,
            static_cast<std::size_t>(relativePosition / cellWidth));
        return iterator->node->keys[keyIndex];
    }

    return std::nullopt;
}

void TreeCanvas::mousePressEvent(QMouseEvent* event)
{
    if (event->button() == Qt::LeftButton)
    {
        pointerPressed_ = true;
        dragging_ = false;
        pressPosition_ = event->position();
        lastMousePosition_ = pressPosition_;
        pressedKey_ = keyAtPosition(pressPosition_);
        event->accept();
        return;
    }
    QWidget::mousePressEvent(event);
}

void TreeCanvas::mouseMoveEvent(QMouseEvent* event)
{
    const QPointF currentPosition = event->position();
    if (pointerPressed_)
    {
        const double movement = std::hypot(currentPosition.x() - pressPosition_.x(),
                                            currentPosition.y() - pressPosition_.y());
        if (!dragging_ && movement >= 5.0)
        {
            dragging_ = true;
            pressedKey_.reset();
            setCursor(Qt::ClosedHandCursor);
        }

        if (dragging_)
        {
            pan_ += currentPosition - lastMousePosition_;
            lastMousePosition_ = currentPosition;
            update();
        }
        event->accept();
        return;
    }

    setCursor(keyAtPosition(currentPosition).has_value()
                  ? Qt::PointingHandCursor
                  : Qt::OpenHandCursor);
    QWidget::mouseMoveEvent(event);
}

void TreeCanvas::mouseReleaseEvent(QMouseEvent* event)
{
    if (event->button() == Qt::LeftButton && pointerPressed_)
    {
        if (!dragging_ && pressedKey_.has_value() && nodeClickHandler_)
        {
            nodeClickHandler_(*pressedKey_);
        }

        pointerPressed_ = false;
        dragging_ = false;
        pressedKey_.reset();
        setCursor(keyAtPosition(event->position()).has_value()
                      ? Qt::PointingHandCursor
                      : Qt::OpenHandCursor);
        event->accept();
        return;
    }
    QWidget::mouseReleaseEvent(event);
}

void TreeCanvas::wheelEvent(QWheelEvent* event)
{
    const QPointF cursorPosition = event->position();
    const QPointF scenePosition = (cursorPosition - pan_) / zoom_;
    const double multiplier = event->angleDelta().y() > 0 ? 1.12 : 1.0 / 1.12;

    zoom_ = std::clamp(zoom_ * multiplier, 0.055, 3.2);
    pan_ = cursorPosition - scenePosition * zoom_;
    update();
    event->accept();
}

void TreeCanvas::resizeEvent(QResizeEvent* event)
{
    QWidget::resizeEvent(event);
    if (event->oldSize().isValid())
    {
        pan_ += QPointF((event->size().width() - event->oldSize().width()) / 2.0,
                        (event->size().height() - event->oldSize().height()) / 2.0);
    }
    else if (hasInitialView_)
    {
        pan_ = QPointF(width() / 2.0, height() / 2.0);
    }
}
