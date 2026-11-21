#include "app/MainWindow.h"

#include <QAction>
#include <QActionGroup>
#include <QApplication>
#include <QCheckBox>
#include <QClipboard>
#include <QDialog>
#include <QDockWidget>
#include <QFont>
#include <QHBoxLayout>
#include <QLabel>
#include <QMenuBar>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSplitter>
#include <QStatusBar>
#include <QTimer>
#include <QToolBar>
#include <QVBoxLayout>

#include "app/AgentPanel.h"
#include "app/DevicePalette.h"
#include "app/PropertyPanel.h"
#include "app/SchematicView.h"
#include "core/CoreTypes.h"
#include "core/SchematicDocument.h"
#include "core/SymbolLibrary.h"

namespace tsim
{

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent)
{
    setWindowTitle(QStringLiteral("FudanCircuit · 晶体管级电路仿真器（前端 v0.3）"));
    resize(1480, 920);
    setMinimumSize(1100, 700);

    mView = new SchematicView(this);
    setCentralWidget(mView);

    createActions();
    createMenus();
    createToolBar();
    createDocks();
    createStatusBar();

    connect(mView, &SchematicView::toolChanged, this, &MainWindow::onToolChanged);
    connect(mView, &SchematicView::selectionChanged, this, &MainWindow::onSelectionChanged);
    connect(mView, &SchematicView::documentModified, this, &MainWindow::onDocumentModified);

    onToolChanged(EditorTool::Select);
    updateStatus();
    updatePropertyPanel();

    mView->setFocus();
}

void MainWindow::buildDemoCircuit()
{
    mView->buildDemoCircuit();
    updateStatus();
    updatePropertyPanel();
}

void MainWindow::createActions()
{
    mSelectAction = new QAction(QStringLiteral("选择"), this);
    mSelectAction->setShortcut(QKeySequence(QStringLiteral("Esc")));
    mSelectAction->setCheckable(true);
    mSelectAction->setChecked(true);
    mSelectAction->setStatusTip(QStringLiteral("选择、框选、拖动"));
    connect(mSelectAction, &QAction::triggered, this, [this]() {
        mView->setTool(EditorTool::Select);
    });

    mWireAction = new QAction(QStringLiteral("导线 (W)"), this);
    mWireAction->setShortcut(QKeySequence(QStringLiteral("W")));
    mWireAction->setCheckable(true);
    mWireAction->setStatusTip(QStringLiteral("画导线：左键加点，双击或回车结束"));
    connect(mWireAction, &QAction::triggered, this, [this]() {
        mView->setTool(EditorTool::Wire);
    });

    mEraserAction = new QAction(QStringLiteral("橡皮擦 (E)"), this);
    mEraserAction->setShortcut(QKeySequence(QStringLiteral("E")));
    mEraserAction->setCheckable(true);
    mEraserAction->setStatusTip(QStringLiteral("按住左键划过要删除的器件或导线"));
    connect(mEraserAction, &QAction::triggered, this, [this]() {
        mView->setTool(EditorTool::Eraser);
    });

    auto* toolGroup = new QActionGroup(this);
    toolGroup->setExclusive(true);
    toolGroup->addAction(mSelectAction);
    toolGroup->addAction(mWireAction);
    toolGroup->addAction(mEraserAction);

    mDeleteAction = new QAction(QStringLiteral("删除"), this);
    mDeleteAction->setShortcut(QKeySequence(QKeySequence::Delete));
    mDeleteAction->setStatusTip(QStringLiteral("删除选中对象"));
    connect(mDeleteAction, &QAction::triggered, this, &MainWindow::removeSelected);

    mNetlistAction = new QAction(QStringLiteral("生成网表"), this);
    mNetlistAction->setStatusTip(QStringLiteral("根据当前原理图生成网表"));
    connect(mNetlistAction, &QAction::triggered, this, &MainWindow::generateNetlist);
}

