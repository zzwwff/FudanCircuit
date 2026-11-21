#include "app/CanvasItems.h"

#include <QFont>
#include <QPainter>
#include <QPainterPath>
#include <QPen>
#include <QPolygonF>
#include <QStyleOptionGraphicsItem>

#include <cmath>

#include "core/SymbolLibrary.h"

namespace tsim
{
namespace
{
QPen makePen(const QColor& color, qreal width = 2.0)
{
    QPen pen(color);
    pen.setWidthF(width);
    pen.setCapStyle(Qt::RoundCap);
    pen.setJoinStyle(Qt::RoundJoin);
    return pen;
}
} // namespace

ComponentItem::ComponentItem(int componentId, ComponentKind kind, const QString& name,
                             const QString& value, int orientation, bool showName, bool showValue,
                             QGraphicsItem* parent)
    : QGraphicsItem(parent)
    , mComponentId(componentId)
    , mKind(kind)
    , mName(name)
    , mValue(value)
    , mOrientation(orientation)
    , mShowName(showName)
    , mShowValue(showValue)
{
    setFlag(QGraphicsItem::ItemIsSelectable, true);
    setFlag(QGraphicsItem::ItemSendsGeometryChanges, true);
    setZValue(0.0);
}

void ComponentItem::setGhost(bool ghost)
{
    mGhost = ghost;
    setOpacity(ghost ? 0.55 : 1.0);
    update();
}

void ComponentItem::setDisplayText(const QString& name, const QString& value)
{
    mName = name;
    mValue = value;
    update();
}

void ComponentItem::setOrientation(int orientation)
{
    if (mOrientation == orientation)
    {
        return;
    }
    prepareGeometryChange();
    mOrientation = orientation;
    update();
}

void ComponentItem::setRenderFlags(bool showName, bool showValue)
{
    mShowName = showName;
    mShowValue = showValue;
    update();
}

QRectF ComponentItem::boundingRect() const
{
    switch (mKind)
    {
    case ComponentKind::Nmos:
    case ComponentKind::Pmos:
        return QRectF(-48.0, -66.0, 96.0, 138.0);
    case ComponentKind::Resistor:
    case ComponentKind::Capacitor:
    case ComponentKind::Inductor:
        if (mOrientation == 1)
        {
            return QRectF(-40.0, -56.0, 80.0, 120.0);
        }
        return QRectF(-52.0, -34.0, 104.0, 76.0);
    case ComponentKind::Ground:
        return QRectF(-34.0, -24.0, 68.0, 66.0);
    case ComponentKind::Vcc:
        return QRectF(-34.0, -62.0, 68.0, 66.0);
    case ComponentKind::Vdc:
        return QRectF(-40.0, -66.0, 80.0, 142.0);
    }
    return QRectF(-40.0, -40.0, 80.0, 80.0);
}

void ComponentItem::paint(QPainter* painter, const QStyleOptionGraphicsItem*, QWidget*)
{
    painter->setRenderHint(QPainter::Antialiasing, true);

    const QColor color = mGhost ? QColor(150, 150, 150) : QColor(45, 45, 45);

    painter->save();
    if (mOrientation == 1 && SymbolLibrary::isRotatable(mKind))
    {
        painter->rotate(90.0);
    }

    painter->setPen(makePen(color));
    painter->setBrush(Qt::NoBrush);

    switch (mKind)
    {
    case ComponentKind::Nmos:
    case ComponentKind::Pmos:
        paintMosfet(painter, color);
        break;
    case ComponentKind::Resistor:
    case ComponentKind::Capacitor:
    case ComponentKind::Inductor:
        paintPassive(painter, color);
        break;
    case ComponentKind::Ground:
        paintGround(painter, color);
        break;
    case ComponentKind::Vcc:
        paintVcc(painter, color);
        break;
    case ComponentKind::Vdc:
        paintVdc(painter, color);
        break;
    }

    painter->restore();

    const QRectF rect = boundingRect();

    QFont font = painter->font();
    font.setPointSize(9);
    painter->setFont(font);

    if (mShowName)
    {
        painter->setPen(mGhost ? QColor(160, 160, 160) : QColor(30, 30, 30));
        painter->drawText(QRectF(rect.left(), rect.top() + 2.0, rect.width(), 14.0),
                          Qt::AlignCenter, mName);
    }

    if (mShowValue && !mValue.isEmpty())
    {
        painter->setPen(mGhost ? QColor(175, 175, 175) : QColor(140, 140, 140));
        painter->drawText(QRectF(rect.left(), rect.bottom() - 16.0, rect.width(), 14.0),
                          Qt::AlignCenter, mValue);
    }

    if (isSelected() && !mGhost)
    {
        QPen selectionPen(QColor(0, 120, 215));
        selectionPen.setWidth(1);
        selectionPen.setStyle(Qt::DashLine);
        painter->setPen(selectionPen);
        painter->setBrush(Qt::NoBrush);
        painter->drawRect(rect.adjusted(2.0, 2.0, -2.0, -2.0));
    }
}

void ComponentItem::paintMosfet(QPainter* painter, const QColor& color) const
{
    painter->setPen(makePen(color));
    painter->setBrush(Qt::NoBrush);

    if (mKind == ComponentKind::Nmos)
    {
        painter->drawLine(QPointF(-40.0, 0.0), QPointF(-20.0, 0.0));
    }
    else
    {
        painter->drawLine(QPointF(-40.0, 0.0), QPointF(-28.0, 0.0));
        painter->drawEllipse(QPointF(-24.0, 0.0), 4.0, 4.0);
    }

    painter->drawLine(QPointF(-20.0, -18.0), QPointF(-20.0, 18.0));

    QPen channelPen(color);
    channelPen.setWidthF(3.0);
    painter->setPen(channelPen);
    painter->drawLine(QPointF(-8.0, -22.0), QPointF(-8.0, 22.0));
    painter->setPen(makePen(color));

    painter->drawLine(QPointF(20.0, -40.0), QPointF(20.0, -22.0));
    painter->drawLine(QPointF(20.0, -22.0), QPointF(-8.0, -22.0));
    painter->drawLine(QPointF(20.0, 40.0), QPointF(20.0, 22.0));
    painter->drawLine(QPointF(20.0, 22.0), QPointF(-8.0, 22.0));

    const double arrowY = (mKind == ComponentKind::Pmos) ? -22.0 : 22.0;
    QPolygonF arrow;
    if (mKind == ComponentKind::Nmos)
    {
        arrow << QPointF(-8.0, arrowY) << QPointF(0.0, arrowY - 4.0) << QPointF(0.0, arrowY + 4.0);
    }
    else
    {
        arrow << QPointF(-8.0, arrowY) << QPointF(0.0, arrowY + 4.0) << QPointF(0.0, arrowY - 4.0);
    }
    painter->setBrush(color);
    painter->drawPolygon(arrow);
    painter->setBrush(Qt::NoBrush);

    painter->drawEllipse(QPointF(-40.0, 0.0), 2.5, 2.5);
    painter->drawEllipse(QPointF(20.0, -40.0), 2.5, 2.5);
    painter->drawEllipse(QPointF(20.0, 40.0), 2.5, 2.5);
}

void ComponentItem::paintPassive(QPainter* painter, const QColor& color) const
{
    painter->setPen(makePen(color));
    painter->setBrush(Qt::NoBrush);

    if (mKind == ComponentKind::Resistor)
    {
        painter->drawLine(QPointF(-40.0, 0.0), QPointF(-16.0, 0.0));
        painter->drawLine(QPointF(16.0, 0.0), QPointF(40.0, 0.0));

        QPolygonF zigzag;
        zigzag << QPointF(-16.0, 0.0) << QPointF(-12.0, -9.0) << QPointF(-4.0, 9.0)
               << QPointF(4.0, -9.0) << QPointF(12.0, 9.0) << QPointF(16.0, 0.0);
        painter->drawPolyline(zigzag);
    }
    else if (mKind == ComponentKind::Capacitor)
    {
        painter->drawLine(QPointF(-40.0, 0.0), QPointF(-5.0, 0.0));
        painter->drawLine(QPointF(5.0, 0.0), QPointF(40.0, 0.0));
        painter->drawLine(QPointF(-5.0, -14.0), QPointF(-5.0, 14.0));
        painter->drawLine(QPointF(5.0, -14.0), QPointF(5.0, 14.0));
    }
    else
    {
        painter->drawLine(QPointF(-40.0, 0.0), QPointF(-18.0, 0.0));
        painter->drawLine(QPointF(18.0, 0.0), QPointF(40.0, 0.0));

        QPainterPath path;
        path.moveTo(-18.0, 0.0);
        for (int i = 0; i < 3; ++i)
        {
            const double x = -18.0 + i * 12.0;
            path.arcTo(QRectF(x, -7.0, 12.0, 14.0), 180.0, -180.0);
        }
        painter->drawPath(path);
    }

    painter->drawEllipse(QPointF(-40.0, 0.0), 2.5, 2.5);
    painter->drawEllipse(QPointF(40.0, 0.0), 2.5, 2.5);
}

void ComponentItem::paintGround(QPainter* painter, const QColor& color) const
{
    painter->setPen(makePen(color));
    painter->setBrush(Qt::NoBrush);

    painter->drawLine(QPointF(0.0, 0.0), QPointF(0.0, 18.0));
    painter->drawLine(QPointF(-12.0, 18.0), QPointF(12.0, 18.0));
    painter->drawLine(QPointF(-8.0, 24.0), QPointF(8.0, 24.0));
    painter->drawLine(QPointF(-4.0, 30.0), QPointF(4.0, 30.0));
    painter->drawEllipse(QPointF(0.0, 0.0), 2.5, 2.5);
}

void ComponentItem::paintVcc(QPainter* painter, const QColor& color) const
{
    painter->setPen(makePen(color));
    painter->setBrush(Qt::NoBrush);

    painter->drawLine(QPointF(0.0, 0.0), QPointF(0.0, -18.0));
    painter->drawLine(QPointF(-10.0, -18.0), QPointF(10.0, -18.0));
    painter->drawEllipse(QPointF(0.0, 0.0), 2.5, 2.5);
}

void ComponentItem::paintVdc(QPainter* painter, const QColor& color) const
{
    painter->setPen(makePen(color));
    painter->setBrush(Qt::NoBrush);

    painter->drawLine(QPointF(0.0, -40.0), QPointF(0.0, -18.0));
    painter->drawLine(QPointF(0.0, 18.0), QPointF(0.0, 40.0));
    painter->drawEllipse(QPointF(0.0, 0.0), 18.0, 18.0);
    painter->drawEllipse(QPointF(0.0, -40.0), 2.5, 2.5);
    painter->drawEllipse(QPointF(0.0, 40.0), 2.5, 2.5);

    QFont font = painter->font();
    font.setBold(true);
    font.setPointSize(11);
    painter->setFont(font);
    painter->drawText(QRectF(-10.0, -19.0, 20.0, 19.0), Qt::AlignCenter, QStringLiteral("+"));
    painter->drawText(QRectF(-10.0, 0.0, 20.0, 19.0), Qt::AlignCenter, QStringLiteral("-"));
}

QVariant ComponentItem::itemChange(GraphicsItemChange change, const QVariant& value)
{
    if (change == QGraphicsItem::ItemPositionChange)
    {
        const QPointF position = value.toPointF();
        const double snappedX = std::round(position.x() / kGridSize) * kGridSize;
        const double snappedY = std::round(position.y() / kGridSize) * kGridSize;
        return QPointF(snappedX, snappedY);
    }

    return QGraphicsItem::itemChange(change, value);
}

WireItem::WireItem(int wireId, QGraphicsItem* parent)
    : QGraphicsPathItem(parent)
    , mWireId(wireId)
{
    setFlag(QGraphicsItem::ItemIsSelectable, true);
    setZValue(-1.0);
    refreshPen();
}

void WireItem::setPoints(const std::vector<Point>& points)
{
    QPainterPath path;
    if (points.empty())
    {
        setPath(path);
        return;
    }

    path.moveTo(points.front().mX, points.front().mY);
    for (std::size_t i = 1; i < points.size(); ++i)
    {
        path.lineTo(points[i].mX, points[i].mY);
    }
    setPath(path);
}

void WireItem::refreshPen()
{
    QPen pen(isSelected() ? QColor(0, 120, 215) : QColor(0, 140, 70));
    pen.setWidth(2);
    pen.setCapStyle(Qt::RoundCap);
    pen.setJoinStyle(Qt::RoundJoin);
    setPen(pen);
}

QVariant WireItem::itemChange(GraphicsItemChange change, const QVariant& value)
{
    if (change == QGraphicsItem::ItemSelectedHasChanged)
    {
        refreshPen();
    }

    return QGraphicsPathItem::itemChange(change, value);
}

NetLabelItem::NetLabelItem(const QString& text, QGraphicsItem* parent)
    : QGraphicsSimpleTextItem(text, parent)
{
    QFont font = this->font();
    font.setPointSize(9);
    setFont(font);
    setBrush(QColor(110, 110, 110));
    setZValue(2.0);
}

JunctionItem::JunctionItem(const Point& point, QGraphicsItem* parent)
    : QGraphicsEllipseItem(-4.0, -4.0, 8.0, 8.0, parent)
    , mPoint(point)
{
    setPos(point.mX, point.mY);
    setBrush(QColor(0, 110, 60));
    setPen(Qt::NoPen);
    setFlag(QGraphicsItem::ItemIsSelectable, true);
    setZValue(1.0);
}

QVariant JunctionItem::itemChange(GraphicsItemChange change, const QVariant& value)
{
    if (change == QGraphicsItem::ItemSelectedHasChanged)
    {
        setBrush(isSelected() ? QColor(0, 120, 215) : QColor(0, 110, 60));
    }

    return QGraphicsEllipseItem::itemChange(change, value);
}

} // namespace tsim
