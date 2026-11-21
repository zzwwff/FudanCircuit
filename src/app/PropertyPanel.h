#pragma once

#include <QString>
#include <QStringList>
#include <QWidget>
#include <functional>
#include <vector>

#include "core/CoreTypes.h"

class QCheckBox;
class QFormLayout;
class QLabel;
class QLineEdit;
class QVBoxLayout;

namespace tsim
{

// 属性面板：按器件类型动态生成表单（器件属性 / 通用属性 / 引脚）
class PropertyPanel : public QWidget
{
    Q_OBJECT

public:
    explicit PropertyPanel(QWidget* parent = nullptr);

    void showComponent(const Component& component, const std::vector<PinNetInfo>& pinNets);
    void showWire(const Wire& wire, const std::string& netName, const std::string& netLabel);
    void showJunction(const Point& point);
    void clear();

signals:
    void paramEdited(int componentId, const QString& key, const QString& value);
    void netLabelEdited(int wireId, const QString& name);
    void nameEdited(int componentId, const QString& name);
    void positionEdited(int componentId, int x, int y);
    void renderFlagsChanged(int componentId, bool showName, bool showValue);

private:
    void rebuild();
    void addSection(const QString& title);
    void addReadOnlyRow(const QString& label, const QString& value);
    void addEditRow(const QString& label, const QString& value,
                    const std::function<void(const QString&)>& onChanged);
    void addChoiceRow(const QString& label, const QStringList& choices, const QString& value,
                      const std::function<void(const QString&)>& onChanged);

    QVBoxLayout* mLayout = nullptr;
    QWidget* mFormContainer = nullptr;
    QFormLayout* mForm = nullptr;
    QLabel* mHintLabel = nullptr;

    int mWireId = -1;
    QString mLastLabel;
};

} // namespace tsim
