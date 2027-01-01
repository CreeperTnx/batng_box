#include "core/LocalAgent.h"

#include "core/Crypto.h"
#include "core/Settings.h"
#include "core/Translator.h"

#include <QCryptographicHash>
#include <QDateTime>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QRandomGenerator>
#include <QRegularExpression>
#include <QUrl>

#include <cmath>

namespace {

// 极简安全的算术表达式求值（不使用 eval，仅支持四则运算、括号、幂与常用数学函数）
class MathParser
{
public:
    explicit MathParser(const QString &expr) : s_(expr) {}

    bool parse(double *value)
    {
        pos_ = 0;
        const double v = expr();
        skipSpace();
        ok_ = ok_ && pos_ >= s_.size();
        if (ok_ && value)
            *value = v;
        return ok_;
    }

private:
    void skipSpace()
    {
        while (pos_ < s_.size() && s_.at(pos_).isSpace())
            ++pos_;
    }

    bool accept(QChar c)
    {
        skipSpace();
        if (pos_ < s_.size() && s_.at(pos_) == c) {
            ++pos_;
            return true;
        }
        return false;
    }

    double expr()
    {
        double v = term();
        for (;;) {
            if (accept(QLatin1Char('+')))
                v += term();
            else if (accept(QLatin1Char('-')))
                v -= term();
            else
                return v;
        }
    }

    double term()
    {
        double v = power();
        for (;;) {
            skipSpace();
            if (accept(QLatin1Char('*')))
                v *= power();
            else if (accept(QLatin1Char('/'))) {
                const double d = power();
                if (std::abs(d) < 1e-12) {
                    ok_ = false;
                    return 0.0;
                }
                v /= d;
            } else if (accept(QLatin1Char('%'))) {
                const double d = power();
                if (std::abs(d) < 1e-12) {
                    ok_ = false;
                    return 0.0;
                }
                v = std::fmod(v, d);
            } else {
                return v;
            }
        }
    }

    double power()
    {
        double base = unary();
        if (accept(QLatin1Char('^')))
            base = std::pow(base, power());
        return base;
    }

    double unary()
    {
        if (accept(QLatin1Char('-')))
            return -unary();
        if (accept(QLatin1Char('+')))
            return unary();
        return primary();
    }

    double primary()
    {
        skipSpace();
        if (pos_ >= s_.size()) {
            ok_ = false;
            return 0.0;
        }
        if (accept(QLatin1Char('('))) {
            const double v = expr();
            if (!accept(QLatin1Char(')')))
                ok_ = false;
            return v;
        }
        if (s_.at(pos_).isLetter()) {
            QString name;
            while (pos_ < s_.size() && (s_.at(pos_).isLetterOrNumber() || s_.at(pos_) == QLatin1Char('_')))
                name.append(s_.at(pos_++));
            const QString lower = name.toLower();
            if (lower == QLatin1String("pi"))
                return 3.14159265358979323846;
            if (lower == QLatin1String("e"))
                return 2.71828182845904523536;
            if (!accept(QLatin1Char('('))) {
                ok_ = false;
                return 0.0;
            }
            const double arg = expr();
            if (!accept(QLatin1Char(')'))) {
                ok_ = false;
                return 0.0;
            }
            return callFunc(lower, arg);
        }

        QString num;
        while (pos_ < s_.size()
               && (s_.at(pos_).isDigit() || s_.at(pos_) == QLatin1Char('.')
                   || s_.at(pos_) == QLatin1Char('e') || s_.at(pos_) == QLatin1Char('E'))) {
            num.append(s_.at(pos_++));
        }
        bool conv = false;
        const double v = num.toDouble(&conv);
        if (!conv)
            ok_ = false;
        return v;
    }

    double callFunc(const QString &name, double x)
    {
        if (name == QLatin1String("sqrt")) {
            if (x < 0) {
                ok_ = false;
                return 0.0;
            }
            return std::sqrt(x);
        }
        if (name == QLatin1String("abs"))
            return std::abs(x);
        if (name == QLatin1String("sin"))
            return std::sin(x);
        if (name == QLatin1String("cos"))
            return std::cos(x);
        if (name == QLatin1String("tan"))
            return std::tan(x);
        if (name == QLatin1String("asin"))
            return std::asin(x);
        if (name == QLatin1String("acos"))
            return std::acos(x);
        if (name == QLatin1String("atan"))
            return std::atan(x);
        if (name == QLatin1String("log"))
            return std::log10(x);
        if (name == QLatin1String("ln"))
            return std::log(x);
        if (name == QLatin1String("exp"))
            return std::exp(x);
        if (name == QLatin1String("floor"))
            return std::floor(x);
        if (name == QLatin1String("ceil"))
            return std::ceil(x);
        if (name == QLatin1String("round"))
            return std::round(x);
        ok_ = false;
        return 0.0;
    }

