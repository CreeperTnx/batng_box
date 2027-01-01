#pragma once

#include <QWidget>

class QComboBox;
class QLabel;
class QLineEdit;
class QPlainTextEdit;
class QProgressBar;
class QPushButton;
class QTabWidget;
class QShowEvent;

class CryptoPage : public QWidget
{
    Q_OBJECT
public:
    explicit CryptoPage(QWidget *parent = nullptr);

protected:
    void showEvent(QShowEvent *event) override;

private:
    QWidget *buildTextTab();
    QWidget *buildFileTab();
    void setBusy(bool busy, const QString &message);
    void encryptText();
    void decryptText();
    void encryptFile();
    void decryptFile();
    void pickSourceFile();
    void pickOutputFile();
    void generatePassword();

    QTabWidget *tabs_ = nullptr;

    QLineEdit *textPassword_ = nullptr;
    QPlainTextEdit *plainEdit_ = nullptr;
    QPlainTextEdit *cipherEdit_ = nullptr;
    QPushButton *textEncrypt_ = nullptr;
    QPushButton *textDecrypt_ = nullptr;

    QLineEdit *sourcePath_ = nullptr;
    QLineEdit *outputPath_ = nullptr;
    QPushButton *encryptFileBtn_ = nullptr;
    QPushButton *decryptFileBtn_ = nullptr;

    QLineEdit *filePassword_ = nullptr;
    QProgressBar *progress_ = nullptr;
    QLabel *status_ = nullptr;
    QLabel *iterLabel_ = nullptr;
};
