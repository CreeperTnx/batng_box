#include "core/GitHubClient.h"

#include <QJsonDocument>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QUrl>

namespace {
const QString kApiBase = QStringLiteral("https://api.github.com");
}

GitHubClient::GitHubClient(QObject *parent) : QObject(parent), nam_(new QNetworkAccessManager(this)) {}

void GitHubClient::setToken(const QString &token)
{
    token_ = token.trimmed();
}

QNetworkRequest GitHubClient::buildRequest(const QString &path) const
{
    QNetworkRequest req{QUrl(kApiBase + path)};
    req.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/json"));
    req.setRawHeader("Accept", "application/vnd.github+json");
    req.setRawHeader("X-GitHub-Api-Version", "2022-11-28");
    req.setRawHeader("User-Agent", "batng_box/1.0");
    if (!token_.isEmpty())
        req.setRawHeader("Authorization", QByteArray("Bearer ") + token_.toUtf8());
    return req;
}

QString GitHubClient::apiError(const QByteArray &payload, const QString &fallback)
{
    const QJsonObject obj = QJsonDocument::fromJson(payload).object();
    const QString message = obj.value(QStringLiteral("message")).toString();
    return message.isEmpty() ? fallback : message;
}

QNetworkReply *GitHubClient::send(const QByteArray &verb, const QString &path, const QJsonObject &body)
{
    const QNetworkRequest req = buildRequest(path);
    if (verb == "GET")
        return nam_->get(req);
    if (verb == "POST")
        return nam_->post(req, QJsonDocument(body).toJson(QJsonDocument::Compact));
    if (verb == "PATCH")
        return nam_->sendCustomRequest(req, "PATCH", QJsonDocument(body).toJson(QJsonDocument::Compact));
    return nam_->deleteResource(req);
}

void GitHubClient::verify()
{
    if (!hasToken()) {
        emit requestFailed(QStringLiteral("登录"), QStringLiteral("请先填写 GitHub 个人访问令牌（PAT）"));
        return;
    }
    QNetworkReply *reply = send("GET", QStringLiteral("/user"));
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        const QByteArray payload = reply->readAll();
        if (reply->error() != QNetworkReply::NoError) {
            emit requestFailed(QStringLiteral("登录"), apiError(payload, reply->errorString()));
            reply->deleteLater();
            return;
        }
        const QJsonObject user = QJsonDocument::fromJson(payload).object();
        emit verified(user.value(QStringLiteral("login")).toString(),
                      user.value(QStringLiteral("name")).toString(),
                      user.value(QStringLiteral("public_repos")).toInt(),
                      user.value(QStringLiteral("total_private_repos")).toInt());
        reply->deleteLater();
    });
}

void GitHubClient::listRepos()
{
    QNetworkReply *reply = send("GET", QStringLiteral("/user/repos?per_page=100&sort=updated&affiliation=owner,collaborator,organization_member"));
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        const QByteArray payload = reply->readAll();
        if (reply->error() != QNetworkReply::NoError) {
            emit requestFailed(QStringLiteral("仓库列表"), apiError(payload, reply->errorString()));
            reply->deleteLater();
            return;
        }
        emit reposLoaded(QJsonDocument::fromJson(payload).array());
        reply->deleteLater();
    });
}

void GitHubClient::listBranches(const QString &fullName)
{
    QNetworkReply *reply = send("GET", QStringLiteral("/repos/%1/branches?per_page=100").arg(fullName));
    connect(reply, &QNetworkReply::finished, this, [this, reply, fullName]() {
        const QByteArray payload = reply->readAll();
        if (reply->error() != QNetworkReply::NoError) {
            emit requestFailed(QStringLiteral("分支"), apiError(payload, reply->errorString()));
            reply->deleteLater();
            return;
        }
        emit branchesLoaded(fullName, QJsonDocument::fromJson(payload).array());
        reply->deleteLater();
    });
}