    QString s_;
    int pos_ = 0;
    bool ok_ = true;
};

QString formatNumber(double v)
{
    if (std::abs(v - std::llround(v)) < 1e-9 && std::abs(v) < 1e15)
        return QString::number(static_cast<qint64>(std::llround(v)));
    return QString::number(v, 'g', 10);
}

QString stripPrefix(QString s, const QStringList &prefixes)
{
    s = s.trimmed();
    for (const QString &p : prefixes) {
        if (s.startsWith(p, Qt::CaseInsensitive)) {
            s = s.mid(p.size()).trimmed();
            break;
        }
    }
    return s;
}

QString stripSuffix(QString s, const QStringList &suffixes)
{
    s = s.trimmed();
    for (const QString &x : suffixes) {
        if (s.endsWith(x, Qt::CaseInsensitive))
            s = s.left(s.size() - x.size()).trimmed();
    }
    return s;
}

} // namespace

LocalAgent::LocalAgent(Translator *translator) : translator_(translator)
{
    knowledge_.insert(QStringLiteral("aes"),
                      QStringLiteral("AES-256 是对称分组加密算法，密钥 32 字节。batng_box 使用 CTR 计数模式把分组算法变成流加密，"
                                     "可处理任意长度数据；加密后再用 HMAC-SHA256 做“先加密后认证”，可检测密码错误与数据篡改。"));
    knowledge_.insert(QStringLiteral("hmac"),
                      QStringLiteral("HMAC-SHA256 是用密钥参与的哈希，用来验证数据完整性与来源。"
                                     "batng_box 的密文末尾固定 32 字节校验值，校验失败会直接拒绝解密。"));
    knowledge_.insert(QStringLiteral("pbkdf2"),
                      QStringLiteral("PBKDF2-HMAC-SHA256 把口令拉伸成 64 字节密钥材料（加密密钥 + 校验密钥）。"
                                     "迭代次数越高越难暴力破解，默认 120000 次，可在设置里调整。"));
    knowledge_.insert(QStringLiteral("github token"),
                      QStringLiteral("GitHub 个人访问令牌（PAT）在 Settings → Developer settings → Personal access tokens 生成，"
                                     "建议只勾选 repo 权限。令牌只保存在本机配置中。"));
    knowledge_.insert(QStringLiteral("pat"),
                      QStringLiteral("PAT 是 GitHub 的个人访问令牌，用于代替密码调用 REST API。本工具箱把它保存在本地 QSettings 中。"));
    knowledge_.insert(QStringLiteral("神经网络"),
                      QStringLiteral("本工具箱内置的是全连接多层感知机（MLP）：输入层 → 若干隐藏层 → 输出层，"
                                     "用反向传播 + 小批量梯度下降训练，支持 relu / tanh / sigmoid 激活，纯本地计算。"));
    knowledge_.insert(QStringLiteral("机器学习"),
                      QStringLiteral("“训练模型”页面可以导入 CSV 数据集，自定义隐藏层、学习率、批大小、轮次等超参数，"
                                     "训练完成后可保存为 JSON 模型文件并直接用于预测。"));
    knowledge_.insert(QStringLiteral("relu"),
                      QStringLiteral("ReLU 激活函数为 max(0, x)，计算快、能缓解梯度消失，是隐藏层最常用的默认选择。"));
    knowledge_.insert(QStringLiteral("softmax"),
                      QStringLiteral("Softmax 把输出层的原始分数变成概率分布，配合交叉熵损失用于多分类任务。"));
    knowledge_.insert(QStringLiteral("学习率"),
                      QStringLiteral("学习率决定每步参数更新的幅度。太大容易发散（损失变 NaN），太小收敛很慢；"
                                     "常见起点 0.01 ~ 0.1，配合动量 0.9 使用。"));
    knowledge_.insert(QStringLiteral("过拟合"),
                      QStringLiteral("过拟合表现为训练集表现很好但测试集变差。可以增大 L2 正则、减少隐藏层规模、增加数据量，"
                                     "或降低训练轮次。"));
    knowledge_.insert(QStringLiteral("轮次"),
                      QStringLiteral("一轮（epoch）表示完整遍历一次训练集。训练曲线上的损失应在若干轮后趋于平稳。"));
    knowledge_.insert(QStringLiteral("桌面宠物"),
                      QStringLiteral("桌面宠物在「设置 → 桌面宠物」里打开，默认关闭；它是无边框透明置顶窗口，可拖动，右键菜单可以关闭。"));
    knowledge_.insert(QStringLiteral("翻译"),
                      QStringLiteral("翻译功能完全离线：内置中英词库 + 最长匹配分词 + 词形还原，可在设置里加载自定义 JSON 词库扩充领域词汇。"));
    knowledge_.insert(QStringLiteral("batng"),
                      QStringLiteral("batng_box 是一个本地优先的桌面工具箱：加密解密、离线翻译、AI 智能体、GitHub 管理、模型训练，"
                                     "加一个可选的桌面宠物。"));
    knowledge_.insert(QStringLiteral("base64"),
                      QStringLiteral("Base64 只是编码不是加密，任何人都能还原；需要保密请使用 AES 加密功能。"));
}

