#include "app/AgentSettingsDialog.h"

#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QVBoxLayout>

namespace tsim
{

AgentSettingsDialog::AgentSettingsDialog(QWidget* parent)
    : QDialog(parent)
{
    setWindowTitle(QStringLiteral("Agent 设置"));
    resize(460, 220);

    auto* layout = new QVBoxLayout(this);

    auto* hint = new QLabel(
        QStringLiteral("API Key 只保存在本机（QSettings），请勿提交到仓库。"), this);
    hint->setStyleSheet(QStringLiteral("color: #888888;"));
    hint->setWordWrap(true);
    layout->addWidget(hint);

    auto* form = new QFormLayout();

    mApiKeyEdit = new QLineEdit(this);
    mApiKeyEdit->setEchoMode(QLineEdit::Password);
    mApiKeyEdit->setPlaceholderText(QStringLiteral("sk-..."));

    mBaseUrlEdit = new QLineEdit(this);
    mBaseUrlEdit->setText(QStringLiteral("https://api.deepseek.com"));

    mModelEdit = new QLineEdit(this);
    mModelEdit->setText(QStringLiteral("deepseek-chat"));

    form->addRow(QStringLiteral("API Key"), mApiKeyEdit);
    form->addRow(QStringLiteral("Base URL"), mBaseUrlEdit);
    form->addRow(QStringLiteral("模型"), mModelEdit);

    layout->addLayout(form);
    layout->addStretch();

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    layout->addWidget(buttons);

    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
}

void AgentSettingsDialog::setValues(const QString& apiKey, const QString& baseUrl,
                                    const QString& model)
{
    mApiKeyEdit->setText(apiKey);
    if (!baseUrl.isEmpty())
    {
        mBaseUrlEdit->setText(baseUrl);
    }
    if (!model.isEmpty())
    {
        mModelEdit->setText(model);
    }
}

QString AgentSettingsDialog::apiKey() const
{
    return mApiKeyEdit->text().trimmed();
}

QString AgentSettingsDialog::baseUrl() const
{
    return mBaseUrlEdit->text().trimmed();
}

QString AgentSettingsDialog::model() const
{
    return mModelEdit->text().trimmed();
}

} // namespace tsim
