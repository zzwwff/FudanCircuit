#include "app/AgentPanel.h"

#include <QComboBox>
#include <QFont>
#include <QHBoxLayout>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QRegularExpression>
#include <QScrollBar>
#include <QSettings>
#include <QTextBrowser>
#include <QVBoxLayout>

#include "app/AgentSettingsDialog.h"
#include "app/DeepSeekClient.h"

namespace tsim
{
namespace
{
QString escapeHtml(const QString& text)
{
    QString escaped = text.toHtmlEscaped();
    escaped.replace(QStringLiteral("\n"), QStringLiteral("<br/>"));
    return escaped;
}
} // namespace

AgentPanel::AgentPanel(QWidget* parent)
    : QWidget(parent)
{
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(8, 8, 8, 8);

    auto* title = new QLabel(QStringLiteral("Agent"), this);
    QFont titleFont = title->font();
    titleFont.setBold(true);
    title->setFont(titleFont);
    layout->addWidget(title);

    auto* sessionRow = new QHBoxLayout();
    mSessionBox = new QComboBox(this);
    auto* newButton = new QPushButton(QStringLiteral("新建"), this);
    auto* deleteButton = new QPushButton(QStringLiteral("删除"), this);
    sessionRow->addWidget(mSessionBox, 1);
    sessionRow->addWidget(newButton);
    sessionRow->addWidget(deleteButton);
    layout->addLayout(sessionRow);

    mHistory = new QTextBrowser(this);
    layout->addWidget(mHistory, 1);

    auto* inputRow = new QHBoxLayout();
    mInput = new QLineEdit(this);
    mInput->setPlaceholderText(QStringLiteral("问点什么…"));
    mSend = new QPushButton(QStringLiteral("发送"), this);
    auto* settingsButton = new QPushButton(QStringLiteral("设置"), this);
    inputRow->addWidget(mInput, 1);
    inputRow->addWidget(mSend);
    inputRow->addWidget(settingsButton);
    layout->addLayout(inputRow);

    mClient = new DeepSeekClient(this);
    loadSettings();
    applySettings();

    onNewSession();

    connect(mSessionBox, QOverload<int>::of(&QComboBox::currentIndexChanged), this,
            &AgentPanel::onSessionChanged);
    connect(newButton, &QPushButton::clicked, this, &AgentPanel::onNewSession);
    connect(deleteButton, &QPushButton::clicked, this, &AgentPanel::onDeleteSession);
    connect(mSend, &QPushButton::clicked, this, &AgentPanel::onSend);
    connect(mInput, &QLineEdit::returnPressed, this, &AgentPanel::onSend);
    connect(settingsButton, &QPushButton::clicked, this, &AgentPanel::onOpenSettings);

    connect(mClient, &DeepSeekClient::succeeded, this, [this](const QString& text) {
        mSend->setEnabled(true);
        mInput->setEnabled(true);

        const int index = mSessionBox->currentIndex();
        if (index >= 0 && index < mSessions.size())
        {
            QJsonObject message;
            message.insert(QStringLiteral("role"), QStringLiteral("assistant"));
            message.insert(QStringLiteral("content"), text);
            mSessions[index].mMessages.append(message);
        }

        handleReply(text);
        refreshHistory();
    });

    connect(mClient, &DeepSeekClient::failed, this, [this](const QString& message) {
        mSend->setEnabled(true);
        mInput->setEnabled(true);
        appendMessageToSession(QStringLiteral("错误"), message);
        refreshHistory();
    });
}

void AgentPanel::setNetlist(const QString& netlist)
{
    mNetlist = netlist;
}

QString AgentPanel::systemPrompt() const
{
    QString prompt = QStringLiteral(
        "你是电路仿真助手，熟悉 SPICE 网表与晶体管级电路。回答用中文，简洁。\n"
        "如果用户要求修改原理图，请在回答末尾额外输出一个 json 代码块"
        "（三个反引号 + json），内容形如：\n"
        "{\"actions\":[{\"op\":\"add\",\"kind\":\"Nmos\",\"name\":\"M1\","
        "\"x\":400,\"y\":300,\"params\":{\"w\":\"30u\",\"l\":\"0.35u\"}}]}\n"
        "支持的 op：\n"
        "- {\"op\":\"clear\"}  清空画布\n"
        "- {\"op\":\"add\",\"kind\":...,\"name\":...,\"x\":...,\"y\":...,"
        "\"params\":{...},\"orientation\":0}  放置器件\n"
        "- {\"op\":\"remove\",\"name\":\"R1\"}\n"
        "- {\"op\":\"move\",\"name\":\"R1\",\"x\":300,\"y\":200}\n"
        "- {\"op\":\"setParam\",\"name\":\"R1\",\"key\":\"value\",\"value\":\"2k\"}\n"
        "- {\"op\":\"rotate\",\"name\":\"R1\"}\n"
        "- {\"op\":\"addWire\",\"points\":[[400,300],[460,300],[460,380]]}\n"
        "- {\"op\":\"addJunction\",\"x\":460,\"y\":300}\n"
        "kind 取值：Nmos / Pmos / Resistor / Capacitor / Inductor / Ground / Vcc / Vdc。\n"
        "坐标单位是画布逻辑像素（0..2000 / 0..1400），网格 20。");

    if (!mNetlist.isEmpty())
    {
        prompt += QStringLiteral("\n\n当前网表：\n") + mNetlist;
    }
    return prompt;
}

void AgentPanel::onNewSession()
{
    Session session;
    session.mName = QStringLiteral("会话 %1").arg(mSessions.size() + 1);
    session.mHtml =
        QStringLiteral("<p style='color:#777777'>新会话。可以问我关于当前网表的问题，"
                       "也可以让我修改原理图。</p>");

    mSessions.append(session);
    mSessionBox->addItem(session.mName);
    mSessionBox->setCurrentIndex(mSessions.size() - 1);
    refreshHistory();
}

void AgentPanel::onDeleteSession()
{
    const int index = mSessionBox->currentIndex();
    if (index < 0)
    {
        return;
    }

    mSessions.remove(index);
    mSessionBox->removeItem(index);

    if (mSessions.isEmpty())
    {
        onNewSession();
        return;
    }

    mSessionBox->setCurrentIndex(qBound(0, index, mSessions.size() - 1));
    refreshHistory();
}

void AgentPanel::onSessionChanged(int index)
{
    Q_UNUSED(index);
    refreshHistory();
}

void AgentPanel::onSend()
{
    const QString text = mInput->text().trimmed();
    if (text.isEmpty())
    {
        return;
    }

    if (mApiKey.isEmpty())
    {
        appendMessageToSession(QStringLiteral("提示"),
                               QStringLiteral("请先在“设置”里填写 DeepSeek API Key。"));
        refreshHistory();
        return;
    }

    const int index = mSessionBox->currentIndex();
    if (index < 0 || index >= mSessions.size())
    {
        return;
    }

    QJsonObject userMessage;
    userMessage.insert(QStringLiteral("role"), QStringLiteral("user"));
    userMessage.insert(QStringLiteral("content"), text);
    mSessions[index].mMessages.append(userMessage);
    mSessions[index].mHtml += QStringLiteral("<p><b>你：</b>%1</p>").arg(escapeHtml(text));

    mInput->clear();
    refreshHistory();

    QJsonArray request;
    QJsonObject systemMessage;
    systemMessage.insert(QStringLiteral("role"), QStringLiteral("system"));
    systemMessage.insert(QStringLiteral("content"), systemPrompt());
    request.append(systemMessage);
    for (const QJsonValue& value : mSessions[index].mMessages)
    {
        request.append(value);
    }

    mSend->setEnabled(false);
    mInput->setEnabled(false);
    mClient->send(request);
}

void AgentPanel::handleReply(const QString& text)
{
    appendMessageToSession(QStringLiteral("Agent"), text);

    const QRegularExpression expression(QStringLiteral("```json\\s*([\\s\\S]*?)```"),
                                        QRegularExpression::CaseInsensitiveOption);
    QRegularExpressionMatchIterator iterator = expression.globalMatch(text);
    while (iterator.hasNext())
    {
        const QRegularExpressionMatch match = iterator.next();
        const QJsonDocument document = QJsonDocument::fromJson(match.captured(1).toUtf8());
        if (!document.isObject())
        {
            continue;
        }

        const QJsonArray actions = document.object().value(QStringLiteral("actions")).toArray();
        if (!actions.isEmpty())
        {
            emit actionsRequested(actions);
        }
    }
}

void AgentPanel::appendMessageToSession(const QString& who, const QString& text)
{
    const int index = mSessionBox->currentIndex();
    if (index < 0 || index >= mSessions.size())
    {
        return;
    }

    const bool isError = (who == QStringLiteral("错误") || who == QStringLiteral("提示"));
    const QString color = isError ? QStringLiteral("#c0392b") : QStringLiteral("#2c3e50");
    mSessions[index].mHtml += QStringLiteral("<p style='color:%1'><b>%2：</b>%3</p>")
                                  .arg(color, who, escapeHtml(text));
}

void AgentPanel::refreshHistory()
{
    const int index = mSessionBox->currentIndex();
    if (index < 0 || index >= mSessions.size())
    {
        mHistory->clear();
        return;
    }

    mHistory->setHtml(mSessions[index].mHtml);
    mHistory->verticalScrollBar()->setValue(mHistory->verticalScrollBar()->maximum());
}

void AgentPanel::onOpenSettings()
{
    AgentSettingsDialog dialog(this);
    dialog.setValues(mApiKey, mBaseUrl, mModel);
    if (dialog.exec() != QDialog::Accepted)
    {
        return;
    }

    mApiKey = dialog.apiKey();
    mBaseUrl = dialog.baseUrl();
    mModel = dialog.model();
    saveSettings();
    applySettings();
}

void AgentPanel::loadSettings()
{
    QSettings settings;
    mApiKey = settings.value(QStringLiteral("agent/apiKey")).toString();
    mBaseUrl =
        settings.value(QStringLiteral("agent/baseUrl"), QStringLiteral("https://api.deepseek.com"))
            .toString();
    mModel = settings.value(QStringLiteral("agent/model"), QStringLiteral("deepseek-chat"))
                 .toString();
}

void AgentPanel::saveSettings()
{
    QSettings settings;
    settings.setValue(QStringLiteral("agent/apiKey"), mApiKey);
    settings.setValue(QStringLiteral("agent/baseUrl"), mBaseUrl);
    settings.setValue(QStringLiteral("agent/model"), mModel);
}

void AgentPanel::applySettings()
{
    mClient->setApiKey(mApiKey);
    mClient->setBaseUrl(mBaseUrl);
    mClient->setModel(mModel);
}

} // namespace tsim
