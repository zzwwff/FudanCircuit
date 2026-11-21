#include "app/PropertyPanel.h"

#include <QCheckBox>
#include <QComboBox>
#include <QFont>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QVBoxLayout>

#include "core/SymbolLibrary.h"

namespace tsim
{

PropertyPanel::PropertyPanel(QWidget* parent)
    : QWidget(parent)
{
    mLayout = new QVBoxLayout(this);
    mLayout->setContentsMargins(8, 8, 8, 8);

    auto* title = new QLabel(QStringLiteral("属性"), this);
    QFont titleFont = title->font();
    titleFont.setBold(true);
    title->setFont(titleFont);
    mLayout->addWidget(title);

    mHintLabel = new QLabel(QStringLiteral("在画布上选择一个器件或导线"), this);
    mHintLabel->setStyleSheet(QStringLiteral("color: #888888;"));
    mHintLabel->setWordWrap(true);
    mLayout->addWidget(mHintLabel);

    mLayout->addStretch();

    clear();
}

void PropertyPanel::rebuild()
{
    if (mFormContainer != nullptr)
    {
        mLayout->removeWidget(mFormContainer);
        delete mFormContainer;
        mFormContainer = nullptr;
        mForm = nullptr;
    }

    mFormContainer = new QWidget(this);
    mForm = new QFormLayout(mFormContainer);
    mForm->setContentsMargins(0, 0, 0, 0);
    mForm->setLabelAlignment(Qt::AlignRight);
    mForm->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
    mLayout->insertWidget(1, mFormContainer);
}

void PropertyPanel::addSection(const QString& title)
{
    auto* label = new QLabel(title, mFormContainer);
    QFont font = label->font();
    font.setBold(true);
    label->setFont(font);
    label->setStyleSheet(QStringLiteral("color: #2c3e50; margin-top: 6px;"));
    mForm->addRow(label);
}

void PropertyPanel::addReadOnlyRow(const QString& label, const QString& value)
{
    auto* valueLabel = new QLabel(value, mFormContainer);
    valueLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);
    mForm->addRow(label, valueLabel);
}

void PropertyPanel::addEditRow(const QString& label, const QString& value,
                               const std::function<void(const QString&)>& onChanged)
{
    auto* edit = new QLineEdit(value, mFormContainer);
    mForm->addRow(label, edit);

    connect(edit, &QLineEdit::editingFinished, this, [edit, value, onChanged]() {
        const QString text = edit->text().trimmed();
        if (!text.isEmpty() && text != value && onChanged)
        {
            onChanged(text);
        }
    });
}

void PropertyPanel::addChoiceRow(const QString& label, const QStringList& choices,
                                 const QString& value,
                                 const std::function<void(const QString&)>& onChanged)
{
    auto* combo = new QComboBox(mFormContainer);
    combo->addItems(choices);
    combo->setCurrentText(value);
    mForm->addRow(label, combo);

    connect(combo, &QComboBox::currentTextChanged, this, [onChanged](const QString& text) {
        if (onChanged)
        {
            onChanged(text);
        }
    });
}