QStringList LocalAgent::capabilities() const
{
    return {
        QStringLiteral("计算任意表达式：`计算 (3+5)*2`、`计算 sqrt(2)+log(100)`"),
        QStringLiteral("离线翻译：`翻译 今天天气很好`、`translate hello world`"),
        QStringLiteral("哈希摘要：`sha256 abc`、`md5 abc`"),
        QStringLiteral("编解码：`base64 编码 hello`、`base64 解码 aGVsbG8=`"),
        QStringLiteral("生成口令：`随机密码 16`"),
        QStringLiteral("时间信息：`现在几点`、`今天星期几`"),
        QStringLiteral("知识问答：`AES 是什么`、`说说 PBKDF2`、`什么是过拟合`"),
        QStringLiteral("接入在线大模型后可直接自由对话（设置 → AI Agent）"),
    };
}

QString LocalAgent::tryMath(const QString &input)
{
    static const QRegularExpression lead(
        QStringLiteral("^(计算|算一下|帮我算|算算|算|calc|calculate)\\s*[:：]?\\s*"),
        QRegularExpression::CaseInsensitiveOption);
    static const QRegularExpression trail(
        QStringLiteral("[\\s=]*(等于多少|等于几|是多少|等于)?[\\s?？]*$"));

    QString expr = input.trimmed();
    expr.remove(lead);
    expr.remove(trail);

    if (expr.isEmpty())
        return QString();
    if (!expr.contains(QRegularExpression(QStringLiteral("[0-9]"))))
        return QString();
    if (!expr.contains(QRegularExpression(QStringLiteral("[+\\-*/%^()]|sqrt|abs|sin|cos|tan|log|ln|exp|floor|ceil|round"))))
        return QString();

    double value = 0.0;
    MathParser parser(expr);
    if (!parser.parse(&value) || !std::isfinite(value))
        return QString();
    return QStringLiteral("计算结果：%1 = **%2**").arg(expr, formatNumber(value));
}

QString LocalAgent::tryKnowledge(const QString &input) const
{
    const QString lower = input.toLower();
    QStringList keys = knowledge_.keys();
    keys.sort(); // 保证结果稳定
    for (const QString &k : keys) {
        if (lower.contains(k))
            return knowledge_.value(k);
    }
    return QString();
}

