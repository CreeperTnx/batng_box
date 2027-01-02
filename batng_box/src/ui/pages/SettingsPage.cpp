#include "ui/pages/SettingsPage.h"

#include "core/Crypto.h"
#include "core/Settings.h"
#include "core/Updater.h"
#include "ui/Theme.h"
#include "ui/Widgets.h"

#include <QCheckBox>
#include <QCoreApplication>
#include <QDesktopServices>
#include <QDoubleSpinBox>
#include <QFileDialog>
#include <QFileInfo>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QProgressBar>
#include <QPushButton>
#include <QScrollArea>
#include <QShowEvent>
#include <QSpinBox>
#include <QUrl>
#include <QVBoxLayout>

SettingsPage::SettingsPage(QWidget *parent) : QWidget(parent)
{
    updater_ = new Updater(this);

    auto *outer = new QVBoxLayout(this);
    outer->setContentsMargins(30, 24, 30, 18);
    outer->setSpacing(14);

    outer->addWidget(Widgets::pageTitle(QStringLiteral("设置")));
    outer->addWidget(Widgets::pageSubtitle(QStringLiteral("所有配置都保存在本机，不上传任何服务器。")));

    auto *scroll = new QScrollArea(this);
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);

    auto *content = new QWidget(scroll);
    auto *lay = new QVBoxLayout(content);
    lay->setContentsMargins(0, 0, 8, 0);
    lay->setSpacing(14);

    lay->addWidget(buildGeneral());
    lay->addWidget(buildAi());
    lay->addWidget(buildUpdate());
    lay->addWidget(buildSecurity());
    lay->addWidget(buildData());
    lay->addStretch(1);

    scroll->setWidget(content);
    outer->addWidget(scroll, 1);
}

QWidget *SettingsPage::buildGeneral()
{
    auto *card = Widgets::card(this);
    auto *lay = new QVBoxLayout(card);
    lay->setContentsMargins(18, 16, 18, 16);
    lay->setSpacing(12);

    lay->addWidget(Widgets::section(QStringLiteral("通用"), card));

    petToggle_ = new QCheckBox(QStringLiteral("启用桌面宠物（默认关闭）"), card);
    petToggle_->setChecked(Settings::petEnabled());
    lay->addWidget(petToggle_);

    auto *scaleRow = new QHBoxLayout();
    scaleRow->addWidget(new QLabel(QStringLiteral("宠物大小"), card));
    petScale_ = new QDoubleSpinBox(card);
    petScale_->setRange(0.6, 2.2);
    petScale_->setSingleStep(0.1);
    petScale_->setDecimals(1);
    petScale_->setValue(Settings::petScale());
    scaleRow->addWidget(petScale_);
    scaleRow->addStretch(1);
    lay->addLayout(scaleRow);

    connect(petToggle_, &QCheckBox::toggled, this, [this](bool on) {
        Settings::setPetEnabled(on);
        emit petSettingsChanged();
    });
    connect(petScale_, &QDoubleSpinBox::valueChanged, this, [this](double v) {
        Settings::setPetScale(v);
        emit petSettingsChanged();
    });

    lay->addWidget(Widgets::hint(
        QStringLiteral("宠物是一个无边框透明窗口，可以拖动位置，右键可隐藏或打开工具箱；关闭开关即彻底停止。"),
        card));
    return card;
}

