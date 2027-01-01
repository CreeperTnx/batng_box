#include "ui/pages/CryptoPage.h"

#include "core/Crypto.h"
#include "core/Settings.h"
#include "ui/Theme.h"
#include "ui/Widgets.h"

#include <QApplication>
#include <QCheckBox>
#include <QClipboard>
#include <QFileDialog>
#include <QFileInfo>
#include <QFutureWatcher>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QProgressBar>
#include <QPushButton>
#include <QShowEvent>
#include <QTabWidget>
#include <QVBoxLayout>
#include <QtConcurrent/QtConcurrentRun>

namespace {

QPair<QByteArray, QString> doEncrypt(const QByteArray &plain, const QString &password, int iterations)
{
    QString error;
    const QByteArray out = Crypto::encrypt(plain, password, iterations, &error);
    return {out, error};
}

QPair<QByteArray, QString> doDecrypt(const QByteArray &blob, const QString &password)
{
    QString error;
    const QByteArray out = Crypto::decrypt(blob, password, &error);
    return {out, error};
}

QPair<bool, QString> doEncryptFile(const QString &in, const QString &out, const QString &password, int iterations)
{
    QString error;
    const bool ok = Crypto::encryptFile(in, out, password, iterations, &error);
    return {ok, error};
}

QPair<bool, QString> doDecryptFile(const QString &in, const QString &out, const QString &password)
{
    QString error;
    const bool ok = Crypto::decryptFile(in, out, password, &error);
    return {ok, error};
}

} // namespace

CryptoPage::CryptoPage(QWidget *parent) : QWidget(parent)
{
    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(30, 24, 30, 18);
    root->setSpacing(14);

    root->addWidget(Widgets::pageTitle(QStringLiteral("加密 / 解密")));
    root->addWidget(Widgets::pageSubtitle(
        QStringLiteral("AES-256-CTR 加密 + HMAC-SHA256 校验，口令经 PBKDF2-HMAC-SHA256 派生。"
                       "全程在本机完成，无需联网。")));

    tabs_ = new QTabWidget(this);
    tabs_->addTab(buildTextTab(), QStringLiteral("文本"));
    tabs_->addTab(buildFileTab(), QStringLiteral("文件"));
    root->addWidget(tabs_, 1);

    auto *bottom = new QHBoxLayout();
    bottom->setSpacing(12);
    status_ = Widgets::hint(QStringLiteral("就绪"), this);
    progress_ = new QProgressBar(this);
    progress_->setRange(0, 0);
    progress_->setFixedWidth(140);
    progress_->setVisible(false);
    iterLabel_ = Widgets::hint(QString(), this);
    bottom->addWidget(status_, 1);
    bottom->addWidget(progress_);
    bottom->addWidget(iterLabel_);
    root->addLayout(bottom);

    showEvent(nullptr);
}

