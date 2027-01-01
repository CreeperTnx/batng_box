#pragma once

#include <QHash>
#include <QJsonArray>
#include <QObject>
#include <QStringList>

class Translator;
class QNetworkAccessManager;

// 离线智能体：本地意图识别 + 工具调用（计算 / 翻译 / 哈希 / Base64 / 随机密码 / 时间 / 知识库），
// 完全断网可用；配置了 OpenAI 兼容接口后再走在线大模型。
class LocalAgent
{
public:
    explicit LocalAgent(Translator *translator);

    QString respond(const QString &input, QString *toolTag = nullptr);
    QStringList capabilities() const;

private:
    QString tryMath(const QString &input);
    QString tryKnowledge(const QString &input) const;

    Translator *translator_ = nullptr;
    QHash<QString, QString> knowledge_;
};

// OpenAI 兼容接口客户端（用户自备 base URL / API KEY / 模型名）。
class AgentApi : public QObject
{
    Q_OBJECT
public:
    explicit AgentApi(QObject *parent = nullptr);

    static bool configured();
    static QString endpoint();
    void ask(const QJsonArray &messages);

signals:
    void answered(const QString &text, const QString &model);
    void failed(const QString &message);

private:
    QNetworkAccessManager *nam_ = nullptr;
    bool busy_ = false;
};