QWidget *SettingsPage::buildAi()
{
    auto *card = Widgets::card(this);
    auto *lay = new QVBoxLayout(card);
    lay->setContentsMargins(18, 16, 18, 16);
    lay->setSpacing(12);

    lay->addWidget(Widgets::section(QStringLiteral("AI Agent（用户自备 API）"), card));

    auto *form = new QFormLayout();
    form->setLabelAlignment(Qt::AlignLeft);
    form->setHorizontalSpacing(16);
    form->setVerticalSpacing(10);

    baseUrl_ = new QLineEdit(Settings::aiBaseUrl(), card);
    baseUrl_->setPlaceholderText(QStringLiteral("https://api.openai.com/v1 或任意 OpenAI 兼容地址"));
    form->addRow(QStringLiteral("Base URL"), baseUrl_);

    apiKey_ = new QLineEdit(Settings::aiApiKey(), card);
    apiKey_->setEchoMode(QLineEdit::Password);
    apiKey_->setPlaceholderText(QStringLiteral("sk-..."));
    form->addRow(QStringLiteral("API Key"), apiKey_);

    modelName_ = new QLineEdit(Settings::aiModel(), card);
    modelName_->setPlaceholderText(QStringLiteral("gpt-4o-mini / deepseek-chat / ..."));
    form->addRow(QStringLiteral("模型"), modelName_);

    temperature_ = new QDoubleSpinBox(card);
    temperature_->setRange(0.0, 2.0);
    temperature_->setSingleStep(0.1);
    temperature_->setDecimals(1);
    temperature_->setValue(Settings::aiTemperature());
    form->addRow(QStringLiteral("温度"), temperature_);

    systemPrompt_ = new QLineEdit(Settings::aiSystemPrompt(), card);
    form->addRow(QStringLiteral("系统提示词"), systemPrompt_);

    lay->addLayout(form);

    auto *row = new QHBoxLayout();
    auto *saveBtn = Widgets::primaryButton(QStringLiteral("保存"), card);
    connect(saveBtn, &QPushButton::clicked, this, &SettingsPage::saveAi);
    aiStatus_ = Widgets::hint(QString(), card);
    row->addWidget(saveBtn);
    row->addSpacing(10);
    row->addWidget(aiStatus_, 1);
    lay->addLayout(row);

    lay->addWidget(Widgets::hint(
        QStringLiteral("留空则一直使用离线模式。填入后可在 AI Agent 页面勾选「使用在线大模型」。"
                       "Key 仅保存在本机配置文件中。"),
        card));
    return card;
}

QWidget *SettingsPage::buildUpdate()
{
    auto *card = Widgets::card(this);
    auto *lay = new QVBoxLayout(card);
    lay->setContentsMargins(18, 16, 18, 16);
    lay->setSpacing(12);

    lay->addWidget(Widgets::section(QStringLiteral("软件更新"), card));

    auto *versionRow = new QHBoxLayout();
    versionRow->addWidget(new QLabel(QStringLiteral("当前版本 v%1").arg(Updater::currentVersion()), card));
    updateStatus_ = Widgets::hint(QStringLiteral("尚未检查"), card);
    versionRow->addWidget(updateStatus_, 1);
    lay->addLayout(versionRow);

    auto *repoRow = new QHBoxLayout();
    repoRow->addWidget(new QLabel(QStringLiteral("更新仓库"), card));
    updateRepo_ = new QLineEdit(Settings::updateRepo(), card);
    updateRepo_->setPlaceholderText(QStringLiteral("owner/repo，例如 octocat/Hello-World"));
    repoRow->addWidget(updateRepo_, 1);
    lay->addLayout(repoRow);

    autoCheck_ = new QCheckBox(QStringLiteral("启动时自动检查更新"), card);
    autoCheck_->setChecked(Settings::autoCheckUpdate());
    lay->addWidget(autoCheck_);

    auto *btnRow = new QHBoxLayout();
    updateButton_ = new QPushButton(QStringLiteral("检查更新"), card);
    updateButton_->setObjectName(QStringLiteral("primary"));
    downloadButton_ = new QPushButton(QStringLiteral("下载更新包"), card);
    downloadButton_->setEnabled(false);
    btnRow->addWidget(updateButton_);
    btnRow->addWidget(downloadButton_);
    btnRow->addStretch(1);
    lay->addLayout(btnRow);

    updateProgress_ = new QProgressBar(card);
    updateProgress_->setRange(0, 100);
    updateProgress_->setValue(0);
    updateProgress_->setVisible(false);
    lay->addWidget(updateProgress_);

    lay->addWidget(Widgets::hint(
        QStringLiteral("从 GitHub Release 读取最新版本；检测到新版后可下载对应平台安装包到「下载」目录，安装需手动完成。"),
        card));

    connect(updateButton_, &QPushButton::clicked, this, &SettingsPage::checkForUpdate);
    connect(downloadButton_, &QPushButton::clicked, this, &SettingsPage::downloadUpdate);
    connect(autoCheck_, &QCheckBox::toggled, this,
            [](bool on) { Settings::setAutoCheckUpdate(on); });
    connect(updateRepo_, &QLineEdit::editingFinished, this,
            [this]() { Settings::setUpdateRepo(updateRepo_->text().trimmed()); });

    connect(updater_, &Updater::checking, this, [this]() {
        updateStatus_->setText(QStringLiteral("正在检查…"));
        updateButton_->setEnabled(false);
    });
    connect(updater_, &Updater::updateAvailable, this,
            [this](const QString &version, const QString &notes, const QString &page,
                   const QString &assetName, const QString &assetUrl, qint64) {
                updateButton_->setEnabled(true);
                assetName_ = assetName;
                assetUrl_ = assetUrl;
                releasePage_ = page;
                if (assetUrl_.isEmpty()) {
                    updateStatus_->setText(
                        QStringLiteral("发现新版本 v%1，本平台暂无预置安装包").arg(version));
                    downloadButton_->setText(QStringLiteral("打开发布页"));
                } else {
                    updateStatus_->setText(QStringLiteral("发现新版本 v%1（当前 v%2）")
                                               .arg(version, Updater::currentVersion()));
                    downloadButton_->setText(QStringLiteral("下载更新包"));
                }
                downloadButton_->setEnabled(true);
                if (!notes.trimmed().isEmpty())
                    updateStatus_->setToolTip(notes.left(1500));
            });
    connect(updater_, &Updater::upToDate, this, [this](const QString &version) {
        updateButton_->setEnabled(true);
        downloadButton_->setEnabled(false);
        assetUrl_.clear();
        updateStatus_->setText(QStringLiteral("已是最新版本 v%1").arg(version));
    });
    connect(updater_, &Updater::failed, this, [this](const QString &message) {
        updateButton_->setEnabled(true);
        updateStatus_->setText(message);
    });
    connect(updater_, &Updater::downloadProgress, this, [this](qint64 got, qint64 total) {
        updateProgress_->setVisible(true);
        if (total > 0)
            updateProgress_->setValue(int(got * 100 / total));
        updateStatus_->setText(QStringLiteral("正在下载 %1 / %2 MB")
                                   .arg(got / 1048576.0, 0, 'f', 1)
                                   .arg(total > 0 ? QString::number(total / 1048576.0, 'f', 1)
                                                  : QStringLiteral("?")));
    });
    connect(updater_, &Updater::downloadFinished, this, [this](const QString &path) {
        updateProgress_->setVisible(false);
        updateButton_->setEnabled(true);
        updateStatus_->setText(QStringLiteral("已下载：%1").arg(path));
        if (QMessageBox::question(this, QStringLiteral("下载完成"),
                                  QStringLiteral("更新包已保存到：\n%1\n\n是否打开所在文件夹？").arg(path)) ==
            QMessageBox::Yes) {
            QDesktopServices::openUrl(QUrl::fromLocalFile(QFileInfo(path).absolutePath()));
        }
    });
    connect(updater_, &Updater::downloadFailed, this, [this](const QString &message) {
        updateProgress_->setVisible(false);
        updateButton_->setEnabled(true);
        downloadButton_->setEnabled(true);
        updateStatus_->setText(message);
    });

    return card;
}