void MainWindow::createMenus()
{
    auto* fileMenu = menuBar()->addMenu(QStringLiteral("文件(&F)"));
    auto* quitAction = fileMenu->addAction(QStringLiteral("退出(&X)"));
    connect(quitAction, &QAction::triggered, this, &QWidget::close);

    auto* editMenu = menuBar()->addMenu(QStringLiteral("编辑(&E)"));
    editMenu->addAction(mSelectAction);
    editMenu->addAction(mWireAction);
    editMenu->addAction(mEraserAction);
    editMenu->addSeparator();
    editMenu->addAction(mDeleteAction);

    auto* simMenu = menuBar()->addMenu(QStringLiteral("仿真(&S)"));
    simMenu->addAction(mNetlistAction);

    auto* helpMenu = menuBar()->addMenu(QStringLiteral("帮助(&H)"));
    auto* aboutAction = helpMenu->addAction(QStringLiteral("关于(&A)"));
    connect(aboutAction, &QAction::triggered, this, &MainWindow::showAbout);
}

void MainWindow::createToolBar()
{
    auto* toolBar = addToolBar(QStringLiteral("主工具栏"));
    toolBar->setObjectName(QStringLiteral("mainToolBar"));
    toolBar->setMovable(false);
    toolBar->addAction(mSelectAction);
    toolBar->addAction(mWireAction);
    toolBar->addAction(mEraserAction);
    toolBar->addSeparator();
    toolBar->addAction(mDeleteAction);
    toolBar->addSeparator();
    toolBar->addAction(mNetlistAction);
}

void MainWindow::createDocks()
{
    mPalette = new DevicePalette(this);
    mPropertyPanel = new PropertyPanel(this);

    auto* leftSplitter = new QSplitter(Qt::Vertical, this);
    leftSplitter->addWidget(mPalette);
    leftSplitter->addWidget(mPropertyPanel);
    leftSplitter->setStretchFactor(0, 1);
    leftSplitter->setStretchFactor(1, 2);
    leftSplitter->setSizes(QList<int>{ 340, 380 });

    auto* leftDock = new QDockWidget(QStringLiteral("器件 / 属性"), this);
    leftDock->setObjectName(QStringLiteral("leftDock"));
    leftDock->setWidget(leftSplitter);
    leftDock->setMinimumWidth(260);
    addDockWidget(Qt::LeftDockWidgetArea, leftDock);

    auto* displayWidget = new QWidget(this);
    auto* displayLayout = new QVBoxLayout(displayWidget);
    displayLayout->setContentsMargins(8, 8, 8, 8);

    auto* displayTitle = new QLabel(QStringLiteral("显示选项"), displayWidget);
    QFont displayFont = displayTitle->font();
    displayFont.setBold(true);
    displayTitle->setFont(displayFont);
    displayLayout->addWidget(displayTitle);

    auto* gridCheck = new QCheckBox(QStringLiteral("显示网格"), displayWidget);
    gridCheck->setChecked(true);
    auto* labelCheck = new QCheckBox(QStringLiteral("显示网络标签"), displayWidget);
    labelCheck->setChecked(true);
    displayLayout->addWidget(gridCheck);
    displayLayout->addWidget(labelCheck);
    displayLayout->addStretch();

    mAgentPanel = new AgentPanel(this);

    auto* rightSplitter = new QSplitter(Qt::Vertical, this);
    rightSplitter->addWidget(displayWidget);
    rightSplitter->addWidget(mAgentPanel);
    rightSplitter->setStretchFactor(0, 0);
    rightSplitter->setStretchFactor(1, 1);
    rightSplitter->setSizes(QList<int>{ 120, 640 });

    auto* rightDock = new QDockWidget(QStringLiteral("显示 / Agent"), this);
    rightDock->setObjectName(QStringLiteral("rightDock"));
    rightDock->setWidget(rightSplitter);
    rightDock->setMinimumWidth(310);
    addDockWidget(Qt::RightDockWidgetArea, rightDock);

    connect(gridCheck, &QCheckBox::toggled, mView, &SchematicView::setShowGrid);
    connect(labelCheck, &QCheckBox::toggled, mView, &SchematicView::setShowLabels);
    connect(mPalette, &DevicePalette::toolSelected, this, &MainWindow::onToolSelected);
    connect(mPropertyPanel, &PropertyPanel::paramEdited, this, &MainWindow::onParamEdited);
    connect(mPropertyPanel, &PropertyPanel::nameEdited, this, &MainWindow::onNameEdited);
    connect(mPropertyPanel, &PropertyPanel::positionEdited, this, &MainWindow::onPositionEdited);
    connect(mPropertyPanel, &PropertyPanel::renderFlagsChanged, this,
            &MainWindow::onRenderFlagsChanged);
    connect(mPropertyPanel, &PropertyPanel::netLabelEdited, this, &MainWindow::onNetLabelEdited);
    connect(mAgentPanel, &AgentPanel::actionsRequested, this, &MainWindow::onActionsRequested);
}

