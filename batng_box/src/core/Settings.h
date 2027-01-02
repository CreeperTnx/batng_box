#pragma once

#include <QPoint>
#include <QString>

// 全应用的配置读写统一入口（QSettings：Windows 注册表 / macOS plist / Linux ini）。
namespace Settings {

QString dataDir();

bool petEnabled();
void setPetEnabled(bool on);

double petScale();
void setPetScale(double scale);

QPoint petPos();
void setPetPos(const QPoint &pos);

int cryptoIterations();
void setCryptoIterations(int iterations);

QString extraDictPath();
void setExtraDictPath(const QString &path);

QString aiBaseUrl();
void setAiBaseUrl(const QString &url);

QString aiApiKey();
void setAiApiKey(const QString &key);

QString aiModel();
void setAiModel(const QString &model);

double aiTemperature();
void setAiTemperature(double t);

QString aiSystemPrompt();
void setAiSystemPrompt(const QString &prompt);

QString githubToken();
void setGithubToken(const QString &token);

QString githubUser();
void setGithubUser(const QString &user);

QString updateRepo();
void setUpdateRepo(const QString &repo);

bool autoCheckUpdate();
void setAutoCheckUpdate(bool on);

QString lastModelPath();
void setLastModelPath(const QString &path);

void resetAll();

} // namespace Settings
