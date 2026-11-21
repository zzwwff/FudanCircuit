#include "app/DevicePalette.h"

#include <QFont>
#include <QLabel>
#include <QListWidget>
#include <QSize>
#include <QVBoxLayout>

namespace tsim
{

DevicePalette::DevicePalette(QWidget* parent)
    : QWidget(parent)
{
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(8, 8, 8, 8);

    auto* title = new QLabel(QStringLiteral("器件库"), this);
    QFont titleFont = title->font();
    titleFont.setBold(true);
    title->setFont(titleFont);
    layout->addWidget(title);

    mList = new QListWidget(this);
    mList->setAlternatingRowColors(true);
    addItem(QStringLiteral("NMOS    N 沟道 MOSFET"), EditorTool::PlaceNmos);
    addItem(QStringLiteral("PMOS    P 沟道 MOSFET"), EditorTool::PlacePmos);
    addItem(QStringLiteral("R       电阻（可旋转）"), EditorTool::PlaceResistor);
    addItem(QStringLiteral("C       电容（可旋转）"), EditorTool::PlaceCapacitor);
    addItem(QStringLiteral("L       电感（可旋转）"), EditorTool::PlaceInductor);
    addItem(QStringLiteral("GND     地"), EditorTool::PlaceGround);
    addItem(QStringLiteral("VCC     电源"), EditorTool::PlaceVcc);
    addItem(QStringLiteral("VDC     电压源"), EditorTool::PlaceVdc);
    addItem(QStringLiteral("导线    (W)"), EditorTool::Wire);
    addItem(QStringLiteral("连接点  把交叉的线连起来"), EditorTool::Junction);
    layout->addWidget(mList, 1);

    auto* hint = new QLabel(QStringLiteral("点一下器件，再到画布上点一下放置；滚轮可旋转 R/C/L"), this);
    hint->setStyleSheet(QStringLiteral("color: #888888;"));
    hint->setWordWrap(true);
    layout->addWidget(hint);

    connect(mList, &QListWidget::itemClicked, this, [this](QListWidgetItem* item) {
        const auto tool = static_cast<EditorTool>(item->data(Qt::UserRole).toInt());
        emit toolSelected(tool);
    });
}

void DevicePalette::addItem(const QString& text, EditorTool tool)
{
    auto* item = new QListWidgetItem(text, mList);
    item->setData(Qt::UserRole, static_cast<int>(tool));
    item->setSizeHint(QSize(0, 32));
}

} // namespace tsim
