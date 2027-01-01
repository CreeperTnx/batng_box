#include "core/Crypto.h"

#include "core/Aes.h"

#include <QCryptographicHash>
#include <QFile>
#include <QFileInfo>
#include <QMessageAuthenticationCode>
#include <QRandomGenerator>
#include <QTemporaryFile>

#include <cstring>

namespace {

const char kMagic[4] = {'B', 'B', 'X', '1'};
constexpr int kVersion = 1;
constexpr int kSaltLen = 16;
constexpr int kIvLen = 16;
constexpr int kTagLen = 32;
constexpr int kHeaderLen = 4 + 1 + 4 + kSaltLen + kIvLen; // 41
constexpr int kChunk = 256 * 1024;

void appendU32(QByteArray &out, quint32 v)
{
    out.append(static_cast<char>((v >> 24) & 0xff));
    out.append(static_cast<char>((v >> 16) & 0xff));
    out.append(static_cast<char>((v >> 8) & 0xff));
    out.append(static_cast<char>(v & 0xff));
}

quint32 readU32(const char *p)
{
    return (quint32(quint8(p[0])) << 24) | (quint32(quint8(p[1])) << 16)
         | (quint32(quint8(p[2])) << 8) | quint32(quint8(p[3]));
}

QByteArray randomBytes(int n)
{
    QByteArray b(n, Qt::Uninitialized);
    for (int i = 0; i < n; ++i)
        b[i] = static_cast<char>(QRandomGenerator::system()->bounded(256));
    return b;
}

struct Keys
{
    QByteArray enc;
    QByteArray mac;
};

Keys deriveKeys(const QByteArray &password, const QByteArray &salt, int iterations)
{
    const QByteArray raw = Crypto::pbkdf2Sha256(password, salt, iterations, 64);
    return {raw.left(32), raw.mid(32, 32)};
}

QByteArray buildHeader(const QByteArray &salt, const QByteArray &iv, int iterations)
{
    QByteArray h;
    h.append(kMagic, 4);
    h.append(static_cast<char>(kVersion));
    appendU32(h, static_cast<quint32>(iterations));
    h.append(salt);
    h.append(iv);
    return h;
}

} // namespace

