#pragma once

#include <QGraphicsEllipseItem>
#include <QGraphicsItem>
#include <QGraphicsPathItem>
#include <QGraphicsSimpleTextItem>
#include <QRectF>
#include <QString>
#include <QVariant>
#include <vector>

#include "core/CoreTypes.h"

namespace tsim
{

// 器件图元：按类型画不同的符号，支持水平 / 垂直朝向
class ComponentItem : public QGraphicsItem
{
public:
    ComponentItem(int componentId, ComponentKind kind, const QString& name, const QString& value,
                  int orientation, bool showName, bool showValue,
                  QGraphicsItem* parent = nullptr);

    int componentId() const { return mComponentId; }

    void setGhost(bool ghost);
    void setDisplayText(const QString& name, const QString& value);
    void setOrientation(int orientation);
    void setRenderFlags(bool showName, bool showValue);

    QRectF boundingRect() const override;
    void paint(QPainter* painter, const QStyleOptionGraphicsItem* option, QWidget* widget) override;

protected:
    QVariant itemChange(GraphicsItemChange change, const QVariant& value) override;

private:
    void paintMosfet(QPainter* painter, const QColor& color) const;
    void paintPassive(QPainter* painter, const QColor& color) const;
    void paintGround(QPainter* painter, const QColor& color) const;
    void paintVcc(QPainter* painter, const QColor& color) const;
    void paintVdc(QPainter* painter, const QColor& color) const;

    int mComponentId;
    ComponentKind mKind;
    QString mName;
    QString mValue;
    int mOrientation = 0;
    bool mShowName = true;
    bool mShowValue = true;
    bool mGhost = false;
};

// 导线图元：正交折线
class WireItem : public QGraphicsPathItem
{
public:
    explicit WireItem(int wireId, QGraphicsItem* parent = nullptr);

    int wireId() const { return mWireId; }
    void setPoints(const std::vector<Point>& points);

protected:
    QVariant itemChange(GraphicsItemChange change, const QVariant& value) override;

private:
    void refreshPen();

    int mWireId;
};

// 网络标签图元
class NetLabelItem : public QGraphicsSimpleTextItem
{
public:
    explicit NetLabelItem(const QString& text, QGraphicsItem* parent = nullptr);
};

// 连接点图元
class JunctionItem : public QGraphicsEllipseItem
{
public:
    explicit JunctionItem(const Point& point, QGraphicsItem* parent = nullptr);

    Point junctionPoint() const { return mPoint; }

protected:
    QVariant itemChange(GraphicsItemChange change, const QVariant& value) override;

private:
    Point mPoint;
};

} // namespace tsim
