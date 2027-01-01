#include "core/Aes.h"

#include <cstring>

namespace {

const quint8 kSbox[256] = {
    0x63, 0x7c, 0x77, 0x7b, 0xf2, 0x6b, 0x6f, 0xc5, 0x30, 0x01, 0x67, 0x2b, 0xfe, 0xd7, 0xab, 0x76,
    0xca, 0x82, 0xc9, 0x7d, 0xfa, 0x59, 0x47, 0xf0, 0xad, 0xd4, 0xa2, 0xaf, 0x9c, 0xa4, 0x72, 0xc0,
    0xb7, 0xfd, 0x93, 0x26, 0x36, 0x3f, 0xf7, 0xcc, 0x34, 0xa5, 0xe5, 0xf1, 0x71, 0xd8, 0x31, 0x15,
    0x04, 0xc7, 0x23, 0xc3, 0x18, 0x96, 0x05, 0x9a, 0x07, 0x12, 0x80, 0xe2, 0xeb, 0x27, 0xb2, 0x75,
    0x09, 0x83, 0x2c, 0x1a, 0x1b, 0x6e, 0x5a, 0xa0, 0x52, 0x3b, 0xd6, 0xb3, 0x29, 0xe3, 0x2f, 0x84,
    0x53, 0xd1, 0x00, 0xed, 0x20, 0xfc, 0xb1, 0x5b, 0x6a, 0xcb, 0xbe, 0x39, 0x4a, 0x4c, 0x58, 0xcf,
    0xd0, 0xef, 0xaa, 0xfb, 0x43, 0x4d, 0x33, 0x85, 0x45, 0xf9, 0x02, 0x7f, 0x50, 0x3c, 0x9f, 0xa8,
    0x51, 0xa3, 0x40, 0x8f, 0x92, 0x9d, 0x38, 0xf5, 0xbc, 0xb6, 0xda, 0x21, 0x10, 0xff, 0xf3, 0xd2,
    0xcd, 0x0c, 0x13, 0xec, 0x5f, 0x97, 0x44, 0x17, 0xc4, 0xa7, 0x7e, 0x3d, 0x64, 0x5d, 0x19, 0x73,
    0x60, 0x81, 0x4f, 0xdc, 0x22, 0x2a, 0x90, 0x88, 0x46, 0xee, 0xb8, 0x14, 0xde, 0x5e, 0x0b, 0xdb,
    0xe0, 0x32, 0x3a, 0x0a, 0x49, 0x06, 0x24, 0x5c, 0xc2, 0xd3, 0xac, 0x62, 0x91, 0x95, 0xe4, 0x79,
    0xe7, 0xc8, 0x37, 0x6d, 0x8d, 0xd5, 0x4e, 0xa9, 0x6c, 0x56, 0xf4, 0xea, 0x65, 0x7a, 0xae, 0x08,
    0xba, 0x78, 0x25, 0x2e, 0x1c, 0xa6, 0xb4, 0xc6, 0xe8, 0xdd, 0x74, 0x1f, 0x4b, 0xbd, 0x8b, 0x8a,
    0x70, 0x3e, 0xb5, 0x66, 0x48, 0x03, 0xf6, 0x0e, 0x61, 0x35, 0x57, 0xb9, 0x86, 0xc1, 0x1d, 0x9e,
    0xe1, 0xf8, 0x98, 0x11, 0x69, 0xd9, 0x8e, 0x94, 0x9b, 0x1e, 0x87, 0xe9, 0xce, 0x55, 0x28, 0xdf,
    0x8c, 0xa1, 0x89, 0x0d, 0xbf, 0xe6, 0x42, 0x68, 0x41, 0x99, 0x2d, 0x0f, 0xb0, 0x54, 0xbb, 0x16
};

quint8 gInvSbox[256];
bool gTablesReady = false;

void ensureTables()
{
    if (gTablesReady)
        return;
    for (int i = 0; i < 256; ++i)
        gInvSbox[kSbox[i]] = static_cast<quint8>(i);
    gTablesReady = true;
}

inline quint8 xtime(quint8 a)
{
    return static_cast<quint8>((a << 1) ^ ((a & 0x80) ? 0x1b : 0x00));
}

inline quint8 gmul(quint8 a, quint8 b)
{
    quint8 p = 0;
    for (int i = 0; i < 8; ++i) {
        if (b & 1)
            p ^= a;
        const bool hi = (a & 0x80) != 0;
        a = static_cast<quint8>(a << 1);
        if (hi)
            a ^= 0x1b;
        b >>= 1;
    }
    return p;
}

void subBytes(quint8 *s)
{
    for (int i = 0; i < 16; ++i)
        s[i] = kSbox[s[i]];
}

void invSubBytes(quint8 *s)
{
    for (int i = 0; i < 16; ++i)
        s[i] = gInvSbox[s[i]];
}

void shiftRows(quint8 *s)
{
    quint8 t[16];
    for (int c = 0; c < 4; ++c)
        for (int r = 0; r < 4; ++r)
            t[r + 4 * c] = s[r + 4 * ((c + r) & 3)];
    std::memcpy(s, t, 16);
}

void invShiftRows(quint8 *s)
{
    quint8 t[16];
    for (int c = 0; c < 4; ++c)
        for (int r = 0; r < 4; ++r)
            t[r + 4 * ((c + r) & 3)] = s[r + 4 * c];
    std::memcpy(s, t, 16);
}

void mixColumns(quint8 *s)
{
    for (int c = 0; c < 4; ++c) {
        quint8 *col = s + 4 * c;
        const quint8 a0 = col[0], a1 = col[1], a2 = col[2], a3 = col[3];
        col[0] = static_cast<quint8>(xtime(a0) ^ (xtime(a1) ^ a1) ^ a2 ^ a3);
        col[1] = static_cast<quint8>(a0 ^ xtime(a1) ^ (xtime(a2) ^ a2) ^ a3);
        col[2] = static_cast<quint8>(a0 ^ a1 ^ xtime(a2) ^ (xtime(a3) ^ a3));
        col[3] = static_cast<quint8>((xtime(a0) ^ a0) ^ a1 ^ a2 ^ xtime(a3));
    }
}

void invMixColumns(quint8 *s)
{
    for (int c = 0; c < 4; ++c) {
        quint8 *col = s + 4 * c;
        const quint8 a0 = col[0], a1 = col[1], a2 = col[2], a3 = col[3];
        col[0] = static_cast<quint8>(gmul(a0, 0x0e) ^ gmul(a1, 0x0b) ^ gmul(a2, 0x0d) ^ gmul(a3, 0x09));
        col[1] = static_cast<quint8>(gmul(a0, 0x09) ^ gmul(a1, 0x0e) ^ gmul(a2, 0x0b) ^ gmul(a3, 0x0d));
        col[2] = static_cast<quint8>(gmul(a0, 0x0d) ^ gmul(a1, 0x09) ^ gmul(a2, 0x0e) ^ gmul(a3, 0x0b));
        col[3] = static_cast<quint8>(gmul(a0, 0x0b) ^ gmul(a1, 0x0d) ^ gmul(a2, 0x09) ^ gmul(a3, 0x0e));
    }
}

} // namespace

