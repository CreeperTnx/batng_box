#include "core/Translator.h"

#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>

namespace {

bool isCjk(QChar c)
{
    const ushort u = c.unicode();
    return (u >= 0x4E00 && u <= 0x9FFF) || (u >= 0x3400 && u <= 0x4DBF) || (u >= 0xF900 && u <= 0xFAFF);
}

bool isAllCjk(const QString &s)
{
    for (const QChar c : s) {
        if (!isCjk(c))
            return false;
    }
    return !s.isEmpty();
}

QString zhPunctToEn(const QChar &c)
{
    static const QHash<QChar, QString> map = {
        {QChar(0xFF0C), QStringLiteral(",")}, {QChar(0x3002), QStringLiteral(".")},
        {QChar(0xFF01), QStringLiteral("!")}, {QChar(0xFF1F), QStringLiteral("?")},
        {QChar(0xFF1B), QStringLiteral(";")}, {QChar(0xFF1A), QStringLiteral(":")},
        {QChar(0x3001), QStringLiteral(",")}, {QChar(0x201C), QStringLiteral("\"")},
        {QChar(0x201D), QStringLiteral("\"")}, {QChar(0xFF08), QStringLiteral("(")},
        {QChar(0xFF09), QStringLiteral(")")}, {QChar(0x300A), QStringLiteral("<")},
        {QChar(0x300B), QStringLiteral(">")}, {QChar(0x2026), QStringLiteral("...")},
        {QChar(0x2014), QStringLiteral(" - ")},
    };
    return map.value(c);
}

QString enPunctToZh(const QString &p)
{
    static const QHash<QString, QString> map = {
        {QStringLiteral(","), QStringLiteral("，")}, {QStringLiteral("."), QStringLiteral("。")},
        {QStringLiteral("!"), QStringLiteral("！")}, {QStringLiteral("?"), QStringLiteral("？")},
        {QStringLiteral(";"), QStringLiteral("；")}, {QStringLiteral(":"), QStringLiteral("：")},
        {QStringLiteral("("), QStringLiteral("（")}, {QStringLiteral(")"), QStringLiteral("）")},
    };
    return map.value(p, p);
}

bool isEnPunctOnly(const QString &token)
{
    static const QRegularExpression re(QStringLiteral("^[\\p{P}\\p{S}]+$"));
    return re.match(token).hasMatch();
}

} // namespace

Translator::Translator() = default;

void Translator::addPair(const QString &en, const QString &zh)
{
    const QString e = en.trimmed().toLower();
    const QString z = zh.trimmed();
    if (e.isEmpty() || z.isEmpty())
        return;
    enToZh_.insert(e, z);
    if (!zhToEn_.contains(z))
        zhToEn_.insert(z, e);
}

void Translator::refreshLimits()
{
    maxZhLen_ = 1;
    for (auto it = zhToEn_.constBegin(); it != zhToEn_.constEnd(); ++it)
        maxZhLen_ = qMax(maxZhLen_, static_cast<int>(it.key().size()));
    maxZhLen_ = qMin(maxZhLen_, 12);

    maxEnWords_ = 1;
    for (auto it = enToZh_.constBegin(); it != enToZh_.constEnd(); ++it) {
        const int words = it.key().count(QLatin1Char(' ')) + 1;
        maxEnWords_ = qMax(maxEnWords_, words);
    }
    maxEnWords_ = qMin(maxEnWords_, 4);
}

bool Translator::loadBuiltin(QString *error)
{
    enToZh_.clear();
    zhToEn_.clear();

    QFile f(QStringLiteral(":/dict/zh_en.json"));
    if (!f.open(QIODevice::ReadOnly)) {
        if (error)
            *error = QStringLiteral("内置词典读取失败");
        return false;
    }
    const QJsonDocument doc = QJsonDocument::fromJson(f.readAll());
    const QJsonArray entries = doc.object().value(QStringLiteral("entries")).toArray();
    for (const QJsonValue &v : entries) {
        const QJsonArray pair = v.toArray();
        if (pair.size() >= 2)
            addPair(pair.at(0).toString(), pair.at(1).toString());
    }
    refreshLimits();
    return !enToZh_.isEmpty();
}

bool Translator::loadExtraDict(const QString &path, QString *error)
{
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) {
        if (error)
            *error = QStringLiteral("无法打开词库文件：%1").arg(f.errorString());
        return false;
    }
    QJsonParseError perr{};
    const QJsonDocument doc = QJsonDocument::fromJson(f.readAll(), &perr);
    if (perr.error != QJsonParseError::NoError) {
        if (error)
            *error = QStringLiteral("词库 JSON 解析失败：%1").arg(perr.errorString());
        return false;
    }
    const QJsonArray entries = doc.object().value(QStringLiteral("entries")).toArray();
    int added = 0;
    for (const QJsonValue &v : entries) {
        const QJsonArray pair = v.toArray();
        if (pair.size() >= 2) {
            addPair(pair.at(0).toString(), pair.at(1).toString());
            ++added;
        }
    }
    refreshLimits();
    if (added == 0 && error)
        *error = QStringLiteral("词库为空，未发现 entries 数组");
    return added > 0;
}

