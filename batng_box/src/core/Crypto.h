#pragma once

#include <QByteArray>
#include <QString>

// 口令加密：AES-256-CTR + HMAC-SHA256（encrypt-then-MAC），密钥由 PBKDF2-HMAC-SHA256 派生。
// 容器格式：magic(4) | version(1) | iterations(4, BE) | salt(16) | iv(16) | ciphertext | tag(32)
namespace Crypto {

constexpr int kDefaultIterations = 120000;
constexpr int kMinIterations = 10000;
constexpr int kMaxIterations = 2000000;

QByteArray pbkdf2Sha256(const QByteArray &password, const QByteArray &salt, int iterations, int keyLen);
QByteArray hmacSha256(const QByteArray &key, const QByteArray &message);
QByteArray sha256(const QByteArray &data);
bool constantTimeEquals(const QByteArray &a, const QByteArray &b);

QByteArray encrypt(const QByteArray &plain, const QString &password, int iterations, QString *error = nullptr);
QByteArray decrypt(const QByteArray &blob, const QString &password, QString *error = nullptr);

bool encryptFile(const QString &inPath, const QString &outPath, const QString &password,
                 int iterations, QString *error = nullptr);
bool decryptFile(const QString &inPath, const QString &outPath, const QString &password,
                 QString *error = nullptr);

bool isContainer(const QByteArray &data);

QString randomPassword(int length, bool digits, bool symbols);

} // namespace Crypto
