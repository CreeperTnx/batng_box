#pragma once

#include <QWidget>

class QComboBox;
class QLabel;
class QPlainTextEdit;
class Translator;

class TranslatePage : public QWidget
{
    Q_OBJECT
public:
    explicit TranslatePage(QWidget *parent = nullptr);
    ~TranslatePage() override;

protected:
    void showEvent(QShowEvent *event) override;

private:
    void translate();
    void swapTexts();
    void loadExtraDict();
    void exportTemplate();
    void refreshDictInfo();

    Translator *translator_ = nullptr;
    QComboBox *direction_ = nullptr;
    QPlainTextEdit *sourceEdit_ = nullptr;
    QPlainTextEdit *targetEdit_ = nullptr;
    QLabel *dictInfo_ = nullptr;
    QLabel *status_ = nullptr;
};