void MainWindow::createStatusBar()
{
    mModeLabel = new QLabel(QStringLiteral("模式：选择"), this);
    mCountLabel = new QLabel(this);
    statusBar()->addWidget(mModeLabel);
    statusBar()->addPermanentWidget(mCountLabel);
}

void MainWindow::onToolSelected(EditorTool tool)
{
    mView->setTool(tool);
}

void MainWindow::onToolChanged(EditorTool tool)
{
    mSelectAction->setChecked(tool == EditorTool::Select);
    mWireAction->setChecked(tool == EditorTool::Wire);
    mEraserAction->setChecked(tool == EditorTool::Eraser);

    if (isPlaceTool(tool))
    {
        QString hint = QStringLiteral("模式：放置器件（移动鼠标看灰色预览，左键放置）");
        const ComponentKind kind = componentKindOf(tool);
        if (SymbolLibrary::isRotatable(kind))
        {
            hint += QStringLiteral("，滚轮旋转");
        }
        mModeLabel->setText(hint);
        return;
    }

    switch (tool)
    {
    case EditorTool::Select:
        mModeLabel->setText(QStringLiteral("模式：选择（拖动器件看灰色预览，空白处框选）"));
        break;
    case EditorTool::Wire:
        mModeLabel->setText(QStringLiteral("模式：导线（左键加点，双击 / 回车结束，Esc 取消）"));
        break;
    case EditorTool::Junction:
        mModeLabel->setText(QStringLiteral("模式：连接点（点击交叉处连接 / 再次点击取消）"));
        break;
    case EditorTool::Eraser:
        mModeLabel->setText(QStringLiteral("模式：橡皮擦（按住左键划过要删除的对象）"));
        break;
    default:
        mModeLabel->setText(QStringLiteral("模式：选择"));
        break;
    }
}

void MainWindow::onSelectionChanged()
{
    updatePropertyPanel();
}

void MainWindow::onDocumentModified()
{
    updateStatus();
    schedulePropertyRefresh();

    if (mAgentPanel != nullptr)
    {
        mAgentPanel->setNetlist(QString::fromStdString(mView->document().generateNetlist()));
    }
}

void MainWindow::schedulePropertyRefresh()
{
    if (mRefreshPending)
    {
        return;
    }

    mRefreshPending = true;
    QTimer::singleShot(0, this, [this]() {
        mRefreshPending = false;
        updatePropertyPanel();
    });
}

void MainWindow::onParamEdited(int componentId, const QString& key, const QString& value)
{
    mView->setComponentParam(componentId, key.toStdString(), value.toStdString());
}

void MainWindow::onNameEdited(int componentId, const QString& name)
{
    mView->setComponentName(componentId, name);
}