QWidget *CryptoPage::buildTextTab()
{
    auto *page = new QWidget(this);
    auto *lay = new QVBoxLayout(page);
    lay->setContentsMargins(16, 16, 16, 16);
    lay->setSpacing(12);

    auto *pwdCard = Widgets::card(page);
    auto *pwdLay = new QHBoxLayout(pwdCard);
    pwdLay->setContentsMargins(16, 12, 16, 12);
    pwdLay->setSpacing(10);
    pwdLay->addWidget(Widgets::section(QStringLiteral("口令"), pwdCard));

    textPassword_ = new QLineEdit(pwdCard);
    textPassword_->setEchoMode(QLineEdit::Password);
    textPassword_->setPlaceholderText(QStringLiteral("用于派生密钥的口令，解密时必须一致"));
    pwdLay->addWidget(textPassword_, 1);

    auto *showPwd = new QCheckBox(QStringLiteral("显示"), pwdCard);
    connect(showPwd, &QCheckBox::toggled, this, [this](bool on) {
        textPassword_->setEchoMode(on ? QLineEdit::Normal : QLineEdit::Password);
    });
    pwdLay->addWidget(showPwd);

    auto *gen = new QPushButton(QStringLiteral("随机口令"), pwdCard);
    connect(gen, &QPushButton::clicked, this, &CryptoPage::generatePassword);
    pwdLay->addWidget(gen);
    lay->addWidget(pwdCard);

    auto *editors = new QHBoxLayout();
    editors->setSpacing(12);

    auto makeEditor = [&](const QString &title, const QString &placeholder, QPlainTextEdit **out) {
        auto *card = Widgets::card(page);
        auto *v = new QVBoxLayout(card);
        v->setContentsMargins(14, 12, 14, 12);
        v->setSpacing(8);
        v->addWidget(Widgets::section(title, card));
        auto *edit = new QPlainTextEdit(card);
        edit->setPlaceholderText(placeholder);
        edit->setMinimumHeight(220);
        v->addWidget(edit, 1);
        *out = edit;
        return card;
    };

    editors->addWidget(makeEditor(QStringLiteral("明文"), QStringLiteral("在这里输入要加密的内容…"), &plainEdit_), 1);
    editors->addWidget(makeEditor(QStringLiteral("密文（Base64）"),
                                  QStringLiteral("加密结果会显示在这里，或粘贴密文后点击解密…"),
                                  &cipherEdit_),
                       1);
    lay->addLayout(editors, 1);

    auto *actions = new QHBoxLayout();
    actions->setSpacing(10);
    textEncrypt_ = Widgets::primaryButton(QStringLiteral("加密"), page);
    connect(textEncrypt_, &QPushButton::clicked, this, &CryptoPage::encryptText);
    textDecrypt_ = new QPushButton(QStringLiteral("解密"), page);
    connect(textDecrypt_, &QPushButton::clicked, this, &CryptoPage::decryptText);

    auto *copyBtn = new QPushButton(QStringLiteral("复制密文"), page);
    connect(copyBtn, &QPushButton::clicked, this, [this]() {
        QApplication::clipboard()->setText(cipherEdit_->toPlainText());
        status_->setText(QStringLiteral("密文已复制到剪贴板"));
    });
    auto *clearBtn = new QPushButton(QStringLiteral("清空"), page);
    connect(clearBtn, &QPushButton::clicked, this, [this]() {
        plainEdit_->clear();
        cipherEdit_->clear();
        status_->setText(QStringLiteral("已清空"));
    });

    actions->addWidget(textEncrypt_);
    actions->addWidget(textDecrypt_);
    actions->addStretch(1);
    actions->addWidget(copyBtn);
    actions->addWidget(clearBtn);
    lay->addLayout(actions);

    return page;
}

QWidget *CryptoPage::buildFileTab()
{
    auto *page = new QWidget(this);
    auto *lay = new QVBoxLayout(page);
    lay->setContentsMargins(16, 16, 16, 16);
    lay->setSpacing(12);

    auto *card = Widgets::card(page);
    auto *grid = new QVBoxLayout(card);
    grid->setContentsMargins(16, 14, 16, 14);
    grid->setSpacing(10);

    grid->addWidget(Widgets::section(QStringLiteral("源文件"), card));
    auto *srcRow = new QHBoxLayout();
    sourcePath_ = new QLineEdit(card);
    sourcePath_->setPlaceholderText(QStringLiteral("选择要加密 / 解密的文件"));
    auto *srcBtn = new QPushButton(QStringLiteral("浏览…"), card);
    connect(srcBtn, &QPushButton::clicked, this, &CryptoPage::pickSourceFile);
    srcRow->addWidget(sourcePath_, 1);
    srcRow->addWidget(srcBtn);
    grid->addLayout(srcRow);

    grid->addWidget(Widgets::section(QStringLiteral("输出文件"), card));
    auto *outRow = new QHBoxLayout();
    outputPath_ = new QLineEdit(card);
    outputPath_->setPlaceholderText(QStringLiteral("留空则自动命名为 源文件名.bbx"));
    auto *outBtn = new QPushButton(QStringLiteral("浏览…"), card);
    connect(outBtn, &QPushButton::clicked, this, &CryptoPage::pickOutputFile);
    outRow->addWidget(outputPath_, 1);
    outRow->addWidget(outBtn);
    grid->addLayout(outRow);

    grid->addWidget(Widgets::section(QStringLiteral("口令"), card));
    filePassword_ = new QLineEdit(card);
    filePassword_->setEchoMode(QLineEdit::Password);
    filePassword_->setPlaceholderText(QStringLiteral("文件加密口令"));
    grid->addWidget(filePassword_);

    lay->addWidget(card);
    lay->addStretch(1);

    auto *actions = new QHBoxLayout();
    actions->setSpacing(10);
    encryptFileBtn_ = Widgets::primaryButton(QStringLiteral("加密文件"), page);
    decryptFileBtn_ = new QPushButton(QStringLiteral("解密文件"), page);
    connect(encryptFileBtn_, &QPushButton::clicked, this, &CryptoPage::encryptFile);
    connect(decryptFileBtn_, &QPushButton::clicked, this, &CryptoPage::decryptFile);
    actions->addWidget(encryptFileBtn_);
    actions->addWidget(decryptFileBtn_);
    actions->addStretch(1);
    lay->addLayout(actions);

    auto *note = Widgets::hint(
        QStringLiteral("提示：文件加密同样使用 AES-256-CTR + HMAC，输出文件扩展名为 .bbx。"
                       "解密会先校验再写入，口令错误不会产生残缺文件。"),
        page);
    lay->addWidget(note);

    return page;
}

