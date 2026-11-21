#include "app/SchematicView.h"

#include <QAction>
#include <QContextMenuEvent>
#include <QCursor>
#include <QGraphicsPathItem>
#include <QGraphicsScene>
#include <QJsonObject>
#include <QJsonValue>
#include <QKeyEvent>
#include <QLineF>
#include <QMenu>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPen>
#include <QWheelEvent>

#include <algorithm>
#include <cmath>

#include "app/CanvasItems.h"
#include "core/SymbolLibrary.h"

namespace tsim
{
namespace
{
bool kindFromString(const QString& text, ComponentKind& kind)
{
    if (text.compare(QStringLiteral("Nmos"), Qt::CaseInsensitive) == 0 ||
        text.compare(QStringLiteral("NMOS"), Qt::CaseInsensitive) == 0)
    {
        kind = ComponentKind::Nmos;
        return true;
    }
    if (text.compare(QStringLiteral("Pmos"), Qt::CaseInsensitive) == 0 ||
        text.compare(QStringLiteral("PMOS"), Qt::CaseInsensitive) == 0)
    {
        kind = ComponentKind::Pmos;
        return true;
    }
    if (text.compare(QStringLiteral("Resistor"), Qt::CaseInsensitive) == 0 ||
        text.compare(QStringLiteral("R"), Qt::CaseInsensitive) == 0)
    {
        kind = ComponentKind::Resistor;
        return true;
    }
    if (text.compare(QStringLiteral("Capacitor"), Qt::CaseInsensitive) == 0 ||
        text.compare(QStringLiteral("C"), Qt::CaseInsensitive) == 0)
    {
        kind = ComponentKind::Capacitor;
        return true;
    }
    if (text.compare(QStringLiteral("Inductor"), Qt::CaseInsensitive) == 0 ||
        text.compare(QStringLiteral("L"), Qt::CaseInsensitive) == 0)
    {
        kind = ComponentKind::Inductor;
        return true;
    }
    if (text.compare(QStringLiteral("Ground"), Qt::CaseInsensitive) == 0 ||
        text.compare(QStringLiteral("GND"), Qt::CaseInsensitive) == 0)
    {
        kind = ComponentKind::Ground;
        return true;
    }
    if (text.compare(QStringLiteral("Vcc"), Qt::CaseInsensitive) == 0 ||
        text.compare(QStringLiteral("VCC"), Qt::CaseInsensitive) == 0)
    {
        kind = ComponentKind::Vcc;
        return true;
    }
    if (text.compare(QStringLiteral("Vdc"), Qt::CaseInsensitive) == 0 ||
        text.compare(QStringLiteral("VDC"), Qt::CaseInsensitive) == 0)
    {
        kind = ComponentKind::Vdc;
        return true;
    }
    return false;
}
} // namespace

SchematicView::SchematicView(QWidget* parent)
    : QGraphicsView(parent)
{
    mScene = new QGraphicsScene(this);
    mScene->setSceneRect(0.0, 0.0, 2000.0, 1400.0);
    setScene(mScene);

    setRenderHint(QPainter::Antialiasing, true);
    setRenderHint(QPainter::TextAntialiasing, true);
    setDragMode(QGraphicsView::NoDrag);
    setTransformationAnchor(QGraphicsView::NoAnchor);
    setViewportUpdateMode(QGraphicsView::SmartViewportUpdate);
    setFocusPolicy(Qt::StrongFocus);
    setMouseTracking(true);
    viewport()->setMouseTracking(true);

    mWirePreview = new QGraphicsPathItem();
    QPen previewPen(QColor(0, 140, 70));
    previewPen.setWidth(1);
    previewPen.setStyle(Qt::DashLine);
    mWirePreview->setPen(previewPen);
    mWirePreview->setZValue(30.0);
    mWirePreview->setVisible(false);
    mScene->addItem(mWirePreview);

    connect(mScene, &QGraphicsScene::selectionChanged, this, &SchematicView::selectionChanged);
}

void SchematicView::setTool(EditorTool tool)
{
    if (tool != EditorTool::Wire && mWireActive)
    {
        cancelWire();
    }

    if (mTool == tool)
    {
        return;
    }

    mTool = tool;

    if (mPlacePreview != nullptr)
    {
        mScene->removeItem(mPlacePreview);
        delete mPlacePreview;
        mPlacePreview = nullptr;
    }

    mPlaceOrientation = 0;

    if (isPlaceTool(tool))
    {
        const ComponentKind kind = componentKindOf(tool);
        mPlacePreview = new ComponentItem(-1, kind,
                                          QString::fromStdString(SymbolLibrary::typeName(kind)),
                                          QString(), mPlaceOrientation, true, false);
        mPlacePreview->setGhost(true);
        mPlacePreview->setFlag(QGraphicsItem::ItemIsSelectable, false);
        mPlacePreview->setAcceptedMouseButtons(Qt::NoButton);
        mPlacePreview->setZValue(30.0);
        mScene->addItem(mPlacePreview);

        const QPoint local = mapFromGlobal(QCursor::pos());
        if (viewport()->rect().contains(local))
        {
            placePreviewAt(mapToScene(local));
        }
        else
        {
            mPlacePreview->setVisible(false);
        }
    }

    setCursor(tool == EditorTool::Select ? Qt::ArrowCursor : Qt::CrossCursor);
    emit toolChanged(mTool);
}

Point SchematicView::toGrid(const QPointF& scenePosition) const
{
    return snapToGrid(Point{ scenePosition.x(), scenePosition.y() });
}

Point SchematicView::clampPlacement(const Point& position) const
{
    Point result = position;
    result.mX = std::clamp(result.mX, 40.0, 1960.0);
    result.mY = std::clamp(result.mY, 60.0, 1340.0);
    return result;
}

QString SchematicView::displayValueOf(const Component& component) const
{
    const auto param = [&component](const char* key) {
        const auto it = component.mParams.find(key);
        return it == component.mParams.end() ? QString() : QString::fromStdString(it->second);
    };

    switch (component.mKind)
    {
    case ComponentKind::Nmos:
    case ComponentKind::Pmos:
        return param("w") + QStringLiteral(" / ") + param("l");
    case ComponentKind::Resistor:
    case ComponentKind::Capacitor:
    case ComponentKind::Inductor:
    case ComponentKind::Vcc:
        return param("value");
    case ComponentKind::Vdc:
        if (param("waveform") == QStringLiteral("SIN"))
        {
            return QStringLiteral("SIN ") + param("va");
        }
        return param("value") + QStringLiteral("V");
    case ComponentKind::Ground:
        break;
    }
    return QString();
}

QGraphicsItem* SchematicView::pickItem(const QPoint& viewPosition) const
{
    const QList<QGraphicsItem*> candidates = items(viewPosition);
    for (QGraphicsItem* item : candidates)
    {
        if ((item->flags() & QGraphicsItem::ItemIsSelectable) != 0)
        {
            return item;
        }
    }
    return nullptr;
}

void SchematicView::selectOnly(QGraphicsItem* item)
{
    if (item == nullptr)
    {
        mScene->clearSelection();
        return;
    }

    mScene->clearSelection();
    item->setSelected(true);
}

ComponentItem* SchematicView::createComponentItem(int componentId)
{
    const Component* component = mDocument.findComponent(componentId);
    if (component == nullptr)
    {
        return nullptr;
    }

    auto* item = new ComponentItem(component->mId, component->mKind,
                                   QString::fromStdString(component->mName),
                                   displayValueOf(*component), component->mOrientation,
                                   component->mShowName, component->mShowValue);
    item->setPos(component->mPosition.mX, component->mPosition.mY);
    mScene->addItem(item);
    return item;
}

ComponentItem* SchematicView::findComponentItem(int componentId) const
{
    const QList<QGraphicsItem*> sceneItems = mScene->items();
    for (QGraphicsItem* item : sceneItems)
    {
        auto* componentItem = dynamic_cast<ComponentItem*>(item);
        if (componentItem != nullptr && componentItem->componentId() == componentId)
        {
            return componentItem;
        }
    }
    return nullptr;
}

WireItem* SchematicView::createWireItem(int wireId)
{
    const Wire* wire = mDocument.findWire(wireId);
    if (wire == nullptr)
    {
        return nullptr;
    }

    auto* item = new WireItem(wireId);
    item->setPoints(wire->mPoints);
    mScene->addItem(item);
    return item;
}

JunctionItem* SchematicView::createJunctionItem(const Point& point)
{
    auto* item = new JunctionItem(point);
    mScene->addItem(item);
    return item;
}

void SchematicView::placePreviewAt(const QPointF& scenePosition)
{
    if (mPlacePreview == nullptr)
    {
        return;
    }

    const Point position = clampPlacement(toGrid(scenePosition));
    mPlacePreview->setPos(position.mX, position.mY);
    mPlacePreview->setVisible(true);
}

void SchematicView::drawBackground(QPainter* painter, const QRectF& rect)
{
    painter->save();
    painter->fillRect(rect, QColor(252, 252, 252));

    if (mShowGrid)
    {
        const int left = static_cast<int>(std::floor(rect.left() / kGridSize)) * kGridSize;
        const int top = static_cast<int>(std::floor(rect.top() / kGridSize)) * kGridSize;
        const int right = static_cast<int>(std::ceil(rect.right() / kGridSize)) * kGridSize;
        const int bottom = static_cast<int>(std::ceil(rect.bottom() / kGridSize)) * kGridSize;

        QPen minorPen(QColor(236, 236, 236));
        minorPen.setWidth(0);
        QPen majorPen(QColor(214, 214, 214));
        majorPen.setWidth(0);

        const int majorStep = kGridSize * 5;

        for (int x = left; x <= right; x += kGridSize)
        {
            painter->setPen((x % majorStep == 0) ? majorPen : minorPen);
            painter->drawLine(QLineF(x, rect.top(), x, rect.bottom()));
        }

        for (int y = top; y <= bottom; y += kGridSize)
        {
            painter->setPen((y % majorStep == 0) ? majorPen : minorPen);
            painter->drawLine(QLineF(rect.left(), y, rect.right(), y));
        }
    }

    QPen borderPen(QColor(200, 200, 200));
    borderPen.setWidth(1);
    painter->setPen(borderPen);
    painter->setBrush(Qt::NoBrush);
    painter->drawRect(mScene->sceneRect());

    painter->restore();
}

void SchematicView::drawForeground(QPainter* painter, const QRectF&)
{
    if (!mSelecting)
    {
        return;
    }

    QPen pen(QColor(0, 120, 215));
    pen.setWidth(0);
    pen.setStyle(Qt::DashLine);
    painter->setPen(pen);
    painter->setBrush(QColor(0, 120, 215, 40));
    painter->drawRect(mSelectionRect.normalized());
}

void SchematicView::mousePressEvent(QMouseEvent* event)
{
    const QPoint viewPosition = event->position().toPoint();
    const QPointF scenePosition = mapToScene(viewPosition);

    if (isPlaceTool(mTool))
    {
        if (event->button() == Qt::LeftButton)
        {
            addComponentAt(clampPlacement(toGrid(scenePosition)));
            event->accept();
            return;
        }
        if (event->button() == Qt::RightButton)
        {
            mIgnoreContextMenu = true;
            setTool(EditorTool::Select);
            event->accept();
            return;
        }
    }

    if (mTool == EditorTool::Junction)
    {
        if (event->button() == Qt::LeftButton)
        {
            toggleJunctionAt(toGrid(scenePosition));
            event->accept();
            return;
        }
        if (event->button() == Qt::RightButton)
        {
            mIgnoreContextMenu = true;
            setTool(EditorTool::Select);
            event->accept();
            return;
        }
    }

    if (mTool == EditorTool::Wire)
    {
        if (event->button() == Qt::LeftButton)
        {
            const Point point = toGrid(scenePosition);
            if (!mWireActive)
            {
                beginWire(point);
            }
            else
            {
                extendWire(point);
            }
            event->accept();
            return;
        }
        if (event->button() == Qt::RightButton)
        {
            mIgnoreContextMenu = true;
            cancelWire();
            setTool(EditorTool::Select);
            event->accept();
            return;
        }
    }

    if (mTool == EditorTool::Eraser)
    {
        if (event->button() == Qt::LeftButton)
        {
            mErasing = true;
            eraseAt(viewPosition);
            event->accept();
            return;
        }
        if (event->button() == Qt::RightButton)
        {
            mIgnoreContextMenu = true;
            setTool(EditorTool::Select);
            event->accept();
            return;
        }
    }

    if (mTool == EditorTool::Select && event->button() == Qt::LeftButton)
    {
        const bool additive =
            (event->modifiers() & (Qt::ControlModifier | Qt::ShiftModifier)) != 0;
        QGraphicsItem* item = pickItem(viewPosition);

        if (item != nullptr)
        {
            if (additive)
            {
                item->setSelected(!item->isSelected());
            }
            else if (!item->isSelected())
            {
                selectOnly(item);
            }

            if (auto* componentItem = dynamic_cast<ComponentItem*>(item))
            {
                if (!additive)
                {
                    beginDrag(componentItem, scenePosition);
                }
            }

            event->accept();
            return;
        }

        if (!additive)
        {
            selectOnly(nullptr);
        }
        beginSelectionBox(scenePosition, additive);
        event->accept();
        return;
    }

    QGraphicsView::mousePressEvent(event);
}

void SchematicView::mouseDoubleClickEvent(QMouseEvent* event)
{
    if (mTool == EditorTool::Wire && mWireActive && event->button() == Qt::LeftButton)
    {
        finishWire();
        event->accept();
        return;
    }

    QGraphicsView::mouseDoubleClickEvent(event);
}

void SchematicView::mouseMoveEvent(QMouseEvent* event)
{
    const QPoint viewPosition = event->position().toPoint();
    const QPointF scenePosition = mapToScene(viewPosition);

    if (isPlaceTool(mTool))
    {
        placePreviewAt(scenePosition);
    }
    else if (mTool == EditorTool::Wire && mWireActive)
    {
        mWireCursor = toGrid(scenePosition);
        updateWirePreview();
    }
    else if (mErasing)
    {
        eraseAt(viewPosition);
    }
    else if (mDragging)
    {
        updateDrag(scenePosition);
    }
    else if (mSelecting)
    {
        updateSelectionBox(scenePosition);
    }

    QGraphicsView::mouseMoveEvent(event);
}

void SchematicView::mouseReleaseEvent(QMouseEvent* event)
{
    if (mDragging)
    {
        finishDrag();
        event->accept();
        return;
    }

    if (mSelecting)
    {
        finishSelectionBox();
        event->accept();
        return;
    }

    if (mErasing)
    {
        mErasing = false;
        event->accept();
        return;
    }

    QGraphicsView::mouseReleaseEvent(event);
}

void SchematicView::keyPressEvent(QKeyEvent* event)
{
    if (event->key() == Qt::Key_Escape)
    {
        setTool(EditorTool::Select);
        event->accept();
        return;
    }

    if (event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter)
    {
        if (mWireActive)
        {
            finishWire();
            event->accept();
            return;
        }
    }

    QGraphicsView::keyPressEvent(event);
}

void SchematicView::wheelEvent(QWheelEvent* event)
{
    if (isPlaceTool(mTool) && mPlacePreview != nullptr &&
        SymbolLibrary::isRotatable(componentKindOf(mTool)))
    {
        mPlaceOrientation = (mPlaceOrientation == 0) ? 1 : 0;
        mPlacePreview->setOrientation(mPlaceOrientation);
        event->accept();
        return;
    }

    QGraphicsView::wheelEvent(event);
}

void SchematicView::contextMenuEvent(QContextMenuEvent* event)
{
    if (mIgnoreContextMenu)
    {
        mIgnoreContextMenu = false;
        event->accept();
        return;
    }

    if (mTool != EditorTool::Select)
    {
        QGraphicsView::contextMenuEvent(event);
        return;
    }

    QGraphicsItem* item = pickItem(event->pos());

    QMenu menu(this);
    QAction* deleteAction = nullptr;
    QAction* rotateAction = nullptr;

    if (item != nullptr)
    {
        deleteAction = menu.addAction(QStringLiteral("删除"));

        if (auto* componentItem = dynamic_cast<ComponentItem*>(item))
        {
            const Component* component = mDocument.findComponent(componentItem->componentId());
            if (component != nullptr && SymbolLibrary::isRotatable(component->mKind))
            {
                rotateAction = menu.addAction(QStringLiteral("旋转 90°"));
            }
        }
    }
    else
    {
        menu.addAction(QStringLiteral("取消选择"));
    }

    QAction* chosen = menu.exec(event->globalPos());
    if (chosen == nullptr)
    {
        return;
    }

    if (chosen == deleteAction && item != nullptr)
    {
        if (removeItem(item))
        {
            refreshLabels();
            refreshJunctions();
            emit documentModified();
            emit selectionChanged();
        }
        return;
    }

    if (chosen == rotateAction && item != nullptr)
    {
        auto* componentItem = dynamic_cast<ComponentItem*>(item);
        if (componentItem != nullptr)
        {
            const Component* component = mDocument.findComponent(componentItem->componentId());
            if (component != nullptr)
            {
                setComponentOrientation(component->mId, component->mOrientation == 0 ? 1 : 0);
            }
        }
        return;
    }

    selectOnly(nullptr);
}

void SchematicView::addComponentAt(const Point& position)
{
    const ComponentKind kind = componentKindOf(mTool);
    const int componentId = mDocument.addComponent(kind, position);
    mDocument.setOrientation(componentId, mPlaceOrientation);

    ComponentItem* item = createComponentItem(componentId);
    if (item == nullptr)
    {
        return;
    }

    selectOnly(item);

    if (mPlacePreview != nullptr)
    {
        mPlacePreview->setVisible(true);
    }

    emit documentModified();
}

void SchematicView::toggleJunctionAt(const Point& position)
{
    if (mDocument.hasJunction(position))
    {
        mDocument.removeJunction(position);
    }
    else
    {
        mDocument.addJunction(position);
    }

    refreshJunctions();
    emit documentModified();
}

void SchematicView::beginWire(const Point& position)
{
    mWireActive = true;
    mWirePoints.clear();
    mWirePoints.push_back(position);
    mWireCursor = position;
    updateWirePreview();
}

void SchematicView::extendWire(const Point& position)
{
    if (!mWireActive)
    {
        return;
    }

    const Point last = mWirePoints.back();
    if (position == last)
    {
        return;
    }

    if (last.mX != position.mX && last.mY != position.mY)
    {
        mWirePoints.push_back(Point{ position.mX, last.mY });
    }
    mWirePoints.push_back(position);
    mWireCursor = position;
    updateWirePreview();
}

void SchematicView::finishWire()
{
    if (!mWireActive)
    {
        return;
    }

    if (mWirePoints.size() >= 2)
    {
        const int wireId = mDocument.addWire(mWirePoints);
        createWireItem(wireId);

        emit documentModified();
    }

    mWirePoints.clear();
    mWireActive = false;
    mWirePreview->setVisible(false);
    mWirePreview->setPath(QPainterPath());
}

void SchematicView::cancelWire()
{
    mWirePoints.clear();
    mWireActive = false;
    mWirePreview->setVisible(false);
    mWirePreview->setPath(QPainterPath());
}

void SchematicView::updateWirePreview()
{
    if (!mWireActive || mWirePoints.empty())
    {
        mWirePreview->setVisible(false);
        return;
    }

    std::vector<Point> points = mWirePoints;
    const Point last = points.back();
    if (last.mX != mWireCursor.mX && last.mY != mWireCursor.mY)
    {
        points.push_back(Point{ mWireCursor.mX, last.mY });
    }
    points.push_back(mWireCursor);

    QPainterPath path;
    path.moveTo(points.front().mX, points.front().mY);
    for (std::size_t i = 1; i < points.size(); ++i)
    {
        path.lineTo(points[i].mX, points[i].mY);
    }

    mWirePreview->setPath(path);
    mWirePreview->setVisible(true);
}

void SchematicView::beginDrag(ComponentItem* item, const QPointF& scenePosition)
{
    if (item == nullptr || item->componentId() < 0)
    {
        return;
    }

    const Component* component = mDocument.findComponent(item->componentId());
    if (component == nullptr)
    {
        return;
    }

    mDragging = true;
    mDragSource = item;
    mDragOffset = QPointF(component->mPosition.mX, component->mPosition.mY) - scenePosition;

    mDragGhost = new ComponentItem(component->mId, component->mKind,
                                   QString::fromStdString(component->mName),
                                   displayValueOf(*component), component->mOrientation,
                                   component->mShowName, component->mShowValue);
    mDragGhost->setGhost(true);
    mDragGhost->setFlag(QGraphicsItem::ItemIsSelectable, false);
    mDragGhost->setAcceptedMouseButtons(Qt::NoButton);
    mDragGhost->setZValue(40.0);
    mDragGhost->setPos(item->pos());
    mScene->addItem(mDragGhost);

    item->setOpacity(0.35);
}

void SchematicView::updateDrag(const QPointF& scenePosition)
{
    if (!mDragging || mDragGhost == nullptr)
    {
        return;
    }

    const QPointF target = scenePosition + mDragOffset;
    const Point snapped = clampPlacement(snapToGrid(Point{ target.x(), target.y() }));
    mDragGhost->setPos(snapped.mX, snapped.mY);
}

void SchematicView::finishDrag()
{
    if (!mDragging)
    {
        return;
    }

    bool changed = false;

    if (mDragSource != nullptr && mDragGhost != nullptr)
    {
        Component* component = mDocument.findComponent(mDragSource->componentId());
        if (component != nullptr)
        {
            const Point target{ mDragGhost->pos().x(), mDragGhost->pos().y() };
            if (target != component->mPosition)
            {
                mDocument.moveComponent(component->mId, target);
                mDragSource->setPos(target.mX, target.mY);
                changed = true;
            }
        }
        mDragSource->setOpacity(1.0);
    }

    if (mDragGhost != nullptr)
    {
        mScene->removeItem(mDragGhost);
        delete mDragGhost;
        mDragGhost = nullptr;
    }

    mDragSource = nullptr;
    mDragging = false;

    if (changed)
    {
        emit documentModified();
        emit selectionChanged();
    }
}

void SchematicView::beginSelectionBox(const QPointF& scenePosition, bool additive)
{
    mSelecting = true;
    mSelectingAdditive = additive;
    mSelectionOrigin = scenePosition;
    mSelectionRect = QRectF(scenePosition, scenePosition);
    viewport()->update();
}

void SchematicView::updateSelectionBox(const QPointF& scenePosition)
{
    if (!mSelecting)
    {
        return;
    }

    mSelectionRect = QRectF(mSelectionOrigin, scenePosition).normalized();
    viewport()->update();
}

void SchematicView::finishSelectionBox()
{
    mSelecting = false;

    const QRectF rect = mSelectionRect.normalized();
    if (rect.width() > 3.0 || rect.height() > 3.0)
    {
        if (!mSelectingAdditive)
        {
            mScene->clearSelection();
        }

        const QList<QGraphicsItem*> hitItems = mScene->items(rect, Qt::IntersectsItemShape);
        for (QGraphicsItem* item : hitItems)
        {
            if ((item->flags() & QGraphicsItem::ItemIsSelectable) != 0)
            {
                item->setSelected(true);
            }
        }
    }

    mSelectionRect = QRectF();
    viewport()->update();
}

void SchematicView::eraseAt(const QPoint& viewPosition)
{
    QGraphicsItem* item = pickItem(viewPosition);
    if (item == nullptr)
    {
        return;
    }

    if (removeItem(item))
    {
        refreshLabels();
        refreshJunctions();
        emit documentModified();
        emit selectionChanged();
    }
}

bool SchematicView::removeItem(QGraphicsItem* item)
{
    if (item == nullptr || (item->flags() & QGraphicsItem::ItemIsSelectable) == 0)
    {
        return false;
    }

    if (auto* componentItem = dynamic_cast<ComponentItem*>(item))
    {
        if (componentItem->componentId() < 0)
        {
            return false;
        }
        mDocument.removeComponent(componentItem->componentId());
    }
    else if (auto* wireItem = dynamic_cast<WireItem*>(item))
    {
        mDocument.removeWire(wireItem->wireId());
    }
    else if (auto* junctionItem = dynamic_cast<JunctionItem*>(item))
    {
        mDocument.removeJunction(junctionItem->junctionPoint());
    }
    else
    {
        return false;
    }

    mScene->removeItem(item);
    delete item;
    return true;
}

void SchematicView::deleteSelection()
{
    const QList<QGraphicsItem*> selected = mScene->selectedItems();

    bool changed = false;
    for (QGraphicsItem* item : selected)
    {
        if (removeItem(item))
        {
            changed = true;
        }
    }

    if (changed)
    {
        refreshLabels();
        refreshJunctions();
        emit documentModified();
        emit selectionChanged();
    }
}

void SchematicView::setNetLabel(int wireId, const QString& name)
{
    mDocument.setNetLabel(wireId, name.toStdString());
    refreshLabels();
    emit documentModified();
}

void SchematicView::setComponentParam(int componentId, const std::string& key,
                                      const std::string& value)
{
    mDocument.setParam(componentId, key, value);

    const Component* component = mDocument.findComponent(componentId);
    if (component == nullptr)
    {
        return;
    }

    if (ComponentItem* item = findComponentItem(componentId))
    {
        item->setDisplayText(QString::fromStdString(component->mName), displayValueOf(*component));
    }

    emit documentModified();
}

void SchematicView::setComponentName(int componentId, const QString& name)
{
    if (name.trimmed().isEmpty())
    {
        return;
    }

    mDocument.setComponentName(componentId, name.trimmed().toStdString());

    const Component* component = mDocument.findComponent(componentId);
    if (component == nullptr)
    {
        return;
    }

    if (ComponentItem* item = findComponentItem(componentId))
    {
        item->setDisplayText(QString::fromStdString(component->mName), displayValueOf(*component));
    }

    emit documentModified();
}

void SchematicView::setComponentPosition(int componentId, const Point& position)
{
    const Point snapped = clampPlacement(snapToGrid(position));
    mDocument.moveComponent(componentId, snapped);

    if (ComponentItem* item = findComponentItem(componentId))
    {
        item->setPos(snapped.mX, snapped.mY);
    }

    emit documentModified();
    emit selectionChanged();
}

void SchematicView::setComponentRenderFlags(int componentId, bool showName, bool showValue)
{
    mDocument.setRenderFlags(componentId, showName, showValue);

    if (ComponentItem* item = findComponentItem(componentId))
    {
        item->setRenderFlags(showName, showValue);
    }

    emit documentModified();
}

void SchematicView::setComponentOrientation(int componentId, int orientation)
{
    const Component* component = mDocument.findComponent(componentId);
    if (component == nullptr || !SymbolLibrary::isRotatable(component->mKind))
    {
        return;
    }

    const int next = (orientation == 1) ? 1 : 0;
    mDocument.setOrientation(componentId, next);

    if (ComponentItem* item = findComponentItem(componentId))
    {
        item->setOrientation(next);
    }

    emit documentModified();
    emit selectionChanged();
}

void SchematicView::refreshLabels()
{
    for (NetLabelItem* item : mLabelItems)
    {
        mScene->removeItem(item);
        delete item;
    }
    mLabelItems.clear();

    for (const NetLabel& label : mDocument.netLabels())
    {
        const Wire* wire = mDocument.findWire(label.mWireId);
        if (wire == nullptr || wire->mPoints.empty())
        {
            continue;
        }

        auto* item = new NetLabelItem(QString::fromStdString(label.mName));
        item->setPos(wire->mPoints.front().mX + 6.0, wire->mPoints.front().mY - 26.0);
        item->setVisible(mShowLabels);
        mScene->addItem(item);
        mLabelItems.push_back(item);
    }
}

void SchematicView::refreshJunctions()
{
    for (JunctionItem* item : mJunctionItems)
    {
        mScene->removeItem(item);
        delete item;
    }
    mJunctionItems.clear();

    for (const Junction& junction : mDocument.junctions())
    {
        mJunctionItems.push_back(createJunctionItem(junction.mPoint));
    }
}

void SchematicView::setShowGrid(bool visible)
{
    mShowGrid = visible;
    viewport()->update();
}

void SchematicView::setShowLabels(bool visible)
{
    mShowLabels = visible;
    for (NetLabelItem* item : mLabelItems)
    {
        item->setVisible(visible);
    }
}

void SchematicView::clearScene()
{
    const QList<QGraphicsItem*> sceneItems = mScene->items();
    for (QGraphicsItem* item : sceneItems)
    {
        if (item == mWirePreview || item == mPlacePreview || item == mDragGhost)
        {
            continue;
        }
        mScene->removeItem(item);
        delete item;
    }

    mLabelItems.clear();
    mJunctionItems.clear();
    mDragSource = nullptr;
    mDragging = false;
    mDocument.clear();
}

void SchematicView::applyActions(const QJsonArray& actions)
{
    bool changed = false;

    for (const QJsonValue& value : actions)
    {
        const QJsonObject action = value.toObject();
        const QString op = action.value(QStringLiteral("op")).toString();
        const double x = action.value(QStringLiteral("x")).toDouble();
        const double y = action.value(QStringLiteral("y")).toDouble();

        if (op == QStringLiteral("clear"))
        {
            clearScene();
            changed = true;
            continue;
        }

        if (op == QStringLiteral("add"))
        {
            ComponentKind kind;
            if (!kindFromString(action.value(QStringLiteral("kind")).toString(), kind))
            {
                continue;
            }

            const Point position = clampPlacement(snapToGrid(Point{ x, y }));
            const int componentId = mDocument.addComponent(kind, position);

            const QString name = action.value(QStringLiteral("name")).toString();
            if (!name.isEmpty())
            {
                mDocument.setComponentName(componentId, name.toStdString());
            }

            const QJsonObject params = action.value(QStringLiteral("params")).toObject();
            for (auto it = params.begin(); it != params.end(); ++it)
            {
                mDocument.setParam(componentId, it.key().toStdString(),
                                   it.value().toString().toStdString());
            }

            const QJsonValue orientation = action.value(QStringLiteral("orientation"));
            if (!orientation.isUndefined())
            {
                mDocument.setOrientation(componentId, orientation.toInt());
            }

            createComponentItem(componentId);
            changed = true;
            continue;
        }

        if (op == QStringLiteral("remove") || op == QStringLiteral("move") ||
            op == QStringLiteral("setParam") || op == QStringLiteral("rotate"))
        {
            Component* component = mDocument.findComponentByName(
                action.value(QStringLiteral("name")).toString().toStdString());
            if (component == nullptr)
            {
                continue;
            }

            if (op == QStringLiteral("remove"))
            {
                if (ComponentItem* item = findComponentItem(component->mId))
                {
                    mScene->removeItem(item);
                    delete item;
                }
                mDocument.removeComponent(component->mId);
            }
            else if (op == QStringLiteral("move"))
            {
                const Point position = clampPlacement(snapToGrid(Point{ x, y }));
                mDocument.moveComponent(component->mId, position);
                if (ComponentItem* item = findComponentItem(component->mId))
                {
                    item->setPos(position.mX, position.mY);
                }
            }
            else if (op == QStringLiteral("setParam"))
            {
                mDocument.setParam(component->mId,
                                   action.value(QStringLiteral("key")).toString().toStdString(),
                                   action.value(QStringLiteral("value")).toString().toStdString());
                if (ComponentItem* item = findComponentItem(component->mId))
                {
                    item->setDisplayText(QString::fromStdString(component->mName),
                                         displayValueOf(*component));
                }
            }
            else
            {
                const int next = (component->mOrientation == 0) ? 1 : 0;
                mDocument.setOrientation(component->mId, next);
                if (ComponentItem* item = findComponentItem(component->mId))
                {
                    item->setOrientation(next);
                }
            }

            changed = true;
            continue;
        }

        if (op == QStringLiteral("addWire"))
        {
            const QJsonArray points = action.value(QStringLiteral("points")).toArray();
            std::vector<Point> wirePoints;
            for (const QJsonValue& pointValue : points)
            {
                const QJsonArray coordinates = pointValue.toArray();
                if (coordinates.size() < 2)
                {
                    continue;
                }
                wirePoints.push_back(snapToGrid(Point{ coordinates.at(0).toDouble(),
                                                       coordinates.at(1).toDouble() }));
            }

            if (wirePoints.size() >= 2)
            {
                const int wireId = mDocument.addWire(wirePoints);
                createWireItem(wireId);
                changed = true;
            }
            continue;
        }

        if (op == QStringLiteral("addJunction"))
        {
            mDocument.addJunction(snapToGrid(Point{ x, y }));
            changed = true;
            continue;
        }
    }

    if (changed)
    {
        refreshLabels();
        refreshJunctions();
        emit documentModified();
        emit selectionChanged();
    }
}

void SchematicView::buildDemoCircuit()
{
    const auto add = [this](ComponentKind kind, const Point& position) {
        const int id = mDocument.addComponent(kind, position);
        createComponentItem(id);
        return id;
    };

    const auto wire = [this](const std::vector<Point>& points) {
        const int id = mDocument.addWire(points);
        createWireItem(id);
        return id;
    };

    // CMOS 反相器：VCC - PMOS - 输出 - NMOS - GND，输入由 VDC 驱动
    add(ComponentKind::Vcc, Point{ 420.0, 140.0 });
    add(ComponentKind::Pmos, Point{ 400.0, 280.0 });
    add(ComponentKind::Nmos, Point{ 400.0, 480.0 });
    add(ComponentKind::Ground, Point{ 420.0, 600.0 });
    add(ComponentKind::Vdc, Point{ 200.0, 380.0 });

    wire({ { 420.0, 140.0 }, { 420.0, 240.0 } });
    wire({ { 420.0, 320.0 }, { 420.0, 440.0 } });
    wire({ { 360.0, 280.0 }, { 360.0, 480.0 } });
    wire({ { 420.0, 520.0 }, { 420.0, 600.0 } });
    wire({ { 200.0, 340.0 }, { 360.0, 340.0 } });
    wire({ { 200.0, 420.0 }, { 200.0, 600.0 } });
    wire({ { 200.0, 600.0 }, { 420.0, 600.0 } });
    const int outputWireId = wire({ { 420.0, 380.0 }, { 560.0, 380.0 } });

    // 输出对地电容（垂直放置，演示滚轮旋转）
    const int capacitorId = add(ComponentKind::Capacitor, Point{ 560.0, 420.0 });
    setComponentOrientation(capacitorId, 1);
    wire({ { 560.0, 460.0 }, { 560.0, 520.0 } });
    add(ComponentKind::Ground, Point{ 560.0, 520.0 });

    mDocument.setNetLabel(outputWireId, "OUT");

    refreshLabels();
    refreshJunctions();
    emit documentModified();
    emit selectionChanged();
}

SelectionInfo SchematicView::selectionInfo() const
{
    SelectionInfo info;

    const QList<QGraphicsItem*> selected = mScene->selectedItems();
    if (selected.size() != 1)
    {
        return info;
    }

    QGraphicsItem* item = selected.first();

    if (auto* componentItem = dynamic_cast<ComponentItem*>(item))
    {
        const Component* component = mDocument.findComponent(componentItem->componentId());
        if (component != nullptr)
        {
            info.mKind = SelectionInfo::Kind::Component;
            info.mComponent = *component;

            const NetTable table = mDocument.buildNetTable();
            for (const Pin& pin : SymbolLibrary::pinsOf(*component))
            {
                std::string netName = QStringLiteral("未连接").toStdString();
                for (const Net& net : table.mNets)
                {
                    for (const Pin& netPin : net.mPins)
                    {
                        if (netPin.mComponentId == pin.mComponentId && netPin.mName == pin.mName)
                        {
                            netName = net.mName;
                            if (net.mPins.size() <= 1)
                            {
                                netName += "（未连接）";
                            }
                        }
                    }
                }
                info.mPinNets.push_back(PinNetInfo{
                    pin.mName, SymbolLibrary::pinLabel(component->mKind, pin.mName), netName });
            }
        }
        return info;
    }

    if (auto* wireItem = dynamic_cast<WireItem*>(item))
    {
        const Wire* wire = mDocument.findWire(wireItem->wireId());
        if (wire != nullptr)
        {
            info.mKind = SelectionInfo::Kind::Wire;
            info.mWire = *wire;

            const NetTable table = mDocument.buildNetTable();
            const Net* net = table.netOfWire(wire->mId);
            if (net != nullptr)
            {
                info.mNetName = net->mName;
            }
            info.mNetLabel = mDocument.netLabelOfWire(wire->mId);
        }
        return info;
    }

    if (auto* junctionItem = dynamic_cast<JunctionItem*>(item))
    {
        info.mKind = SelectionInfo::Kind::Junction;
        info.mJunction = junctionItem->junctionPoint();
    }

    return info;
}

} // namespace tsim