namespace Crypto {

QByteArray hmacSha256(const QByteArray &key, const QByteArray &message)
{
    QMessageAuthenticationCode mac(QCryptographicHash::Sha256, key);
    mac.addData(message);
    return mac.result();
}

QByteArray sha256(const QByteArray &data)
{
    return QCryptographicHash::hash(data, QCryptographicHash::Sha256);
}

QByteArray pbkdf2Sha256(const QByteArray &password, const QByteArray &salt, int iterations, int keyLen)
{
    if (iterations < 1)
        iterations = 1;
    const int hLen = 32;
    const int blocks = (keyLen + hLen - 1) / hLen;

    QByteArray derived;
    derived.reserve(blocks * hLen);
    for (int block = 1; block <= blocks; ++block) {
        QByteArray idx;
        appendU32(idx, static_cast<quint32>(block));
        QByteArray u = hmacSha256(password, salt + idx);
        QByteArray t = u;
        for (int i = 1; i < iterations; ++i) {
            u = hmacSha256(password, u);
            for (int k = 0; k < t.size(); ++k)
                t[k] = static_cast<char>(t[k] ^ u[k]);
        }
        derived.append(t);
    }
    return derived.left(keyLen);
}

bool constantTimeEquals(const QByteArray &a, const QByteArray &b)
{
    if (a.size() != b.size())
        return false;
    quint8 diff = 0;
    for (int i = 0; i < a.size(); ++i)
        diff |= static_cast<quint8>(a[i] ^ b[i]);
    return diff == 0;
}

bool isContainer(const QByteArray &data)
{
    return data.size() >= 4 && std::memcmp(data.constData(), kMagic, 4) == 0;
}

QByteArray encrypt(const QByteArray &plain, const QString &password, int iterations, QString *error)
{
    if (password.isEmpty()) {
        if (error)
            *error = QStringLiteral("密码不能为空");
        return {};
    }
    if (iterations < kMinIterations)
        iterations = kMinIterations;

    const QByteArray salt = randomBytes(kSaltLen);
    const QByteArray iv = randomBytes(kIvLen);
    const Keys keys = deriveKeys(password.toUtf8(), salt, iterations);
    const QByteArray header = buildHeader(salt, iv, iterations);

    AesCtr ctr(keys.enc, iv);
    QByteArray cipher = ctr.process(plain);

    QByteArray out = header + cipher;
    out.append(hmacSha256(keys.mac, out));
    return out;
}

QByteArray decrypt(const QByteArray &blob, const QString &password, QString *error)
{
    if (blob.size() < kHeaderLen + kTagLen) {
        if (error)
            *error = QStringLiteral("数据长度不足，不是有效的 batng_box 密文");
        return {};
    }
    if (!isContainer(blob)) {
        if (error)
            *error = QStringLiteral("文件头不匹配，不是 batng_box 密文");
        return {};
    }
    if (static_cast<quint8>(blob[4]) != kVersion) {
        if (error)
            *error = QStringLiteral("不支持的密文版本");
        return {};
    }

    const int iterations = static_cast<int>(readU32(blob.constData() + 5));
    if (iterations < 1 || iterations > kMaxIterations) {
        if (error)
            *error = QStringLiteral("密文中的迭代次数异常");
        return {};
    }

    const QByteArray salt = blob.mid(9, kSaltLen);
    const QByteArray iv = blob.mid(9 + kSaltLen, kIvLen);
    const QByteArray header = blob.left(kHeaderLen);
    const QByteArray cipher = blob.mid(kHeaderLen, blob.size() - kHeaderLen - kTagLen);
    const QByteArray tag = blob.right(kTagLen);

    const Keys keys = deriveKeys(password.toUtf8(), salt, iterations);
    if (!constantTimeEquals(hmacSha256(keys.mac, header + cipher), tag)) {
        if (error)
            *error = QStringLiteral("校验失败：密码错误或数据已被篡改");
        return {};
    }

    AesCtr ctr(keys.enc, iv);
    return ctr.process(cipher);
}

bool encryptFile(const QString &inPath, const QString &outPath, const QString &password,
                 int iterations, QString *error)
{
    if (password.isEmpty()) {
        if (error)
            *error = QStringLiteral("密码不能为空");
        return false;
    }
    if (iterations < kMinIterations)
        iterations = kMinIterations;

    QFile in(inPath);
    if (!in.open(QIODevice::ReadOnly)) {
        if (error)
            *error = QStringLiteral("无法读取源文件：%1").arg(in.errorString());
        return false;
    }
    QFile out(outPath);
    if (!out.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        if (error)
            *error = QStringLiteral("无法写入目标文件：%1").arg(out.errorString());
        return false;
    }

    const QByteArray salt = randomBytes(kSaltLen);
    const QByteArray iv = randomBytes(kIvLen);
    const Keys keys = deriveKeys(password.toUtf8(), salt, iterations);
    const QByteArray header = buildHeader(salt, iv, iterations);

    out.write(header);
    QMessageAuthenticationCode mac(QCryptographicHash::Sha256, keys.mac);
    mac.addData(header);

    AesCtr ctr(keys.enc, iv);
    while (!in.atEnd()) {
        const QByteArray chunk = in.read(kChunk);
        if (chunk.isEmpty())
            break;
        const QByteArray cipher = ctr.process(chunk);
        mac.addData(cipher);
        out.write(cipher);
    }
    out.write(mac.result());
    out.flush();
    return true;
}

bool decryptFile(const QString &inPath, const QString &outPath, const QString &password, QString *error)
{
    QFile in(inPath);
    if (!in.open(QIODevice::ReadOnly)) {
        if (error)
            *error = QStringLiteral("无法读取密文文件：%1").arg(in.errorString());
        return false;
    }
    const qint64 total = in.size();
    if (total < kHeaderLen + kTagLen) {
        if (error)
            *error = QStringLiteral("文件太小，不是有效的 batng_box 密文");
        return false;
    }

    const QByteArray header = in.read(kHeaderLen);
    if (!isContainer(header) || static_cast<quint8>(header[4]) != kVersion) {
        if (error)
            *error = QStringLiteral("文件头不匹配，不是有效的 batng_box 密文");
        return false;
    }
    const int iterations = static_cast<int>(readU32(header.constData() + 5));
    if (iterations < 1 || iterations > kMaxIterations) {
        if (error)
            *error = QStringLiteral("密文中的迭代次数异常");
        return false;
    }
    const QByteArray salt = header.mid(9, kSaltLen);
    const QByteArray iv = header.mid(9 + kSaltLen, kIvLen);
    const Keys keys = deriveKeys(password.toUtf8(), salt, iterations);

    in.seek(total - kTagLen);
    const QByteArray storedTag = in.read(kTagLen);
    in.seek(kHeaderLen);

    QTemporaryFile tmp(QStringLiteral("%1.tmp").arg(outPath));
    tmp.setAutoRemove(false);
    if (!tmp.open()) {
        if (error)
            *error = QStringLiteral("无法创建临时文件：%1").arg(tmp.errorString());
        return false;
    }

    QMessageAuthenticationCode mac(QCryptographicHash::Sha256, keys.mac);
    mac.addData(header);

    AesCtr ctr(keys.enc, iv);
    qint64 remaining = total - kHeaderLen - kTagLen;
    while (remaining > 0) {
        const QByteArray chunk = in.read(qMin<qint64>(kChunk, remaining));
        if (chunk.isEmpty())
            break;
        remaining -= chunk.size();
        mac.addData(chunk);
        tmp.write(ctr.process(chunk));
    }

    const QByteArray computed = mac.result();
    tmp.close();

    if (!constantTimeEquals(computed, storedTag)) {
        tmp.remove();
        if (error)
            *error = QStringLiteral("校验失败：密码错误或文件已被篡改");
        return false;
    }

    QFile::remove(outPath);
    if (!tmp.rename(outPath)) {
        tmp.remove();
        if (error)
            *error = QStringLiteral("无法生成输出文件：%1").arg(outPath);
        return false;
    }
    return true;
}

QString randomPassword(int length, bool digits, bool symbols)
{
    QString alphabet = QStringLiteral("abcdefghijkmnopqrstuvwxyzABCDEFGHJKLMNPQRSTUVWXYZ");
    if (digits)
        alphabet += QStringLiteral("23456789");
    if (symbols)
        alphabet += QStringLiteral("!@#$%^&*-_=+?");

    length = qBound(4, length, 128);
    QString out;
    out.reserve(length);
    for (int i = 0; i < length; ++i)
        out.append(alphabet.at(QRandomGenerator::system()->bounded(alphabet.size())));
    return out;
}

} // namespace Crypto
