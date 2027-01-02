#include "core/Aes.h"
#include "core/Crypto.h"
#include "core/Mlp.h"
#include "core/Translator.h"
#include "core/Updater.h"
#include "ui/MainWindow.h"
#include "ui/Theme.h"

#include <QApplication>
#include <QByteArray>
#include <QFile>
#include <QTemporaryDir>
#include <QTimer>

#include <cstdio>
#include <cstring>
#include <random>

namespace {

int gFailures = 0;

void check(const QString &name, bool ok, const QString &detail = QString())
{
    if (ok) {
        std::printf("[PASS] %s\n", qPrintable(name));
    } else {
        std::printf("[FAIL] %s %s\n", qPrintable(name), qPrintable(detail));
        ++gFailures;
    }
}

QByteArray hexToBytes(const QByteArray &hex)
{
    return QByteArray::fromHex(hex);
}

int runSelfTest()
{
    std::printf("batng_box 自检\n----------------\n");

    // 1. AES-256 FIPS-197 测试向量
    {
        const QByteArray key = hexToBytes("000102030405060708090a0b0c0d0e0f101112131415161718191a1b1c1d1e1f");
        const QByteArray plain = hexToBytes("00112233445566778899aabbccddeeff");
        quint8 in[16], out[16];
        std::memcpy(in, plain.constData(), 16);
        Aes256 aes(key);
        aes.encryptBlock(in, out);
        const QByteArray cipher = QByteArray(reinterpret_cast<char *>(out), 16);
        check(QStringLiteral("AES-256 加密向量"),
              cipher.toHex() == "8ea2b7ca516745bfeafc49904b496089", QString::fromLatin1(cipher.toHex()));

        quint8 back[16];
        aes.decryptBlock(out, back);
        check(QStringLiteral("AES-256 解密向量"), QByteArray(reinterpret_cast<char *>(back), 16) == plain);
    }

    // 2. 口令加密往返
    {
        const QString text = QStringLiteral("batng_box 加密测试 · hello world · 123456");
        QString error;
        const QByteArray blob = Crypto::encrypt(text.toUtf8(), QStringLiteral("p@ssw0rd"), 10000, &error);
        check(QStringLiteral("密文容器头"), Crypto::isContainer(blob), error);
        check(QStringLiteral("文本解密往返"),
              Crypto::decrypt(blob, QStringLiteral("p@ssw0rd"), &error) == text.toUtf8(), error);

        QString wrongError;
        const QByteArray wrong = Crypto::decrypt(blob, QStringLiteral("bad-password"), &wrongError);
        check(QStringLiteral("错误口令被拒绝"), wrong.isEmpty() && !wrongError.isEmpty(), wrongError);

        QByteArray tampered = blob;
        tampered[tampered.size() / 2] = static_cast<char>(tampered[tampered.size() / 2] ^ 0x1);
        QString tamperError;
        check(QStringLiteral("篡改被检测"),
              Crypto::decrypt(tampered, QStringLiteral("p@ssw0rd"), &tamperError).isEmpty(), tamperError);
    }

    // 3. 文件加密往返（1MB 随机数据）
    {
        QTemporaryDir dir;
        const QString src = dir.filePath(QStringLiteral("plain.bin"));
        const QString enc = dir.filePath(QStringLiteral("plain.bin.bbx"));
        const QString dec = dir.filePath(QStringLiteral("plain.out"));

        QByteArray data(1024 * 1024, Qt::Uninitialized);
        for (int i = 0; i < data.size(); ++i)
            data[i] = static_cast<char>((i * 37 + 11) & 0xff);

        QFile f(src);
        f.open(QIODevice::WriteOnly);
        f.write(data);
        f.close();

        QString error;
        check(QStringLiteral("文件加密"),
              Crypto::encryptFile(src, enc, QStringLiteral("file-key"), 10000, &error), error);
        check(QStringLiteral("文件解密"),
              Crypto::decryptFile(enc, dec, QStringLiteral("file-key"), &error), error);

        QFile out(dec);
        out.open(QIODevice::ReadOnly);
        check(QStringLiteral("文件内容一致"), out.readAll() == data);
    }

    // 4. 离线翻译
    {
        Translator translator;
        QString error;
        check(QStringLiteral("内置词库加载"), translator.loadBuiltin(&error), error);
        check(QStringLiteral("英译中：good morning"),
              translator.translate(QStringLiteral("good morning"), QStringLiteral("en"),
                                   QStringLiteral("zh")) == QStringLiteral("早上好"));
        const QString zh2en = translator.translate(QStringLiteral("你好世界"), QStringLiteral("zh"),
                                                   QStringLiteral("en"));
        check(QStringLiteral("中译英：你好世界"),
              zh2en.compare(QStringLiteral("hello world"), Qt::CaseInsensitive) == 0, zh2en);
        const QString autoOut = translator.translateAuto(QStringLiteral("I love this toolbox"));
        check(QStringLiteral("自动识别方向"), autoOut.contains(QStringLiteral("工具")), autoOut);
    }

    // 5. 离线训练（两团高斯数据，验证可收敛）
    {
        Dataset ds;
        std::mt19937 rng(7);
        std::normal_distribution<double> noise(0.0, 0.3);
        for (int i = 0; i < 120; ++i) {
            const bool positive = (i % 2) == 1;
            const double x1 = (positive ? 2.4 : 0.6) + noise(rng);
            const double x2 = (positive ? 1.8 : 0.9) + noise(rng);
            ds.X.append({x1, x2});
            ds.Y.append(positive ? QVector<double>{0.0, 1.0} : QVector<double>{1.0, 0.0});
        }
        ds.featureNames = {QStringLiteral("x1"), QStringLiteral("x2")};
        ds.classNames = {QStringLiteral("0"), QStringLiteral("1")};

        ModelBundle bundle;
        bundle.config.hidden = {12, 8};
        bundle.config.activation = QStringLiteral("relu");
        bundle.config.classification = true;
        bundle.config.epochs = 80;
        bundle.config.learningRate = 0.08;
        bundle.config.batchSize = 16;
        bundle.config.seed = 3;

        TrainWorker worker(ds, &bundle);
        worker.start();
        worker.wait();

        check(QStringLiteral("训练收敛（准确率 > 90%）"), worker.finalTestAcc > 0.9,
              QStringLiteral("acc=%1").arg(worker.finalTestAcc));

        QString label;
        double confidence = 0.0;
        bundle.predict({2.5, 1.7}, &label, &confidence);
        check(QStringLiteral("模型推理"), label == QStringLiteral("1") && confidence > 0.5,
              QStringLiteral("label=%1 conf=%2").arg(label).arg(confidence));

        const QJsonObject saved = bundle.toJson();
        ModelBundle reloaded;
        QString error;
        check(QStringLiteral("模型序列化往返"), reloaded.fromJson(saved, &error), error);
    }

    // 6. 版本号比较（更新检查）
    {
        check(QStringLiteral("版本比较：1.0.1 > 1.0.0"), Updater::isNewer(QStringLiteral("1.0.1"), QStringLiteral("1.0.0")));
        check(QStringLiteral("版本比较：v2.0 标签识别"),
              Updater::isNewer(QStringLiteral("v2.0"), QStringLiteral("1.9.9")));
        check(QStringLiteral("版本比较：同版本不算更新"),
              !Updater::isNewer(QStringLiteral("1.0.0"), QStringLiteral("1.0.0")) &&
                  !Updater::isNewer(QStringLiteral("v1.0.0-beta"), QStringLiteral("1.0.0")));
        check(QStringLiteral("版本比较：旧版本不提示"),
              !Updater::isNewer(QStringLiteral("0.9.9"), QStringLiteral("1.0.0")));
    }

    std::printf("----------------\n%s\n", gFailures == 0 ? "全部通过" : "存在失败项");
    return gFailures == 0 ? 0 : 1;
}

} // namespace

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QApplication::setApplicationName(QStringLiteral("batng_box"));
    QApplication::setApplicationDisplayName(QStringLiteral("batng_box"));
    QApplication::setOrganizationName(QStringLiteral("batng"));
    QApplication::setApplicationVersion(QStringLiteral("1.0.0"));

    if (QApplication::arguments().contains(QStringLiteral("--selftest")))
        return runSelfTest();

    Theme::apply(app);

    MainWindow window;
    window.show();

    return QApplication::exec();
}
