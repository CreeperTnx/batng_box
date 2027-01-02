#include "core/Settings.h"

#include <QDir>
#include <QPoint>
#include <QSettings>
#include <QStandardPaths>

namespace {

QSettings store()
{
    return QSettings(QStringLiteral("batng"), QStringLiteral("batng_box"));
}

const QString kPet = QStringLiteral("general/petEnabled");
const QString kPetScale = QStringLiteral("general/petScale");
const QString kPetX = QStringLiteral("general/petX");
const QString kPetY = QStringLiteral("general/petY");
const QString kIter = QStringLiteral("crypto/iterations");
const QString kDict = QStringLiteral("translate/extraDictPath");
const QString kAiBase = QStringLiteral("ai/baseUrl");
const QString kAiKey = QStringLiteral("ai/apiKey");
const QString kAiModel = QStringLiteral("ai/model");
const QString kAiTemp = QStringLiteral("ai/temperature");
const QString kAiPrompt = QStringLiteral("ai/systemPrompt");
const QString kGhToken = QStringLiteral("github/token");
const QString kGhUser = QStringLiteral("github/user");
const QString kUpdateRepo = QStringLiteral("update/repo");
const QString kUpdateAuto = QStringLiteral("update/autoCheck");
const QString kLastModel = QStringLiteral("train/lastModelPath");

} // namespace

namespace Settings {

QString dataDir()
{
    const QString base = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir dir(base);
    if (!dir.exists())
        dir.mkpath(QStringLiteral("."));
    return base;
}

bool petEnabled()
{
    QSettings s = store();
    return s.value(kPet, false).toBool();
}

void setPetEnabled(bool on)
{
    QSettings s = store();
    s.setValue(kPet, on);
}

double petScale()
{
    QSettings s = store();
    return s.value(kPetScale, 1.0).toDouble();
}

void setPetScale(double scale)
{
    QSettings s = store();
    s.setValue(kPetScale, scale);
}

QPoint petPos()
{
    QSettings s = store();
    return QPoint(s.value(kPetX, -1).toInt(), s.value(kPetY, -1).toInt());
}

void setPetPos(const QPoint &pos)
{
    QSettings s = store();
    s.setValue(kPetX, pos.x());
    s.setValue(kPetY, pos.y());
}

int cryptoIterations()
{
    QSettings s = store();
    return s.value(kIter, 120000).toInt();
}

void setCryptoIterations(int iterations)
{
    QSettings s = store();
    s.setValue(kIter, iterations);
}

QString extraDictPath()
{
    QSettings s = store();
    return s.value(kDict).toString();
}

void setExtraDictPath(const QString &path)
{
    QSettings s = store();
    s.setValue(kDict, path);
}

QString aiBaseUrl()
{
    QSettings s = store();
    return s.value(kAiBase).toString();
}

void setAiBaseUrl(const QString &url)
{
    QSettings s = store();
    s.setValue(kAiBase, url);
}

QString aiApiKey()
{
    QSettings s = store();
    return s.value(kAiKey).toString();
}

void setAiApiKey(const QString &key)
{
    QSettings s = store();
    s.setValue(kAiKey, key);
}

QString aiModel()
{
    QSettings s = store();
    return s.value(kAiModel).toString();
}

void setAiModel(const QString &model)
{
    QSettings s = store();
    s.setValue(kAiModel, model);
}

double aiTemperature()
{
    QSettings s = store();
    return s.value(kAiTemp, 0.7).toDouble();
}

void setAiTemperature(double t)
{
    QSettings s = store();
    s.setValue(kAiTemp, t);
}

QString aiSystemPrompt()
{
    QSettings s = store();
    return s.value(kAiPrompt, QStringLiteral("你是 batng_box 工具箱内置的助手，回答简洁、准确，必要时给出可执行的步骤。"))
        .toString();
}

void setAiSystemPrompt(const QString &prompt)
{
    QSettings s = store();
    s.setValue(kAiPrompt, prompt);
}

QString githubToken()
{
    QSettings s = store();
    return s.value(kGhToken).toString();
}

void setGithubToken(const QString &token)
{
    QSettings s = store();
    s.setValue(kGhToken, token);
}

QString githubUser()
{
    QSettings s = store();
    return s.value(kGhUser).toString();
}

void setGithubUser(const QString &user)
{
    QSettings s = store();
    s.setValue(kGhUser, user);
}

QString updateRepo()
{
    QSettings s = store();
    return s.value(kUpdateRepo).toString();
}

void setUpdateRepo(const QString &repo)
{
    QSettings s = store();
    s.setValue(kUpdateRepo, repo);
}

bool autoCheckUpdate()
{
    QSettings s = store();
    return s.value(kUpdateAuto, true).toBool();
}

void setAutoCheckUpdate(bool on)
{
    QSettings s = store();
    s.setValue(kUpdateAuto, on);
}

QString lastModelPath()
{    QSettings s = store();
    return s.value(kLastModel).toString();
}

void setLastModelPath(const QString &path)
{
    QSettings s = store();
    s.setValue(kLastModel, path);
}

void resetAll()
{
    QSettings s = store();
    s.clear();
    s.sync();
}

} // namespace Settings
