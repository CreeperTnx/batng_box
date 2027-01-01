#pragma once

#include <QByteArray>
#include <QtGlobal>

// 零依赖的 AES-256 实现（FIPS-197），CTR 计数模式。
// 工具箱需要跨 Windows / macOS / Linux 分发，自实现可避免额外动态库依赖。
class Aes256
{
public:
    Aes256();
    explicit Aes256(const QByteArray &key32);

    void setKey(const QByteArray &key32);
    void encryptBlock(const quint8 in[16], quint8 out[16]) const;
    void decryptBlock(const quint8 in[16], quint8 out[16]) const;

private:
    quint8 roundKeys_[240] = {0};
    int rounds_ = 14;
    bool ready_ = false;
};

// 有状态的 CTR 流加密器，可分块处理任意长度数据。
class AesCtr
{
public:
    AesCtr(const QByteArray &key32, const QByteArray &iv16);

    QByteArray process(const QByteArray &data);
    void setCounter(const QByteArray &iv16);

private:
    void refill();

    Aes256 aes_;
    quint8 counter_[16] = {0};
    quint8 stream_[16] = {0};
    int streamPos_ = 16;
};