QString LocalAgent::respond(const QString &rawInput, QString *toolTag)
{
    const QString input = rawInput.trimmed();
    auto setTool = [toolTag](const QString &t) {
        if (toolTag)
            *toolTag = t;
    };

    if (input.isEmpty()) {
        setTool(QStringLiteral("chat"));
        return QStringLiteral("我在。可以让我算数、翻译、生成密码，或者聊聊这个工具箱怎么用。");
    }

    const QString lower = input.toLower();

    // 问候 / 帮助
    if (lower == QLatin1String("help") || input.contains(QStringLiteral("帮助"))
        || input.contains(QStringLiteral("能做什么")) || input.contains(QStringLiteral("功能"))) {
        setTool(QStringLiteral("help"));
        return QStringLiteral("我是 batng_box 的本地助手，断网也能用这些能力：\n\n- ")
               + capabilities().join(QStringLiteral("\n- "));
    }
    if (lower.startsWith(QLatin1String("hi")) || lower.startsWith(QLatin1String("hello"))
        || input.startsWith(QStringLiteral("你好")) || input.startsWith(QStringLiteral("嗨"))) {
        setTool(QStringLiteral("chat"));
        return QStringLiteral("你好！我是 batng_box 内置助手。试试「计算 12*8」「翻译 你好世界」或者问「AES 是什么」。");
    }

    // 时间 / 日期
    if (input.contains(QStringLiteral("几点")) || input.contains(QStringLiteral("时间"))
        || lower.contains(QLatin1String("time"))) {
        setTool(QStringLiteral("time"));
        const QDateTime now = QDateTime::currentDateTime();
        return QStringLiteral("现在是 %1（%2）").arg(now.toString(QStringLiteral("yyyy-MM-dd HH:mm:ss")),
                                                   now.toString(QStringLiteral("dddd")));
    }
    if (input.contains(QStringLiteral("星期")) || input.contains(QStringLiteral("周几"))
        || input.contains(QStringLiteral("日期"))) {
        setTool(QStringLiteral("time"));
        const QDateTime now = QDateTime::currentDateTime();
        return QStringLiteral("今天是 %1，%2").arg(now.toString(QStringLiteral("yyyy年M月d日")),
                                                  now.toString(QStringLiteral("dddd")));
    }

    // 随机密码
    if (input.contains(QStringLiteral("密码")) && (input.contains(QStringLiteral("随机"))
                                                    || input.contains(QStringLiteral("生成")))) {
        const QRegularExpression numRe(QStringLiteral("(\\d{1,3})"));
        const auto m = numRe.match(input);
        int len = m.hasMatch() ? m.captured(1).toInt() : 16;
        setTool(QStringLiteral("password"));
        return QStringLiteral("已生成 %1 位随机密码（可直接复制）：\n\n`%2`")
            .arg(len)
            .arg(Crypto::randomPassword(len, true, true));
    }

    // Base64
    if (lower.contains(QLatin1String("base64"))) {
        setTool(QStringLiteral("base64"));
        QString payload = stripPrefix(input, {QStringLiteral("base64"), QStringLiteral("Base64")});
        bool decode = payload.contains(QStringLiteral("解码")) || payload.contains(QStringLiteral("decode"));
        payload = stripPrefix(payload, {QStringLiteral("编码"), QStringLiteral("解码"), QStringLiteral("encode"),
                                        QStringLiteral("decode"), QStringLiteral(":")});
        if (payload.isEmpty())
            return QStringLiteral("用法：base64 编码 hello / base64 解码 aGVsbG8=");
        if (decode) {
            const QByteArray raw = QByteArray::fromBase64(payload.toUtf8());
            return QStringLiteral("解码结果：\n\n`%1`").arg(QString::fromUtf8(raw));
        }
        return QStringLiteral("编码结果：\n\n`%1`").arg(QString::fromUtf8(payload.toUtf8().toBase64()));
    }

    // 哈希
    if (lower.contains(QLatin1String("sha256")) || lower.contains(QLatin1String("md5"))
        || lower.contains(QLatin1String("hash")) || input.contains(QStringLiteral("哈希"))) {
        setTool(QStringLiteral("hash"));
        const bool md5 = lower.contains(QLatin1String("md5"));
        QString payload = input;
        payload.remove(QRegularExpression(QStringLiteral("(?i)(md5|sha256|hash|哈希|摘要)")));
        payload = stripPrefix(payload, {QStringLiteral(":")});
        if (payload.trimmed().isEmpty())
            return QStringLiteral("用法：sha256 需要计算的文本");
        const QByteArray data = payload.toUtf8();
        const QString hex = md5 ? QString::fromLatin1(QCryptographicHash::hash(data, QCryptographicHash::Md5).toHex())
                                : QString::fromLatin1(Crypto::sha256(data).toHex());
        return QStringLiteral("%1 摘要：\n\n`%2`").arg(md5 ? QStringLiteral("MD5") : QStringLiteral("SHA-256"), hex);
    }

    // 翻译
    if (lower.startsWith(QLatin1String("translate")) || input.startsWith(QStringLiteral("翻译"))) {
        setTool(QStringLiteral("translate"));
        QString payload = stripPrefix(input, {QStringLiteral("翻译"), QStringLiteral("translate"),
                                              QStringLiteral("成英文"), QStringLiteral("成中文")});
        if (payload.isEmpty())
            return QStringLiteral("用法：翻译 今天天气很好");
        const QString out = translator_ ? translator_->translateAuto(payload) : QString();
        if (out.isEmpty())
            return QStringLiteral("没有可翻译的内容。");
        return QStringLiteral("翻译结果：\n\n%1").arg(out);
    }

    // 计算
    const QString math = tryMath(input);
    if (!math.isEmpty()) {
        setTool(QStringLiteral("math"));
        return math;
    }

    // 知识库
    const QString knowledge = tryKnowledge(input);
    if (!knowledge.isEmpty()) {
        setTool(QStringLiteral("knowledge"));
        return knowledge;
    }

    // 兜底：仍然尝试离线翻译，给出可执行建议
    setTool(QStringLiteral("chat"));
    const QString maybe = translator_ ? translator_->translateAuto(input) : QString();
    QString reply = QStringLiteral("离线模式下我没有把握回答这个问题。");
    if (!maybe.isEmpty() && maybe != input)
        reply += QStringLiteral("\n\n不过可以给你一个离线直译参考：\n> %1").arg(maybe);
    reply += QStringLiteral("\n\n我确定能做的是：\n- ") + capabilities().mid(0, 6).join(QStringLiteral("\n- "));
    reply += QStringLiteral("\n\n如果需要真正的自由对话，请在「设置 → AI Agent」中填入你自己的 API。");
    return reply;
}