void CryptoPage::showEvent(QShowEvent *)
{
    iterLabel_->setText(QStringLiteral("PBKDF2 迭代 %1 次").arg(Settings::cryptoIterations()));
}

void CryptoPage::setBusy(bool busy, const QString &message)
{
    if (textEncrypt_)
        textEncrypt_->setEnabled(!busy);
    if (textDecrypt_)
        textDecrypt_->setEnabled(!busy);
    if (encryptFileBtn_)
        encryptFileBtn_->setEnabled(!busy);
    if (decryptFileBtn_)
        decryptFileBtn_->setEnabled(!busy);
    progress_->setVisible(busy);
    if (!message.isEmpty())
        status_->setText(message);
}

void CryptoPage::generatePassword()
{
    const QString pwd = Crypto::randomPassword(20, true, true);
    textPassword_->setText(pwd);
    textPassword_->setEchoMode(QLineEdit::Normal);
    filePassword_->setText(pwd);
    status_->setText(QStringLiteral("已生成 20 位随机口令，建议立即保存"));
}

void CryptoPage::encryptText()
{
    const QString password = textPassword_->text();
    if (password.isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("缺少口令"), QStringLiteral("请先输入加密口令。"));
        return;
    }
    const QByteArray plain = plainEdit_->toPlainText().toUtf8();
    if (plain.isEmpty()) {
        QMessageBox::information(this, QStringLiteral("没有内容"), QStringLiteral("请先输入要加密的文本。"));
        return;
    }
    const int iterations = Settings::cryptoIterations();

    setBusy(true, QStringLiteral("正在派生密钥并加密…"));
    auto *watcher = new QFutureWatcher<QPair<QByteArray, QString>>(this);
    connect(watcher, &QFutureWatcher<QPair<QByteArray, QString>>::finished, this, [this, watcher, plain]() {
        const auto result = watcher->result();
        watcher->deleteLater();
        setBusy(false, QString());
        if (result.first.isEmpty()) {
            status_->setText(QStringLiteral("加密失败"));
            QMessageBox::critical(this, QStringLiteral("加密失败"), result.second);
            return;
        }
        cipherEdit_->setPlainText(QString::fromLatin1(result.first.toBase64()));
        status_->setText(QStringLiteral("加密完成：%1 字节明文 → %2 字符密文")
                             .arg(plain.size())
                             .arg(result.first.toBase64().size()));
    });
    watcher->setFuture(QtConcurrent::run(doEncrypt, plain, password, iterations));
}

void CryptoPage::decryptText()
{
    const QString password = textPassword_->text();
    if (password.isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("缺少口令"), QStringLiteral("请先输入解密口令。"));
        return;
    }
    QByteArray compact = cipherEdit_->toPlainText().toUtf8();
    compact.replace('\n', "").replace('\r', "").replace(' ', "").replace('\t', "");
    if (compact.isEmpty()) {
        QMessageBox::information(this, QStringLiteral("没有密文"), QStringLiteral("请先粘贴要解密的文本。"));
        return;
    }
    const QByteArray blob = QByteArray::fromBase64(compact);

    setBusy(true, QStringLiteral("正在校验并解密…"));
    auto *watcher = new QFutureWatcher<QPair<QByteArray, QString>>(this);
    connect(watcher, &QFutureWatcher<QPair<QByteArray, QString>>::finished, this, [this, watcher]() {
        const auto result = watcher->result();
        watcher->deleteLater();
        setBusy(false, QString());
        if (result.first.isEmpty()) {
            status_->setText(QStringLiteral("解密失败"));
            QMessageBox::critical(this, QStringLiteral("解密失败"), result.second);
            return;
        }
        plainEdit_->setPlainText(QString::fromUtf8(result.first));
        status_->setText(QStringLiteral("解密完成：%1 字节").arg(result.first.size()));
    });
    watcher->setFuture(QtConcurrent::run(doDecrypt, blob, password));
}

