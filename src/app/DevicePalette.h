#pragma once

#include <QWidget>

#include "app/EditorTool.h"

class QListWidget;
class QListWidgetItem;

namespace tsim
{

// 器件库：8 种器件 + 导线 + 连接点（橡皮擦只在工具栏）
class DevicePalette : public QWidget
{
    Q_OBJECT

public:
    explicit DevicePalette(QWidget* parent = nullptr);

signals:
    void toolSelected(tsim::EditorTool tool);

private:
    void addItem(const QString& text, EditorTool tool);

    QListWidget* mList = nullptr;
};

} // namespace tsim
