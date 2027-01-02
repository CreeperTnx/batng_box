#include "core/Updater.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QStandardPaths>
#include <QUrl>
#include <QVector>

namespace {

QString platformSuffixes()
{
#if defined(Q_OS_MACOS)
    return QStringLiteral(".dmg");
#elif defined(Q_OS_WIN)
    return QStringLiteral(".exe,.msi.zip,.msi,.zip");
#else
    return QStringLiteral(".deb,.AppImage,.tar.gz,.zip");
#endif
}

bool hasSuffix(const QString &name, const QString &suffix)
{
    return name.endsWith(suffix, Qt::CaseInsensitive);
}

} // namespace

Updater::Updater(QObject *parent) : QObject(parent), nam_(new QNetworkAccessManager(this)) {}

void Updater::setToken(const QString &token)
{
    token_ = token.trimmed();
}

QString Updater::currentVersion()
{
    return QCoreApplication::applicationVersion();
}

QString Updater::stripTag(const QString &tag)
{
    QString t = tag.trimmed();
    if (t.startsWith(QLatin1Char('v'), Qt::CaseInsensitive))
        t = t.mid(1);
    return t;
}

bool Updater::isNewer(const QString &candidate, const QString &current)
{
    auto split = [](const QString &v) {
        QString s = Updater::stripTag(v);
        const int dash = s.indexOf(QLatin1Char('-'));
        if (dash > 0)
            s = s.left(dash);
        QVector<int> out;
        for (const QString &p : s.split(QLatin1Char('.')))
            out.append(p.toInt());
        return out;
    };

    const QVector<int> a = split(candidate);
    const QVector<int> b = split(current);
    const int n = qMax(a.size(), b.size());
    for (int i = 0; i < n; ++i) {
        const int x = i < a.size() ? a.at(i) : 0;
        const int y = i < b.size() ? b.at(i) : 0;
        if (x != y)
            return x > y;
    }
    return false;
}

bool Updater::matchesPlatform(const QString &name)
{
    const QStringList suffixes = platformSuffixes().split(QLatin1Char(','));
    for (const QString &suffix : suffixes) {
        if (hasSuffix(name, suffix))
            return true;
    }
    return false;
}

void Updater::check(const QString &repo)
{
    const QString full = repo.trimmed();
    if (full.count(QLatin1Char('/')) != 1 || full.startsWith(QLatin1Char('/')) ||
        full.endsWith(QLatin1Char('/'))) {
        emit failed(QStringLiteral("更新仓库格式应为 owner/repo"));
        return;
    }

    emit checking();

    QNetworkRequest req(QUrl(QStringLiteral("https://api.github.com/repos/%1/releases/latest").arg(full)));
    req.setHeader(QNetworkRequest::UserAgentHeader,
                  QStringLiteral("batng_box/%1").arg(currentVersion()));
    req.setRawHeader("Accept", "application/vnd.github+json");
    if (!token_.isEmpty())
        req.setRawHeader("Authorization", "Bearer " + token_.toUtf8());

    QNetworkReply *reply = nam_->get(req);
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        reply->deleteLater();

        if (reply->error() != QNetworkReply::NoError) {
            const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
            if (status == 404)
                emit failed(QStringLiteral("该仓库还没有发布 Release，或仓库不存在"));
            else if (status == 403 || status == 429)
                emit failed(QStringLiteral("GitHub 拒绝了请求（可能是频率限制），"
                                           "可在 GitHub 页填写令牌后重试"));
            else
                emit failed(QStringLiteral("检查更新失败：%1").arg(reply->errorString()));
            return;
        }

        const QJsonObject release = QJsonDocument::fromJson(reply->readAll()).object();
        const QString tag = stripTag(release.value(QStringLiteral("tag_name")).toString());
        if (tag.isEmpty()) {
            emit failed(QStringLiteral("未能从 Release 中解析出版本号"));
            return;
        }

        if (!isNewer(tag, currentVersion())) {
            emit upToDate(currentVersion());
            return;
        }

        const QString notes = release.value(QStringLiteral("body")).toString();
        const QString page = release.value(QStringLiteral("html_url")).toString();

        QString assetName;
        QString assetUrl;
        qint64 assetSize = 0;

        const QJsonArray assets = release.value(QStringLiteral("assets")).toArray();
        for (const QJsonValue &v : assets) {
            const QJsonObject a = v.toObject();
            const QString name = a.value(QStringLiteral("name")).toString();
            if (!matchesPlatform(name))
                continue;
            if (assetName.isEmpty() || name.contains(QStringLiteral("batng"), Qt::CaseInsensitive)) {
                assetName = name;
                assetUrl = a.value(QStringLiteral("browser_download_url")).toString();
                assetSize = static_cast<qint64>(a.value(QStringLiteral("size")).toDouble());
            }
            if (name.contains(QStringLiteral("batng"), Qt::CaseInsensitive))
                break;
        }

        emit updateAvailable(tag, notes, page, assetName, assetUrl, assetSize);
    });
}

void Updater::download(const QString &url, const QString &fileName)
{
    if (url.isEmpty()) {
        emit downloadFailed(QStringLiteral("没有可下载的安装包"));
        return;
    }

    QNetworkRequest req{QUrl(url)};
    req.setAttribute(QNetworkRequest::RedirectPolicyAttribute,
                     QNetworkRequest::NoLessSafeRedirectPolicy);
    req.setHeader(QNetworkRequest::UserAgentHeader,
                  QStringLiteral("batng_box/%1").arg(currentVersion()));
    if (!token_.isEmpty())
        req.setRawHeader("Authorization", "Bearer " + token_.toUtf8());

    QNetworkReply *reply = nam_->get(req);

    QString dir = QStandardPaths::writableLocation(QStandardPaths::DownloadLocation);
    if (dir.isEmpty())
        dir = QStandardPaths::writableLocation(QStandardPaths::HomeLocation);
    QDir().mkpath(dir);
    const QString path = QDir(dir).filePath(fileName.isEmpty() ? QStringLiteral("batng_box-update") : fileName);

    auto *file = new QFile(path, this);
    if (!file->open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        reply->abort();
        reply->deleteLater();
        delete file;
        emit downloadFailed(QStringLiteral("无法写入文件：%1").arg(path));
        return;
    }

    connect(reply, &QNetworkReply::readyRead, this, [reply, file]() { file->write(reply->readAll()); });
    connect(reply, &QNetworkReply::downloadProgress, this, [this](qint64 got, qint64 total) {
        emit downloadProgress(got, total);
    });
    connect(reply, &QNetworkReply::finished, this, [this, reply, file, path]() {
        file->write(reply->readAll());
        file->close();
        file->deleteLater();
        reply->deleteLater();

        if (reply->error() != QNetworkReply::NoError) {
            QFile::remove(path);
            emit downloadFailed(QStringLiteral("下载失败：%1").arg(reply->errorString()));
            return;
        }
        emit downloadFinished(path);
    });
}
