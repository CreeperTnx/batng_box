#pragma once

#include <QObject>
#include <QString>

class QNetworkAccessManager;
class QNetworkReply;

// 更新检查：读取 GitHub 仓库的最新 Release，比较版本号，
// 并可按平台挑出合适的安装包下载到「下载」目录。
class Updater : public QObject
{
    Q_OBJECT
public:
    explicit Updater(QObject *parent = nullptr);

    void setToken(const QString &token);
    void check(const QString &repo);
    void download(const QString &url, const QString &fileName);

    static QString currentVersion();
    static bool isNewer(const QString &candidate, const QString &current);

signals:
    void checking();
    void updateAvailable(const QString &version, const QString &notes, const QString &pageUrl,
                         const QString &assetName, const QString &assetUrl, qint64 assetSize);
    void upToDate(const QString &currentVersion);
    void failed(const QString &message);

    void downloadProgress(qint64 received, qint64 total);
    void downloadFinished(const QString &path);
    void downloadFailed(const QString &message);

private:
    static QString stripTag(const QString &tag);
    static bool matchesPlatform(const QString &name);

    QNetworkAccessManager *nam_ = nullptr;
    QString token_;
};
