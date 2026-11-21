#pragma once

#include <QJsonArray>
#include <QString>
#include <QVector>
#include <QWidget>

class QComboBox;
class QLineEdit;
class QPushButton;
class QTextBrowser;

namespace tsim
{
class DeepSeekClient;

// Agent 面板：多会话 + DeepSeek 对话 + 解析返回的改图指令
class AgentPanel : public QWidget
{
    Q_OBJECT

public:
    explicit AgentPanel(QWidget* parent = nullptr);

    void setNetlist(const QString& netlist);

signals:
    // AI 回复里带了 ```json {"actions":[...]} ``` 时发出
    void actionsRequested(const QJsonArray& actions);

private slots:
    void onNewSession();
    void onDeleteSession();
    void onSessionChanged(int index);
    void onSend();
    void onOpenSettings();

private:
    struct Session
    {
        QString mName;
        QJsonArray mMessages;
        QString mHtml;
    };

    void appendMessageToSession(const QString& who, const QString& text);
    void applySettings();
    void loadSettings();
    void saveSettings();
    void refreshHistory();
    void handleReply(const QString& text);
    QString systemPrompt() const;

    QComboBox* mSessionBox = nullptr;
    QTextBrowser* mHistory = nullptr;
    QLineEdit* mInput = nullptr;
    QPushButton* mSend = nullptr;
    DeepSeekClient* mClient = nullptr;

    QVector<Session> mSessions;
    QString mNetlist;
    QString mApiKey;
    QString mBaseUrl = QStringLiteral("https://api.deepseek.com");
    QString mModel = QStringLiteral("deepseek-chat");
};

} // namespace tsim