void SettingsPage::checkForUpdate()
{
    const QString repo = updateRepo_->text().trimmed();
    if (repo.isEmpty()) {
        updateStatus_->setText(QStringLiteral("请先填写更新仓库（owner/repo）"));
        return;
    }
    Settings::setUpdateRepo(repo);
    updater_->setToken(Settings::githubToken());
    updater_->check(repo);
}

void SettingsPage::downloadUpdate()
{
    if (assetUrl_.isEmpty()) {
        if (!releasePage_.isEmpty())
            QDesktopServices::openUrl(QUrl(releasePage_));
        return;
    }
    downloadButton_->setEnabled(false);
    updateProgress_->setVisible(true);
    updateProgress_->setValue(0);
    updater_->setToken(Settings::githubToken());
    updater_->download(assetUrl_, assetName_);
}

QWidget *SettingsPage::buildSecurity()
{
    auto *card = Widgets::card(this);
    auto *lay = new QVBoxLayout(card);
    lay->setContentsMargins(18, 16, 18, 16);
    lay->setSpacing(12);

    lay->addWidget(Widgets::section(QStringLiteral("加密强度"), card));
    auto *row = new QHBoxLayout();
    row->addWidget(new QLabel(QStringLiteral("PBKDF2 迭代次数"), card));
    iterations_ = new QSpinBox(card);
    iterations_->setRange(Crypto::kMinIterations, Crypto::kMaxIterations);
    iterations_->setSingleStep(10000);
    iterations_->setValue(Settings::cryptoIterations());
    row->addWidget(iterations_);
    auto *saveBtn = new QPushButton(QStringLiteral("保存"), card);
    connect(saveBtn, &QPushButton::clicked, this, [this]() {
        Settings::setCryptoIterations(iterations_->value());
        aiStatus_->setText(QStringLiteral("已保存"));
    });
    row->addWidget(saveBtn);
    row->addStretch(1);
    lay->addLayout(row);
    lay->addWidget(Widgets::hint(
        QStringLiteral("迭代次数越高越安全，但加密 / 解密耗时也更长。默认 120000，适合日常使用。"), card));
    return card;
}