// ------------------------------------------------------------------- AgentApi

AgentApi::AgentApi(QObject *parent) : QObject(parent), nam_(new QNetworkAccessManager(this)) {}

bool AgentApi::configured()
{
    return !Settings::aiBaseUrl().trimmed().isEmpty() && !Settings::aiApiKey().trimmed().isEmpty();
}

QString AgentApi::endpoint()
{
    QString base = Settings::aiBaseUrl().trimmed();
    while (base.endsWith(QLatin1Char('/')))
        base.chop(1);
    if (base.endsWith(QLatin1String("/chat/completions")))
        return base;
    if (!base.contains(QLatin1String("/v1")))
        base += QStringLiteral("/v1");
    return base + QStringLiteral("/chat/completions");
}

void AgentApi::ask(const QJsonArray &messages)
{
    if (busy_) {
        emit failed(QStringLiteral("上一个请求还在进行中"));
        return;
    }
    if (!configured()) {
        emit failed(QStringLiteral("尚未配置 API，请到「设置 → AI Agent」填写 Base URL 与 API Key"));
        return;
    }

    QJsonObject body;
    body.insert(QStringLiteral("model"), Settings::aiModel().isEmpty() ? QStringLiteral("gpt-4o-mini")
                                                                       : Settings::aiModel());
    body.insert(QStringLiteral("messages"), messages);
    body.insert(QStringLiteral("temperature"), Settings::aiTemperature());
    body.insert(QStringLiteral("stream"), false);

    QNetworkRequest req{QUrl(endpoint())};
    req.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/json"));
    req.setRawHeader("Authorization", QByteArray("Bearer ") + Settings::aiApiKey().toUtf8());

    busy_ = true;
    QNetworkReply *reply = nam_->post(req, QJsonDocument(body).toJson(QJsonDocument::Compact));
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        busy_ = false;
        const QByteArray payload = reply->readAll();
        const QJsonDocument doc = QJsonDocument::fromJson(payload);
        if (reply->error() != QNetworkReply::NoError) {
            QString detail = doc.object().value(QStringLiteral("error")).toObject()
                                 .value(QStringLiteral("message")).toString();
            if (detail.isEmpty())
                detail = reply->errorString();
            emit failed(QStringLiteral("请求失败：%1").arg(detail));
            reply->deleteLater();
            return;
        }
        const QJsonArray choices = doc.object().value(QStringLiteral("choices")).toArray();
        if (choices.isEmpty()) {
            emit failed(QStringLiteral("响应格式异常（没有 choices 字段）"));
            reply->deleteLater();
            return;
        }
        const QString text = choices.first().toObject().value(QStringLiteral("message")).toObject()
                                 .value(QStringLiteral("content")).toString();
        const QString model = doc.object().value(QStringLiteral("model")).toString(Settings::aiModel());
        emit answered(text.trimmed(), model);
        reply->deleteLater();
    });
}
