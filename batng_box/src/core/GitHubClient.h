#pragma once

#include <QJsonArray>
#include <QJsonObject>
#include <QObject>

class QNetworkAccessManager;
class QNetworkReply;
class QNetworkRequest;

// GitHub REST API 客户端：仓库 / 分支 / Issue / PR / 提交 / 新建仓库与 Issue。
class GitHubClient : public QObject
{
    Q_OBJECT
public:
    explicit GitHubClient(QObject *parent = nullptr);

    void setToken(const QString &token);
    bool hasToken() const { return !token_.isEmpty(); }

    void verify();
    void listRepos();
    void listBranches(const QString &fullName);
    void listIssues(const QString &fullName);
    void listPulls(const QString &fullName);
    void listCommits(const QString &fullName);
    void createIssue(const QString &fullName, const QString &title, const QString &body);
    void createRepo(const QString &name, bool isPrivate, const QString &description);

signals:
    void verified(const QString &login, const QString &displayName, int publicRepos, int privateRepos);
    void reposLoaded(const QJsonArray &repos);
    void branchesLoaded(const QString &repo, const QJsonArray &branches);
    void issuesLoaded(const QString &repo, const QJsonArray &issues);
    void pullsLoaded(const QString &repo, const QJsonArray &pulls);
    void commitsLoaded(const QString &repo, const QJsonArray &commits);
    void issueCreated(const QString &repo, int number, const QString &htmlUrl);
    void repoCreated(const QString &fullName, const QString &htmlUrl);
    void requestFailed(const QString &context, const QString &message);

private:
    QNetworkRequest buildRequest(const QString &path) const;
    QNetworkReply *send(const QByteArray &verb, const QString &path, const QJsonObject &body = QJsonObject());
    static QString apiError(const QByteArray &payload, const QString &fallback);

    QNetworkAccessManager *nam_ = nullptr;
    QString token_;
};