void PropertyPanel::showComponent(const Component& component,
                                  const std::vector<PinNetInfo>& pinNets)
{
    rebuild();
    mHintLabel->setVisible(false);

    const int componentId = component.mId;

    // ---- 器件属性 ----
    addSection(QStringLiteral("%1 属性").arg(QString::fromStdString(
        SymbolLibrary::typeName(component.mKind))));

    for (const ParamDefinition& definition : SymbolLibrary::paramSchema(component.mKind))
    {
        const auto it = component.mParams.find(definition.mKey);
        const QString value = (it == component.mParams.end())
                                  ? QString::fromStdString(definition.mDefaultValue)
                                  : QString::fromStdString(it->second);
        const QString label = QString::fromStdString(definition.mLabel);
        const QString key = QString::fromStdString(definition.mKey);

        if (definition.mKey == "waveform")
        {
            addChoiceRow(label, QStringList{ QStringLiteral("DC"), QStringLiteral("SIN") }, value,
                         [this, componentId, key](const QString& text) {
                             emit paramEdited(componentId, key, text);
                         });
        }
        else
        {
            addEditRow(label, value, [this, componentId, key](const QString& text) {
                emit paramEdited(componentId, key, text);
            });
        }
    }

    // ---- 通用属性 ----
    addSection(QStringLiteral("通用属性"));

    auto* nameEdit = new QLineEdit(QString::fromStdString(component.mName), mFormContainer);
    mForm->addRow(QStringLiteral("名称"), nameEdit);
    connect(nameEdit, &QLineEdit::editingFinished, this,
            [this, componentId, nameEdit, name = QString::fromStdString(component.mName)]() {
                const QString text = nameEdit->text().trimmed();
                if (!text.isEmpty() && text != name)
                {
                    emit nameEdited(componentId, text);
                }
            });

    auto* positionWidget = new QWidget(mFormContainer);
    auto* positionLayout = new QHBoxLayout(positionWidget);
    positionLayout->setContentsMargins(0, 0, 0, 0);
    auto* xEdit = new QLineEdit(QString::number(component.mPosition.mX, 'f', 0), positionWidget);
    auto* yEdit = new QLineEdit(QString::number(component.mPosition.mY, 'f', 0), positionWidget);
    xEdit->setMaximumWidth(70);
    yEdit->setMaximumWidth(70);
    positionLayout->addWidget(new QLabel(QStringLiteral("X"), positionWidget));
    positionLayout->addWidget(xEdit);
    positionLayout->addWidget(new QLabel(QStringLiteral("Y"), positionWidget));
    positionLayout->addWidget(yEdit);
    positionLayout->addStretch();
    mForm->addRow(QStringLiteral("位置"), positionWidget);

    connect(xEdit, &QLineEdit::editingFinished, this,
            [this, componentId, xEdit, yEdit]() {
                emit positionEdited(componentId, xEdit->text().toInt(), yEdit->text().toInt());
            });
    connect(yEdit, &QLineEdit::editingFinished, this,
            [this, componentId, xEdit, yEdit]() {
                emit positionEdited(componentId, xEdit->text().toInt(), yEdit->text().toInt());
            });

    auto* renderWidget = new QWidget(mFormContainer);
    auto* renderLayout = new QVBoxLayout(renderWidget);
    renderLayout->setContentsMargins(0, 0, 0, 0);
    auto* showNameCheck = new QCheckBox(QStringLiteral("渲染名称（黑，器件上方）"), renderWidget);
    showNameCheck->setChecked(component.mShowName);
    auto* showValueCheck = new QCheckBox(QStringLiteral("渲染参数（灰，器件下方）"), renderWidget);
    showValueCheck->setChecked(component.mShowValue);
    renderLayout->addWidget(showNameCheck);
    renderLayout->addWidget(showValueCheck);
    mForm->addRow(QStringLiteral("显示"), renderWidget);

    connect(showNameCheck, &QCheckBox::toggled, this,
            [this, componentId, showValueCheck](bool checked) {
                emit renderFlagsChanged(componentId, checked, showValueCheck->isChecked());
            });
    connect(showValueCheck, &QCheckBox::toggled, this,
            [this, componentId, showNameCheck](bool checked) {
                emit renderFlagsChanged(componentId, showNameCheck->isChecked(), checked);
            });

    // ---- 引脚 ----
    if (!pinNets.empty())
    {
        addSection(QStringLiteral("引脚连接"));
        for (const PinNetInfo& pinNet : pinNets)
        {
            addReadOnlyRow(QString::fromStdString(pinNet.mPinLabel),
                           QString::fromStdString(pinNet.mNetName));
        }
    }
}

void PropertyPanel::showWire(const Wire& wire, const std::string& netName,
                             const std::string& netLabel)
{
    rebuild();
    mHintLabel->setVisible(false);

    addSection(QStringLiteral("导线属性"));

    mWireId = wire.mId;
    addReadOnlyRow(QStringLiteral("网络"),
                   netName.empty() ? QStringLiteral("-") : QString::fromStdString(netName));

    mLastLabel = QString::fromStdString(netLabel);

    auto* edit = new QLineEdit(mLastLabel, mFormContainer);
    edit->setPlaceholderText(QStringLiteral("如 OUT，回车生效"));
    mForm->addRow(QStringLiteral("网络标签"), edit);

    connect(edit, &QLineEdit::editingFinished, this, [this, edit]() {
        const QString text = edit->text().trimmed();
        if (text == mLastLabel)
        {
            return;
        }
        mLastLabel = text;
        emit netLabelEdited(mWireId, text);
    });
}

void PropertyPanel::showJunction(const Point& point)
{
    rebuild();
    mHintLabel->setVisible(false);

    addSection(QStringLiteral("连接点"));
    addReadOnlyRow(QStringLiteral("位置"),
                   QStringLiteral("(%1, %2)")
                       .arg(point.mX, 0, 'f', 0)
                       .arg(point.mY, 0, 'f', 0));
    addReadOnlyRow(QStringLiteral("说明"),
                   QStringLiteral("把穿过此点的导线连成一个网络"));
}

void PropertyPanel::clear()
{
    rebuild();
    mHintLabel->setVisible(true);
}

} // namespace tsim