void GitHubClient::listIssues(const QString &fullName)
{
    QNetworkReply *reply = send("GET", QStringLiteral("/repos/%1/issues?state=all&per_page=50").arg(fullName));
    connect(reply, &QNetworkReply::finished, this, [this, reply, fullName]() {
        const QByteArray payload = reply->readAll();
        if (reply->error() != QNetworkReply::NoError) {
            emit requestFailed(QStringLiteral("Issue"), apiError(payload, reply->errorString()));
            reply->deleteLater();
            return;
        }
        emit issuesLoaded(fullName, QJsonDocument::fromJson(payload).array());
        reply->deleteLater();
    });
}

void GitHubClient::listPulls(const QString &fullName)
{
    QNetworkReply *reply = send("GET", QStringLiteral("/repos/%1/pulls?state=all&per_page=50").arg(fullName));
    connect(reply, &QNetworkReply::finished, this, [this, reply, fullName]() {
        const QByteArray payload = reply->readAll();
        if (reply->error() != QNetworkReply::NoError) {
            emit requestFailed(QStringLiteral("Pull Request"), apiError(payload, reply->errorString()));
            reply->deleteLater();
            return;
        }
        emit pullsLoaded(fullName, QJsonDocument::fromJson(payload).array());
        reply->deleteLater();
    });
}

void GitHubClient::listCommits(const QString &fullName)
{
    QNetworkReply *reply = send("GET", QStringLiteral("/repos/%1/commits?per_page=50").arg(fullName));
    connect(reply, &QNetworkReply::finished, this, [this, reply, fullName]() {
        const QByteArray payload = reply->readAll();
        if (reply->error() != QNetworkReply::NoError) {
            emit requestFailed(QStringLiteral("提交"), apiError(payload, reply->errorString()));
            reply->deleteLater();
            return;
        }
        emit commitsLoaded(fullName, QJsonDocument::fromJson(payload).array());
        reply->deleteLater();
    });
}

void GitHubClient::createIssue(const QString &fullName, const QString &title, const QString &body)
{
    if (title.trimmed().isEmpty()) {
        emit requestFailed(QStringLiteral("新建 Issue"), QStringLiteral("标题不能为空"));
        return;
    }
    QJsonObject payload;
    payload.insert(QStringLiteral("title"), title);
    payload.insert(QStringLiteral("body"), body);

    QNetworkReply *reply = send("POST", QStringLiteral("/repos/%1/issues").arg(fullName), payload);
    connect(reply, &QNetworkReply::finished, this, [this, reply, fullName]() {
        const QByteArray data = reply->readAll();
        if (reply->error() != QNetworkReply::NoError) {
            emit requestFailed(QStringLiteral("新建 Issue"), apiError(data, reply->errorString()));
            reply->deleteLater();
            return;
        }
        const QJsonObject issue = QJsonDocument::fromJson(data).object();
        emit issueCreated(fullName, issue.value(QStringLiteral("number")).toInt(),
                          issue.value(QStringLiteral("html_url")).toString());
        reply->deleteLater();
    });
}

void GitHubClient::createRepo(const QString &name, bool isPrivate, const QString &description)
{
    if (name.trimmed().isEmpty()) {
        emit requestFailed(QStringLiteral("新建仓库"), QStringLiteral("仓库名不能为空"));
        return;
    }
    QJsonObject payload;
    payload.insert(QStringLiteral("name"), name.trimmed());
    payload.insert(QStringLiteral("private"), isPrivate);
    payload.insert(QStringLiteral("description"), description);
    payload.insert(QStringLiteral("auto_init"), true);

    QNetworkReply *reply = send("POST", QStringLiteral("/user/repos"), payload);
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        const QByteArray data = reply->readAll();
        if (reply->error() != QNetworkReply::NoError) {
            emit requestFailed(QStringLiteral("新建仓库"), apiError(data, reply->errorString()));
            reply->deleteLater();
            return;
        }
        const QJsonObject repo = QJsonDocument::fromJson(data).object();
        emit repoCreated(repo.value(QStringLiteral("full_name")).toString(),
                         repo.value(QStringLiteral("html_url")).toString());
        reply->deleteLater();
    });
}