bool Translator::saveTemplate(const QString &path, QString *error) const
{
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        if (error)
            *error = QStringLiteral("无法写入：%1").arg(f.errorString());
        return false;
    }
    QJsonObject help;
    help.insert(QStringLiteral("说明"),
                QStringLiteral("entries 为 [英文, 中文] 数组，可任意增删；重启或点击“重新加载词库”后生效。"));

    QJsonArray entries;
    entries.append(QJsonArray{QStringLiteral("neural network"), QStringLiteral("神经网络")});
    entries.append(QJsonArray{QStringLiteral("pull request"), QStringLiteral("拉取请求")});
    entries.append(QJsonArray{QStringLiteral("batng box"), QStringLiteral("batng 工具箱")});

    QJsonObject root;
    root.insert(QStringLiteral("version"), 1);
    root.insert(QStringLiteral("_help"), help);
    root.insert(QStringLiteral("entries"), entries);

    f.write(QJsonDocument(root).toJson(QJsonDocument::Indented));
    return true;
}

QString Translator::detectLanguage(const QString &text)
{
    int cjk = 0, latin = 0;
    for (const QChar c : text) {
        if (isCjk(c))
            ++cjk;
        else if (c.isLetter())
            ++latin;
    }
    return cjk >= latin ? QStringLiteral("zh") : QStringLiteral("en");
}

QString Translator::translateAuto(const QString &text) const
{
    if (text.trimmed().isEmpty())
        return QString();
    const QString from = detectLanguage(text);
    return translate(text, from, from == QStringLiteral("zh") ? QStringLiteral("en") : QStringLiteral("zh"));
}

QString Translator::translate(const QString &text, const QString &from, const QString &to) const
{
    if (text.trimmed().isEmpty())
        return QString();

    QString f = from;
    if (f == QLatin1String("auto") || f.isEmpty())
        f = detectLanguage(text);
    QString t = to;
    if (t == QLatin1String("auto") || t.isEmpty())
        t = (f == QLatin1String("zh")) ? QStringLiteral("en") : QStringLiteral("zh");
    if (f == t)
        return text;

    return f == QLatin1String("zh") ? zhToEn(text) : enToZh(text);
}

QString Translator::zhToEn(const QString &text) const
{
    struct Piece
    {
        QString text;
        bool spaced;
    };
    QVector<Piece> pieces;
    QString unknown;

    auto flushUnknown = [&]() {
        if (!unknown.isEmpty()) {
            pieces.append({unknown, true});
            unknown.clear();
        }
    };

    int i = 0;
    const int n = text.size();
    while (i < n) {
        const QChar c = text.at(i);
        if (isCjk(c)) {
            int matched = 0;
            QString hit;
            const int maxL = qMin(maxZhLen_, n - i);
            for (int len = maxL; len >= 1; --len) {
                const QString key = text.mid(i, len);
                if (!isAllCjk(key))
                    continue;
                const auto it = zhToEn_.constFind(key);
                if (it != zhToEn_.constEnd()) {
                    hit = it.value();
                    matched = len;
                    break;
                }
            }
            if (matched > 0) {
                flushUnknown();
                pieces.append({hit, true});
                i += matched;
            } else {
                unknown.append(c);
                ++i;
            }
            continue;
        }

        flushUnknown();

        if (c.isDigit() || c == QLatin1Char('.') || c == QLatin1Char('-') || c == QLatin1Char('%')) {
            QString num;
            while (i < n) {
                const QChar d = text.at(i);
                if (d.isDigit() || d == QLatin1Char('.') || d == QLatin1Char('-') || d == QLatin1Char('%'))
                    num.append(d);
                else
                    break;
                ++i;
            }
            pieces.append({num, true});
            continue;
        }

        if (c.isLetterOrNumber()) {
            QString word;
            while (i < n && text.at(i).isLetterOrNumber()) {
                word.append(text.at(i));
                ++i;
            }
            pieces.append({word, true});
            continue;
        }

        if (c.isSpace()) {
            ++i;
            continue;
        }

        const QString punct = zhPunctToEn(c);
        if (!punct.isEmpty()) {
            pieces.append({punct.trimmed(), false}); // 标点前不留空格
            ++i;
            continue;
        }

        pieces.append({QString(c), true});
        ++i;
    }
    flushUnknown();

    QString out;
    for (int k = 0; k < pieces.size(); ++k) {
        const Piece &p = pieces.at(k);
        if (!out.isEmpty() && p.spaced && !out.endsWith(QLatin1Char(' ')))
            out.append(QLatin1Char(' '));
        out.append(p.text);
    }

    // 清理标点前的空格与重复空格
    out.replace(QRegularExpression(QStringLiteral("\\s+([,.;:!?])")), QStringLiteral("\\1"));
    out.replace(QRegularExpression(QStringLiteral("\\s{2,}")), QStringLiteral(" "));
    out = out.trimmed();
    if (!out.isEmpty())
        out[0] = out.at(0).toUpper();
    return out;
}

