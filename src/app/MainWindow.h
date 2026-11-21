#pragma once

#include <QJsonArray>
#include <QMainWindow>

#include "app/EditorTool.h"
#include "core/Point.h"

class QAction;
class QLabel;

namespace tsim
{
class AgentPanel;
class DevicePalette;
class PropertyPanel;
class SchematicView;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);

    // 生成一个示例电路（截图 / 演示用）
    void buildDemoCircuit();

private slots:
    void onToolSelected(tsim::EditorTool tool);
    void onToolChanged(tsim::EditorTool tool);
    void onSelectionChanged();
    void onDocumentModified();
    void onParamEdited(int componentId, const QString& key, const QString& value);
    void onNameEdited(int componentId, const QString& name);
    void onPositionEdited(int componentId, int x, int y);
    void onRenderFlagsChanged(int componentId, bool showName, bool showValue);
    void onNetLabelEdited(int wireId, const QString& name);
    void onActionsRequested(const QJsonArray& actions);
    void removeSelected();
    void generateNetlist();
    void showAbout();

private:
    void createActions();
    void createMenus();
    void createToolBar();
    void createDocks();
    void createStatusBar();
    void updateStatus();
    void updatePropertyPanel();
    void schedulePropertyRefresh();

    SchematicView* mView = nullptr;
    DevicePalette* mPalette = nullptr;
    PropertyPanel* mPropertyPanel = nullptr;
    AgentPanel* mAgentPanel = nullptr;

    QAction* mSelectAction = nullptr;
    QAction* mWireAction = nullptr;
    QAction* mEraserAction = nullptr;
    QAction* mDeleteAction = nullptr;
    QAction* mNetlistAction = nullptr;

    QLabel* mModeLabel = nullptr;
    QLabel* mCountLabel = nullptr;
    bool mRefreshPending = false;
};

} // namespace tsim