void MainWindow::onPositionEdited(int componentId, int x, int y)
{
    mView->setComponentPosition(componentId, Point{ static_cast<double>(x),
                                                    static_cast<double>(y) });
}

void MainWindow::onRenderFlagsChanged(int componentId, bool showName, bool showValue)
{
    mView->setComponentRenderFlags(componentId, showName, showValue);
}

void MainWindow::onNetLabelEdited(int wireId, const QString& name)
{
    mView->setNetLabel(wireId, name);
}

void MainWindow::onActionsRequested(const QJsonArray& actions)
{
    mView->applyActions(actions);
    updateStatus();
    updatePropertyPanel();
    statusBar()->showMessage(
        QStringLiteral("已应用 AI 返回的 %1 条改图指令").arg(actions.size()), 4000);
}

void MainWindow::removeSelected()
{
    mView->deleteSelection();
}

void MainWindow::updateStatus()
{
    const SchematicDocument& document = mView->document();
    const NetTable table = document.buildNetTable();

    mCountLabel->setText(QStringLiteral("器件 %1 ｜ 导线 %2 ｜ 连接点 %3 ｜ 网络 %4")
                             .arg(static_cast<int>(document.components().size()))
                             .arg(static_cast<int>(document.wires().size()))
                             .arg(static_cast<int>(document.junctions().size()))
                             .arg(static_cast<int>(table.mNets.size())));
}

void MainWindow::updatePropertyPanel()
{
    const SelectionInfo info = mView->selectionInfo();

    switch (info.mKind)
    {
    case SelectionInfo::Kind::Component:
        mPropertyPanel->showComponent(info.mComponent, info.mPinNets);
        break;
    case SelectionInfo::Kind::Wire:
        mPropertyPanel->showWire(info.mWire, info.mNetName, info.mNetLabel);
        break;
    case SelectionInfo::Kind::Junction:
        mPropertyPanel->showJunction(info.mJunction);
        break;
    case SelectionInfo::Kind::None:
    default:
        mPropertyPanel->clear();
        break;
    }
}

void MainWindow::generateNetlist()
{
    const QString netlist = QString::fromStdString(mView->document().generateNetlist());

    QDialog dialog(this);
    dialog.setWindowTitle(QStringLiteral("网表预览"));
    dialog.resize(700, 540);

    auto* layout = new QVBoxLayout(&dialog);

    auto* editor = new QPlainTextEdit(&dialog);
    editor->setReadOnly(true);
    editor->setPlainText(netlist);

    QFont monoFont(QStringLiteral("Consolas"));
    monoFont.setStyleHint(QFont::Monospace);
    editor->setFont(monoFont);

    layout->addWidget(editor);

    auto* buttons = new QHBoxLayout();
    buttons->addStretch();

    auto* copyButton = new QPushButton(QStringLiteral("复制"), &dialog);
    auto* closeButton = new QPushButton(QStringLiteral("关闭"), &dialog);
    buttons->addWidget(copyButton);
    buttons->addWidget(closeButton);
    layout->addLayout(buttons);

    connect(copyButton, &QPushButton::clicked, &dialog, [&netlist]() {
        QApplication::clipboard()->setText(netlist);
    });
    connect(closeButton, &QPushButton::clicked, &dialog, &QDialog::accept);

    dialog.exec();
}

void MainWindow::showAbout()
{
    QMessageBox::about(this, QStringLiteral("关于 FudanCircuit"),
                       QStringLiteral("<b>FudanCircuit v0.3</b><br>"
                                      "晶体管级电路仿真器 —— 原理图前端。<br><br>"
                                      "已实现：8 种器件、属性分组编辑、滚轮旋转、"
                                      "放置/拖动灰色预览、右键菜单、橡皮擦、框选、"
                                      "连接点、网络标签、网表生成、AI 改图。<br>"
                                      "下一步：保存 / 加载、后端仿真、波形窗口。"));
}

} // namespace tsim