Aes256::Aes256()
{
    ensureTables();
}

Aes256::Aes256(const QByteArray &key32)
{
    ensureTables();
    setKey(key32);
}

void Aes256::setKey(const QByteArray &key32)
{
    if (key32.size() != 32)
        return;
    const quint8 *k = reinterpret_cast<const quint8 *>(key32.constData());
    std::memcpy(roundKeys_, k, 32);

    rounds_ = 14;
    quint8 rcon = 0x01;
    for (int i = 32; i < 240; i += 4) {
        quint8 t[4] = {roundKeys_[i - 4], roundKeys_[i - 3], roundKeys_[i - 2], roundKeys_[i - 1]};
        const int word = i / 4;
        if (word % 8 == 0) {
            const quint8 tmp = t[0];
            t[0] = kSbox[t[1]];
            t[1] = kSbox[t[2]];
            t[2] = kSbox[t[3]];
            t[3] = kSbox[tmp];
            t[0] ^= rcon;
            rcon = xtime(rcon);
        } else if (word % 8 == 4) {
            for (int j = 0; j < 4; ++j)
                t[j] = kSbox[t[j]];
        }
        for (int j = 0; j < 4; ++j)
            roundKeys_[i + j] = roundKeys_[i - 32 + j] ^ t[j];
    }
    ready_ = true;
}

void Aes256::encryptBlock(const quint8 in[16], quint8 out[16]) const
{
    if (!ready_)
        return;
    quint8 s[16];
    std::memcpy(s, in, 16);

    for (int i = 0; i < 16; ++i)
        s[i] ^= roundKeys_[i];

    for (int round = 1; round < rounds_; ++round) {
        subBytes(s);
        shiftRows(s);
        mixColumns(s);
        for (int i = 0; i < 16; ++i)
            s[i] ^= roundKeys_[16 * round + i];
    }

    subBytes(s);
    shiftRows(s);
    for (int i = 0; i < 16; ++i)
        s[i] ^= roundKeys_[16 * rounds_ + i];

    std::memcpy(out, s, 16);
}

void Aes256::decryptBlock(const quint8 in[16], quint8 out[16]) const
{
    if (!ready_)
        return;
    quint8 s[16];
    std::memcpy(s, in, 16);

    for (int i = 0; i < 16; ++i)
        s[i] ^= roundKeys_[16 * rounds_ + i];

    for (int round = rounds_ - 1; round > 0; --round) {
        invShiftRows(s);
        invSubBytes(s);
        for (int i = 0; i < 16; ++i)
            s[i] ^= roundKeys_[16 * round + i];
        invMixColumns(s);
    }

    invShiftRows(s);
    invSubBytes(s);
    for (int i = 0; i < 16; ++i)
        s[i] ^= roundKeys_[i];

    std::memcpy(out, s, 16);
}

AesCtr::AesCtr(const QByteArray &key32, const QByteArray &iv16)
    : aes_(key32)
{
    setCounter(iv16);
}

void AesCtr::setCounter(const QByteArray &iv16)
{
    std::memset(counter_, 0, 16);
    const int n = qMin(16, iv16.size());
    std::memcpy(counter_, iv16.constData(), static_cast<size_t>(n));
    streamPos_ = 16;
}

void AesCtr::refill()
{
    aes_.encryptBlock(counter_, stream_);
    streamPos_ = 0;
    for (int i = 15; i >= 0; --i) {
        if (++counter_[i] != 0)
            break;
    }
}

QByteArray AesCtr::process(const QByteArray &data)
{
    QByteArray out(data.size(), Qt::Uninitialized);
    const char *src = data.constData();
    char *dst = out.data();
    for (int i = 0; i < data.size(); ++i) {
        if (streamPos_ >= 16)
            refill();
        dst[i] = static_cast<char>(static_cast<quint8>(src[i]) ^ stream_[streamPos_++]);
    }
    return out;
}
