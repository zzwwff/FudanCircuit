#pragma once

#include <QGraphicsView>
#include <QJsonArray>
#include <QRectF>
#include <string>
#include <vector>

#include "app/EditorTool.h"
#include "core/CoreTypes.h"
#include "core/SchematicDocument.h"

class QContextMenuEvent;
class QGraphicsPathItem;
class QGraphicsScene;
class QKeyEvent;
class QMouseEvent;
class QPainter;
class QWheelEvent;

namespace tsim
{
class ComponentItem;
class JunctionItem;
class NetLabelItem;
class WireItem;

// 当前选中的对象信息，供属性面板使用
struct SelectionInfo
{
    enum class Kind
    {
        None,
        Component,
        Wire,
        Junction
    };

    Kind mKind = Kind::None;
    Component mComponent;
    std::vector<PinNetInfo> mPinNets;
    Wire mWire;
    std::string mNetName;
    std::string mNetLabel;
    Point mJunction;
};

// 画布：网格、放置（带灰色预览、滚轮旋转）、拖动预览、框选、右键菜单、橡皮擦、连接点
class SchematicView : public QGraphicsView
{
    Q_OBJECT

public:
    explicit SchematicView(QWidget* parent = nullptr);

    void setTool(EditorTool tool);
    EditorTool tool() const { return mTool; }

    void setNetLabel(int wireId, const QString& name);
    void setComponentParam(int componentId, const std::string& key, const std::string& value);
    void setComponentName(int componentId, const QString& name);
    void setComponentPosition(int componentId, const Point& position);
    void setComponentRenderFlags(int componentId, bool showName, bool showValue);
    void setComponentOrientation(int componentId, int orientation);

    void deleteSelection();
    void applyActions(const QJsonArray& actions);
    void buildDemoCircuit();

    SelectionInfo selectionInfo() const;

    SchematicDocument& document() { return mDocument; }
    const SchematicDocument& document() const { return mDocument; }

public slots:
    void setShowGrid(bool visible);
    void setShowLabels(bool visible);

signals:
    void toolChanged(tsim::EditorTool tool);
    void selectionChanged();
    void documentModified();

protected:
    void drawBackground(QPainter* painter, const QRectF& rect) override;
    void drawForeground(QPainter* painter, const QRectF& rect) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseDoubleClickEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;
    void wheelEvent(QWheelEvent* event) override;
    void contextMenuEvent(QContextMenuEvent* event) override;

private:
    Point toGrid(const QPointF& scenePosition) const;
    Point clampPlacement(const Point& position) const;
    QString displayValueOf(const Component& component) const;

    QGraphicsItem* pickItem(const QPoint& viewPosition) const;
    void selectOnly(QGraphicsItem* item);

    ComponentItem* createComponentItem(int componentId);
    ComponentItem* findComponentItem(int componentId) const;
    WireItem* createWireItem(int wireId);
    JunctionItem* createJunctionItem(const Point& point);

    void placePreviewAt(const QPointF& scenePosition);
    void addComponentAt(const Point& position);
    void toggleJunctionAt(const Point& position);

    void beginWire(const Point& position);
    void extendWire(const Point& position);
    void finishWire();
    void cancelWire();
    void updateWirePreview();

    void beginDrag(ComponentItem* item, const QPointF& scenePosition);
    void updateDrag(const QPointF& scenePosition);
    void finishDrag();

    void beginSelectionBox(const QPointF& scenePosition, bool additive);
    void updateSelectionBox(const QPointF& scenePosition);
    void finishSelectionBox();

    void eraseAt(const QPoint& viewPosition);
    bool removeItem(QGraphicsItem* item);

    void refreshLabels();
    void refreshJunctions();
    void clearScene();

    SchematicDocument mDocument;
    QGraphicsScene* mScene = nullptr;
    EditorTool mTool = EditorTool::Select;

    ComponentItem* mPlacePreview = nullptr;
    int mPlaceOrientation = 0;
    QGraphicsPathItem* mWirePreview = nullptr;

    bool mWireActive = false;
    std::vector<Point> mWirePoints;
    Point mWireCursor;

    bool mDragging = false;
    ComponentItem* mDragSource = nullptr;
    ComponentItem* mDragGhost = nullptr;
    QPointF mDragOffset;

    bool mSelecting = false;
    bool mSelectingAdditive = false;
    QPointF mSelectionOrigin;
    QRectF mSelectionRect;

    bool mErasing = false;
    bool mIgnoreContextMenu = false;

    std::vector<NetLabelItem*> mLabelItems;
    std::vector<JunctionItem*> mJunctionItems;

    bool mShowGrid = true;
    bool mShowLabels = true;
};

} // namespace tsim
