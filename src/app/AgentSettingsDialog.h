#pragma once

#include <QDialog>

class QLineEdit;

namespace tsim
{

// Agent 设置：API Key / Base URL / 模型名
class AgentSettingsDialog : public QDialog
{
    Q_OBJECT

public:
    explicit AgentSettingsDialog(QWidget* parent = nullptr);

    void setValues(const QString& apiKey, const QString& baseUrl, const QString& model);
    QString apiKey() const;
    QString baseUrl() const;
    QString model() const;

private:
    QLineEdit* mApiKeyEdit = nullptr;
    QLineEdit* mBaseUrlEdit = nullptr;
    QLineEdit* mModelEdit = nullptr;
};

} // namespace tsim
