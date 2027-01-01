#include "ui/pages/TranslatePage.h"

#include "core/Settings.h"
#include "core/Translator.h"
#include "ui/Theme.h"
#include "ui/Widgets.h"

#include <QApplication>
#include <QClipboard>
#include <QComboBox>
#include <QFileDialog>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QShowEvent>
#include <QVBoxLayout>

TranslatePage::TranslatePage(QWidget *parent) : QWidget(parent)
{
    translator_ = new Translator();
    QString error;
    translator_->loadBuiltin(&error);

    const QString extra = Settings::extraDictPath();
    if (!extra.isEmpty())
        translator_->loadExtraDict(extra, &error);

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(30, 24, 30, 18);
    root->setSpacing(14);

    root->addWidget(Widgets::pageTitle(QStringLiteral("离线翻译")));
    root->addWidget(Widgets::pageSubtitle(
        QStringLiteral("内置中英词库与分词器，完全断网可用；可加载自定义 JSON 词库补充专业术语。")));

    auto *toolbar = Widgets::card(this);
    auto *bar = new QHBoxLayout(toolbar);
    bar->setContentsMargins(16, 12, 16, 12);
    bar->setSpacing(10);
    bar->addWidget(Widgets::section(QStringLiteral("方向"), toolbar));

    direction_ = new QComboBox(toolbar);
    direction_->addItem(QStringLiteral("自动识别"), QStringLiteral("auto"));
    direction_->addItem(QStringLiteral("中文 → 英文"), QStringLiteral("zh-en"));
    direction_->addItem(QStringLiteral("英文 → 中文"), QStringLiteral("en-zh"));
    direction_->setMinimumWidth(150);
    bar->addWidget(direction_);

    dictInfo_ = Widgets::hint(QString(), toolbar);
    bar->addSpacing(8);
    bar->addWidget(dictInfo_);
    bar->addStretch(1);

    auto *loadBtn = new QPushButton(QStringLiteral("加载自定义词库"), toolbar);
    connect(loadBtn, &QPushButton::clicked, this, &TranslatePage::loadExtraDict);
    auto *templateBtn = new QPushButton(QStringLiteral("导出词库模板"), toolbar);
    connect(templateBtn, &QPushButton::clicked, this, &TranslatePage::exportTemplate);
    bar->addWidget(loadBtn);
    bar->addWidget(templateBtn);
    root->addWidget(toolbar);

    auto *editors = new QHBoxLayout();
    editors->setSpacing(12);

    auto makeEditor = [&](const QString &title, const QString &placeholder, QPlainTextEdit **out) {
        auto *card = Widgets::card(this);
        auto *v = new QVBoxLayout(card);
        v->setContentsMargins(14, 12, 14, 12);
        v->setSpacing(8);
        v->addWidget(Widgets::section(title, card));
        auto *edit = new QPlainTextEdit(card);
        edit->setPlaceholderText(placeholder);
        v->addWidget(edit, 1);
        *out = edit;
        return card;
    };

    editors->addWidget(makeEditor(QStringLiteral("原文"), QStringLiteral("输入要翻译的内容…"), &sourceEdit_), 1);
    editors->addWidget(makeEditor(QStringLiteral("译文"), QStringLiteral("翻译结果…"), &targetEdit_), 1);
    root->addLayout(editors, 1);

    auto *actions = new QHBoxLayout();
    actions->setSpacing(10);
    auto *translateBtn = Widgets::primaryButton(QStringLiteral("翻译"), this);
    connect(translateBtn, &QPushButton::clicked, this, &TranslatePage::translate);
    auto *swapBtn = new QPushButton(QStringLiteral("交换"), this);
    connect(swapBtn, &QPushButton::clicked, this, &TranslatePage::swapTexts);
    auto *copyBtn = new QPushButton(QStringLiteral("复制译文"), this);
    connect(copyBtn, &QPushButton::clicked, this, [this]() {
        QApplication::clipboard()->setText(targetEdit_->toPlainText());
        status_->setText(QStringLiteral("译文已复制"));
    });
    actions->addWidget(translateBtn);
    actions->addWidget(swapBtn);
    actions->addStretch(1);
    actions->addWidget(copyBtn);

    status_ = Widgets::hint(QStringLiteral("就绪"), this);
    actions->addWidget(status_);
    root->addLayout(actions);

    refreshDictInfo();
}

void TranslatePage::showEvent(QShowEvent *)
{
    refreshDictInfo();
}

TranslatePage::~TranslatePage()
{
    delete translator_;
}

void TranslatePage::refreshDictInfo()
{
    const QString extra = Settings::extraDictPath();
    QString info = QStringLiteral("词库条目 %1").arg(translator_->entryCount());
    if (!extra.isEmpty())
        info += QStringLiteral(" · 已加载 %1").arg(QFileInfo(extra).fileName());
    dictInfo_->setText(info);
}

void TranslatePage::translate()
{
    const QString text = sourceEdit_->toPlainText();
    if (text.trimmed().isEmpty()) {
        status_->setText(QStringLiteral("请输入要翻译的内容"));
        return;
    }

    const QString mode = direction_->currentData().toString();
    QString from = QStringLiteral("auto");
    QString to = QStringLiteral("auto");
    if (mode == QLatin1String("zh-en")) {
        from = QStringLiteral("zh");
        to = QStringLiteral("en");
    } else if (mode == QLatin1String("en-zh")) {
        from = QStringLiteral("en");
        to = QStringLiteral("zh");
    }

    const QString out = translator_->translate(text, from, to);
    targetEdit_->setPlainText(out);

    const int chars = text.size();
    status_->setText(QStringLiteral("已翻译 %1 个字符").arg(chars));
}

void TranslatePage::swapTexts()
{
    const QString a = sourceEdit_->toPlainText();
    const QString b = targetEdit_->toPlainText();
    sourceEdit_->setPlainText(b);
    targetEdit_->setPlainText(a);

    const QString mode = direction_->currentData().toString();
    if (mode == QLatin1String("zh-en"))
        direction_->setCurrentIndex(2);
    else if (mode == QLatin1String("en-zh"))
        direction_->setCurrentIndex(1);
}

void TranslatePage::loadExtraDict()
{
    const QString path = QFileDialog::getOpenFileName(this, QStringLiteral("选择词库 JSON"),
                                                      QString(), QStringLiteral("JSON 文件 (*.json)"));
    if (path.isEmpty())
        return;
    QString error;
    if (!translator_->loadExtraDict(path, &error)) {
        QMessageBox::warning(this, QStringLiteral("加载失败"), error);
        return;
    }
    Settings::setExtraDictPath(path);
    refreshDictInfo();
    status_->setText(QStringLiteral("已加载自定义词库：%1").arg(QFileInfo(path).fileName()));
}

void TranslatePage::exportTemplate()
{
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("保存词库模板"),
                                                      QStringLiteral("batng_dict.json"),
                                                      QStringLiteral("JSON 文件 (*.json)"));
    if (path.isEmpty())
        return;
    QString error;
    if (!translator_->saveTemplate(path, &error)) {
        QMessageBox::warning(this, QStringLiteral("保存失败"), error);
        return;
    }
    status_->setText(QStringLiteral("词库模板已保存，可按格式补充后加载"));
}