QString Translator::enToZh(const QString &text) const
{
    static const QRegularExpression tokenRe(
        QStringLiteral("[A-Za-z]+(?:'[A-Za-z]+)?|[0-9]+(?:\\.[0-9]+)?|\\S"));

    QStringList tokens;
    auto it = tokenRe.globalMatch(text);
    while (it.hasNext())
        tokens << it.next().captured(0);

    auto lookupWord = [this](const QString &raw) -> QString {
        QString w = raw.toLower();
        auto hit = enToZh_.constFind(w);
        if (hit != enToZh_.constEnd())
            return hit.value();
        if (w.endsWith(QLatin1String("ies")) && w.size() > 3) {
            hit = enToZh_.constFind(w.left(w.size() - 3) + QStringLiteral("y"));
            if (hit != enToZh_.constEnd())
                return hit.value();
        }
        if (w.endsWith(QLatin1String("es")) && w.size() > 2) {
            hit = enToZh_.constFind(w.left(w.size() - 2));
            if (hit != enToZh_.constEnd())
                return hit.value();
        }
        if (w.endsWith(QLatin1String("s")) && w.size() > 1) {
            hit = enToZh_.constFind(w.left(w.size() - 1));
            if (hit != enToZh_.constEnd())
                return hit.value();
        }
        if (w.endsWith(QLatin1String("ing")) && w.size() > 4) {
            hit = enToZh_.constFind(w.left(w.size() - 3));
            if (hit != enToZh_.constEnd())
                return hit.value();
            hit = enToZh_.constFind(w.left(w.size() - 3) + QStringLiteral("e"));
            if (hit != enToZh_.constEnd())
                return hit.value();
        }
        if (w.endsWith(QLatin1String("ed")) && w.size() > 3) {
            hit = enToZh_.constFind(w.left(w.size() - 2));
            if (hit != enToZh_.constEnd())
                return hit.value();
            hit = enToZh_.constFind(w.left(w.size() - 1));
            if (hit != enToZh_.constEnd())
                return hit.value();
        }
        return QString();
    };

    QString out;
    int i = 0;
    const int n = tokens.size();
    while (i < n) {
        const QString &tok = tokens.at(i);
        if (tok.at(0).isDigit()) {
            out += tok;
            ++i;
            continue;
        }
        if (isEnPunctOnly(tok)) {
            out += enPunctToZh(tok.toLower());
            ++i;
            continue;
        }

        int bestLen = 0;
        QString bestZh;
        const int maxL = qMin(maxEnWords_, n - i);
        for (int len = maxL; len >= 2; --len) {
            QStringList parts;
            bool allWords = true;
            for (int k = 0; k < len; ++k) {
                const QString &t = tokens.at(i + k);
                if (isEnPunctOnly(t) || t.at(0).isDigit()) {
                    allWords = false;
                    break;
                }
                parts << t;
            }
            if (!allWords)
                continue;
            const auto it2 = enToZh_.constFind(parts.join(QLatin1Char(' ')).toLower());
            if (it2 != enToZh_.constEnd()) {
                bestZh = it2.value();
                bestLen = len;
                break;
            }
        }
        if (bestLen > 0) {
            out += bestZh;
            i += bestLen;
            continue;
        }

        const QString zh = lookupWord(tok);
        if (!zh.isEmpty()) {
            out += zh;
        } else {
            if (!out.isEmpty() && !out.endsWith(QChar(0x3000)) && out.at(out.size() - 1).isLetterOrNumber())
                out += QLatin1Char(' ');
            out += tok;
        }
        ++i;
    }

    out.replace(QRegularExpression(QStringLiteral("\\s{2,}")), QStringLiteral(" "));
    return out.trimmed();
}

QStringList Translator::suggestions(const QString &prefix, int limit) const
{
    QStringList out;
    const QString p = prefix.trimmed().toLower();
    if (p.isEmpty())
        return out;
    for (auto it = enToZh_.constBegin(); it != enToZh_.constEnd() && out.size() < limit; ++it) {
        if (it.key().startsWith(p))
            out << QStringLiteral("%1 → %2").arg(it.key(), it.value());
    }
    out.sort();
    return out;
}
