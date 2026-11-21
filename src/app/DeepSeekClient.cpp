#include "app/DeepSeekClient.h"

#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QUrl>

namespace tsim
{

DeepSeekClient::DeepSeekClient(QObject* parent)
    : QObject(parent)
{
    mNetwork = new QNetworkAccessManager(this);
}

void DeepSeekClient::setApiKey(const QString& apiKey)
{
    mApiKey = apiKey.trimmed();
}

void DeepSeekClient::setBaseUrl(const QString& baseUrl)
{
    const QString trimmed = baseUrl.trimmed();
    if (!trimmed.isEmpty())
    {
        mBaseUrl = trimmed;
    }
}

void DeepSeekClient::setModel(const QString& model)
{
    const QString trimmed = model.trimmed();
    if (!trimmed.isEmpty())
    {
        mModel = trimmed;
    }
}

void DeepSeekClient::send(const QJsonArray& messages)
{
    if (mApiKey.isEmpty())
    {
        emit failed(QStringLiteral("尚未设置 API Key"));
        return;
    }

    QUrl url(mBaseUrl);
    if (!url.path().endsWith(QStringLiteral("/chat/completions")))
    {
        url.setPath(url.path() + QStringLiteral("/chat/completions"));
    }

    QNetworkRequest request(url);
    request.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/json"));
    request.setRawHeader("Authorization", QByteArray("Bearer ") + mApiKey.toUtf8());
    request.setTransferTimeout(60000);

    QJsonObject body;
    body.insert(QStringLiteral("model"), mModel);
    body.insert(QStringLiteral("messages"), messages);
    body.insert(QStringLiteral("stream"), false);

    QNetworkReply* reply =
        mNetwork->post(request, QJsonDocument(body).toJson(QJsonDocument::Compact));

    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        reply->deleteLater();
        const QByteArray payload = reply->readAll();
        const QJsonDocument document = QJsonDocument::fromJson(payload);

        if (reply->error() != QNetworkReply::NoError)
        {
            QString message = reply->errorString();
            if (!document.isNull())
            {
                const QJsonObject error = document.object().value(QStringLiteral("error")).toObject();
                const QString detail = error.value(QStringLiteral("message")).toString();
                if (!detail.isEmpty())
                {
                    message = detail;
                }
            }
            emit failed(message);
            return;
        }

        const QJsonArray choices = document.object().value(QStringLiteral("choices")).toArray();
        if (choices.isEmpty())
        {
            emit failed(QStringLiteral("响应中没有 choices"));
            return;
        }

        const QString content = choices.first()
                                    .toObject()
                                    .value(QStringLiteral("message"))
                                    .toObject()
                                    .value(QStringLiteral("content"))
                                    .toString();
        if (content.isEmpty())
        {
            emit failed(QStringLiteral("响应内容为空"));
            return;
        }

        emit succeeded(content);
    });
}

} // namespace tsim