void CryptoPage::pickSourceFile()
{
    const QString path = QFileDialog::getOpenFileName(this, QStringLiteral("选择文件"));
    if (path.isEmpty())
        return;
    sourcePath_->setText(path);
    if (outputPath_->text().trimmed().isEmpty()) {
        const QFileInfo info(path);
        if (info.suffix() == QLatin1String("bbx"))
            outputPath_->setText(path.left(path.size() - 4));
        else
            outputPath_->setText(path + QStringLiteral(".bbx"));
    }
}

void CryptoPage::pickOutputFile()
{
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("选择输出位置"));
    if (!path.isEmpty())
        outputPath_->setText(path);
}

void CryptoPage::encryptFile()
{
    const QString source = sourcePath_->text().trimmed();
    if (source.isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("缺少源文件"), QStringLiteral("请先选择要加密的文件。"));
        return;
    }
    const QString password = filePassword_->text();
    if (password.isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("缺少口令"), QStringLiteral("请先输入文件加密口令。"));
        return;
    }
    QString target = outputPath_->text().trimmed();
    if (target.isEmpty())
        target = source + QStringLiteral(".bbx");
    const int iterations = Settings::cryptoIterations();

    setBusy(true, QStringLiteral("正在加密文件…"));
    auto *watcher = new QFutureWatcher<QPair<bool, QString>>(this);
    connect(watcher, &QFutureWatcher<QPair<bool, QString>>::finished, this, [this, watcher, target]() {
        const auto result = watcher->result();
        watcher->deleteLater();
        setBusy(false, QString());
        if (!result.first) {
            status_->setText(QStringLiteral("文件加密失败"));
            QMessageBox::critical(this, QStringLiteral("加密失败"), result.second);
            return;
        }
        outputPath_->setText(target);
        status_->setText(QStringLiteral("文件已加密 → %1").arg(QFileInfo(target).fileName()));
        QMessageBox::information(this, QStringLiteral("完成"), QStringLiteral("文件已加密：\n%1").arg(target));
    });
    watcher->setFuture(QtConcurrent::run(doEncryptFile, source, target, password, iterations));
}

void CryptoPage::decryptFile()
{
    const QString source = sourcePath_->text().trimmed();
    if (source.isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("缺少源文件"), QStringLiteral("请先选择要解密的文件。"));
        return;
    }
    const QString password = filePassword_->text();
    if (password.isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("缺少口令"), QStringLiteral("请先输入文件解密口令。"));
        return;
    }
    QString target = outputPath_->text().trimmed();
    if (target.isEmpty()) {
        target = source.endsWith(QLatin1String(".bbx")) ? source.left(source.size() - 4)
                                                       : source + QStringLiteral(".dec");
    }

    setBusy(true, QStringLiteral("正在解密文件…"));
    auto *watcher = new QFutureWatcher<QPair<bool, QString>>(this);
    connect(watcher, &QFutureWatcher<QPair<bool, QString>>::finished, this, [this, watcher, target]() {
        const auto result = watcher->result();
        watcher->deleteLater();
        setBusy(false, QString());
        if (!result.first) {
            status_->setText(QStringLiteral("文件解密失败"));
            QMessageBox::critical(this, QStringLiteral("解密失败"), result.second);
            return;
        }
        outputPath_->setText(target);
        status_->setText(QStringLiteral("文件已解密 → %1").arg(QFileInfo(target).fileName()));
        QMessageBox::information(this, QStringLiteral("完成"), QStringLiteral("文件已解密：\n%1").arg(target));
    });
    watcher->setFuture(QtConcurrent::run(doDecryptFile, source, target, password));
}