QWidget *SettingsPage::buildData()
{
    auto *card = Widgets::card(this);
    auto *lay = new QVBoxLayout(card);
    lay->setContentsMargins(18, 16, 18, 16);
    lay->setSpacing(12);

    lay->addWidget(Widgets::section(QStringLiteral("翻译词库"), card));
    auto *dictRow = new QHBoxLayout();
    dictPath_ = new QLineEdit(Settings::extraDictPath(), card);
    dictPath_->setPlaceholderText(QStringLiteral("自定义 JSON 词库路径（可留空）"));
    auto *browse = new QPushButton(QStringLiteral("浏览…"), card);
    connect(browse, &QPushButton::clicked, this, &SettingsPage::chooseDictionary);
    dictRow->addWidget(dictPath_, 1);
    dictRow->addWidget(browse);
    lay->addLayout(dictRow);

    lay->addWidget(Widgets::divider(card));
    lay->addWidget(Widgets::section(QStringLiteral("数据与配置"), card));
    dataDirLabel_ = Widgets::hint(QStringLiteral("配置目录：%1").arg(Settings::dataDir()), card);
    lay->addWidget(dataDirLabel_);

    auto *row = new QHBoxLayout();
    auto *openBtn = new QPushButton(QStringLiteral("打开配置目录"), card);
    connect(openBtn, &QPushButton::clicked, this, &SettingsPage::openDataDir);
    auto *resetBtn = new QPushButton(QStringLiteral("重置全部设置"), card);
    resetBtn->setObjectName(QStringLiteral("danger"));
    connect(resetBtn, &QPushButton::clicked, this, [this]() {
        const auto ret = QMessageBox::question(this, QStringLiteral("确认重置"),
                                               QStringLiteral("将清空全部本机配置（含已保存的令牌），是否继续？"));
        if (ret != QMessageBox::Yes)
            return;
        Settings::resetAll();
        baseUrl_->clear();
        apiKey_->clear();
        modelName_->clear();
        systemPrompt_->clear();
        dictPath_->clear();
        petToggle_->setChecked(false);
        iterations_->setValue(120000);
        updateRepo_->clear();
        autoCheck_->setChecked(true);
        updateStatus_->setText(QStringLiteral("尚未检查"));
        downloadButton_->setEnabled(false);
        assetUrl_.clear();
        emit petSettingsChanged();
        aiStatus_->setText(QStringLiteral("已重置"));
    });
    row->addWidget(openBtn);
    row->addWidget(resetBtn);
    row->addStretch(1);
    lay->addLayout(row);

    lay->addWidget(Widgets::divider(card));
    lay->addWidget(Widgets::section(QStringLiteral("关于"), card));
    lay->addWidget(Widgets::hint(
        QStringLiteral("batng_box %1 · C++17 / Qt 6 桌面工具箱\n"
                       "模块：加密解密、离线翻译、AI Agent、GitHub 管理、模型训练、桌面宠物、软件更新\n"
                       "本地优先：除 GitHub 与在线大模型外，所有功能均离线运行。\n"
                       "许可：MIT License + NO CLAUDE 附加条款")
            .arg(QCoreApplication::applicationVersion()),
        card));
    return card;
}

void SettingsPage::showEvent(QShowEvent *)
{
    dataDirLabel_->setText(QStringLiteral("配置目录：%1").arg(Settings::dataDir()));
}

void SettingsPage::saveAi()
{
    Settings::setAiBaseUrl(baseUrl_->text().trimmed());
    Settings::setAiApiKey(apiKey_->text().trimmed());
    Settings::setAiModel(modelName_->text().trimmed());
    Settings::setAiTemperature(temperature_->value());
    Settings::setAiSystemPrompt(systemPrompt_->text());

    if (baseUrl_->text().trimmed().isEmpty() || apiKey_->text().trimmed().isEmpty())
        aiStatus_->setText(QStringLiteral("已保存（离线模式）"));
    else
        aiStatus_->setText(QStringLiteral("已保存，可切换到在线模式"));
}

void SettingsPage::chooseDictionary()
{
    const QString path = QFileDialog::getOpenFileName(this, QStringLiteral("选择词库 JSON"), QString(),
                                                      QStringLiteral("JSON 文件 (*.json)"));
    if (path.isEmpty())
        return;
    Settings::setExtraDictPath(path);
    dictPath_->setText(path);
}

void SettingsPage::openDataDir()
{
    QDesktopServices::openUrl(QUrl::fromLocalFile(Settings::dataDir()));
}
