#pragma once

#include <QJsonArray>
#include <QObject>
#include <QString>

class QNetworkAccessManager;

namespace tsim
{

// DeepSeek 客户端：OpenAI 兼容的 chat/completions 接口
class DeepSeekClient : public QObject
{
    Q_OBJECT

public:
    explicit DeepSeekClient(QObject* parent = nullptr);

    void setApiKey(const QString& apiKey);
    void setBaseUrl(const QString& baseUrl);
    void setModel(const QString& model);
    bool hasApiKey() const { return !mApiKey.isEmpty(); }

    void send(const QJsonArray& messages);

signals:
    void succeeded(const QString& text);
    void failed(const QString& message);

private:
    QNetworkAccessManager* mNetwork = nullptr;
    QString mApiKey;
    QString mBaseUrl = QStringLiteral("https://api.deepseek.com");
    QString mModel = QStringLiteral("deepseek-chat");
};

} // namespace tsim
