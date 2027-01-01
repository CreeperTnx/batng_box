#pragma once

#include <QHash>
#include <QString>
#include <QStringList>

// 离线翻译引擎：内置中英词典 + 最长匹配分词 + 简单词形还原，支持用户自定义词库（JSON）。
// 不依赖任何网络与外部模型文件，完全本地运行。
class Translator
{
public:
    Translator();

    bool loadBuiltin(QString *error = nullptr);
    bool loadExtraDict(const QString &path, QString *error = nullptr);
    bool saveTemplate(const QString &path, QString *error = nullptr) const;

    // from/to: "zh"、"en"、"auto"
    QString translate(const QString &text, const QString &from, const QString &to) const;
    QString translateAuto(const QString &text) const;

    int entryCount() const { return enToZh_.size(); }
    QStringList suggestions(const QString &prefix, int limit = 8) const;

    static QString detectLanguage(const QString &text);

private:
    QString zhToEn(const QString &text) const;
    QString enToZh(const QString &text) const;
    void addPair(const QString &en, const QString &zh);
    void refreshLimits();

    QHash<QString, QString> enToZh_;
    QHash<QString, QString> zhToEn_;
    int maxZhLen_ = 1;
    int maxEnWords_ = 1;
};
