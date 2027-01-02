#include "ui/MainWindow.h"

#include "core/Settings.h"
#include "core/Updater.h"
#include "ui/DesktopPet.h"
#include "ui/Theme.h"
#include "ui/Widgets.h"
#include "ui/pages/AgentPage.h"
#include "ui/pages/CryptoPage.h"
#include "ui/pages/GitHubPage.h"
#include "ui/pages/SettingsPage.h"
#include "ui/pages/TrainPage.h"
#include "ui/pages/TranslatePage.h"

#include <QApplication>
#include <QCloseEvent>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QMenu>
#include <QPushButton>
#include <QStackedWidget>
#include <QStatusBar>
#include <QSystemTrayIcon>
#include <QTimer>
#include <QUrl>
#include <QVBoxLayout>
#include <QDesktopServices>

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent)
{
    setWindowTitle(QStringLiteral("batng_box"));
    resize(1200, 780);
    setMinimumSize(980, 640);

    buildUi();
    setupTray();
    applyPetSettings();

    // 启动时静默检查更新（可在设置页关闭，未填写更新仓库时跳过）
    const QString repo = Settings::updateRepo().trimmed();
    if (Settings::autoCheckUpdate() && !repo.isEmpty()) {
        auto *updater = new Updater(this);
        updater->setToken(Settings::githubToken());
        connect(updater, &Updater::updateAvailable, this,
                [this](const QString &version, const QString &, const QString &page,
                       const QString &, const QString &, qint64) {
                    releasePage_ = page;
                    const QString text = QStringLiteral("发现新版本 v%1，可在「设置 → 软件更新」中下载").arg(version);
                    statusBar()->showMessage(text, 20000);
                    if (tray_ && tray_->isVisible())
                        tray_->showMessage(QStringLiteral("batng_box 有新版本"), text,
                                           QSystemTrayIcon::Information, 8000);
                });
        QTimer::singleShot(1500, updater, [updater, repo]() { updater->check(repo); });
    }

    connect(tray_, &QSystemTrayIcon::messageClicked, this, [this]() {
        if (!releasePage_.isEmpty())
            QDesktopServices::openUrl(QUrl(releasePage_));
    });
}

MainWindow::~MainWindow() = default;

void MainWindow::buildUi()
{
    auto *central = new QWidget(this);
    central->setObjectName(QStringLiteral("root"));
    auto *layout = new QHBoxLayout(central);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);

    // ---------------------------------------------------------------- 侧边栏
    auto *sidebar = new QWidget(central);
    sidebar->setObjectName(QStringLiteral("sidebar"));
    sidebar->setFixedWidth(216);
    auto *side = new QVBoxLayout(sidebar);
    side->setContentsMargins(16, 20, 16, 16);
    side->setSpacing(6);

    auto *brandRow = new QHBoxLayout();
    auto *logo = new QLabel(sidebar);
    logo->setPixmap(Theme::appPixmap(34));
    logo->setFixedSize(34, 34);
    brandRow->addWidget(logo);

    auto *brandCol = new QVBoxLayout();
    brandCol->setSpacing(0);
    auto *brand = new QLabel(QStringLiteral("batng_box"), sidebar);
    brand->setObjectName(QStringLiteral("brand"));
    auto *brandSub = new QLabel(QStringLiteral("本地优先工具箱"), sidebar);
    brandSub->setObjectName(QStringLiteral("brandSub"));
    brandCol->addWidget(brand);
    brandCol->addWidget(brandSub);
    brandRow->addLayout(brandCol);
    brandRow->addStretch(1);
    side->addLayout(brandRow);
    side->addSpacing(18);

    stack_ = new QStackedWidget(central);

    auto *cryptoPage = new CryptoPage(stack_);
    auto *translatePage = new TranslatePage(stack_);
    auto *agentPage = new AgentPage(stack_);
    auto *githubPage = new GitHubPage(stack_);
    auto *trainPage = new TrainPage(stack_);
    auto *settingsPage = new SettingsPage(stack_);

    stack_->addWidget(cryptoPage);
    stack_->addWidget(translatePage);
    stack_->addWidget(agentPage);
    stack_->addWidget(githubPage);
    stack_->addWidget(trainPage);
    stack_->addWidget(settingsPage);
    stack_->setObjectName(QStringLiteral("pageHost"));

    side->addWidget(addNav(QStringLiteral("加密 / 解密"), QStringLiteral("crypto")));
    side->addWidget(addNav(QStringLiteral("离线翻译"), QStringLiteral("translate")));
    side->addWidget(addNav(QStringLiteral("AI Agent"), QStringLiteral("agent")));
    side->addWidget(addNav(QStringLiteral("GitHub 管理"), QStringLiteral("github")));
    side->addWidget(addNav(QStringLiteral("模型训练"), QStringLiteral("train")));
    side->addStretch(1);

    auto *divider = Widgets::divider(sidebar);
    side->addWidget(divider);
    side->addSpacing(6);

    petNav_ = new QPushButton(QStringLiteral("桌面宠物"), sidebar);
    petNav_->setObjectName(QStringLiteral("nav"));
    petNav_->setCheckable(true);
    petNav_->setIcon(Theme::icon(QStringLiteral("pet"), Theme::muted(), 20));
    petNav_->setIconSize(QSize(20, 20));
    petNav_->setCursor(Qt::PointingHandCursor);
    petNav_->setToolTip(QStringLiteral("开启 / 关闭桌面宠物（默认关闭）"));
    connect(petNav_, &QPushButton::toggled, this, [this](bool on) { setPetEnabled(on); });
    side->addWidget(petNav_);

    side->addWidget(addNav(QStringLiteral("设置"), QStringLiteral("settings")));

    auto *footNote = Widgets::hint(QStringLiteral("v%1 · C++17 / Qt6").arg(QApplication::applicationVersion()),
                                   sidebar);
    side->addSpacing(8);
    side->addWidget(footNote);

    layout->addWidget(sidebar);
    layout->addWidget(stack_, 1);
    setCentralWidget(central);

    connect(agentPage, &AgentPage::settingsRequested, this, [this]() { switchPage(5); });
    connect(settingsPage, &SettingsPage::petSettingsChanged, this, [this]() { applyPetSettings(); });

    switchPage(0);
}

QPushButton *MainWindow::addNav(const QString &text, const QString &iconKind)
{
    auto *button = new QPushButton(text, this);
    button->setObjectName(QStringLiteral("nav"));
    button->setCheckable(true);
    button->setIcon(Theme::icon(iconKind, Theme::muted(), 20));
    button->setIconSize(QSize(20, 20));
    button->setCursor(Qt::PointingHandCursor);

    const int index = navs_.size();
    navs_.append(button);
    connect(button, &QPushButton::clicked, this, [this, index]() { switchPage(index); });
    return button;
}

void MainWindow::switchPage(int index)
{
    stack_->setCurrentIndex(index);
    const QStringList kinds = {QStringLiteral("crypto"), QStringLiteral("translate"),
                               QStringLiteral("agent"),  QStringLiteral("github"),
                               QStringLiteral("train"),  QStringLiteral("settings")};
    for (int i = 0; i < navs_.size() && i < kinds.size(); ++i) {
        navs_.at(i)->setChecked(i == index);
        navs_.at(i)->setIcon(Theme::icon(kinds.at(i), i == index ? Theme::accent() : Theme::muted(), 20));
    }
}

void MainWindow::setupTray()
{
    if (!QSystemTrayIcon::isSystemTrayAvailable())
        return;

    tray_ = new QSystemTrayIcon(Theme::appIcon(), this);
    tray_->setToolTip(QStringLiteral("batng_box 工具箱"));

    auto *menu = new QMenu(this);
    auto *showAction = menu->addAction(QStringLiteral("显示工具箱"));
    connect(showAction, &QAction::triggered, this, &MainWindow::showWindow);

    petAction_ = menu->addAction(QStringLiteral("桌面宠物"));
    petAction_->setCheckable(true);
    petAction_->setChecked(Settings::petEnabled());
    connect(petAction_, &QAction::toggled, this, [this](bool on) { setPetEnabled(on); });

    menu->addSeparator();
    auto *quitAction = menu->addAction(QStringLiteral("退出"));
    connect(quitAction, &QAction::triggered, qApp, &QApplication::quit);

    tray_->setContextMenu(menu);
    connect(tray_, &QSystemTrayIcon::activated, this,
            [this](QSystemTrayIcon::ActivationReason reason) {
                if (reason == QSystemTrayIcon::Trigger || reason == QSystemTrayIcon::DoubleClick)
                    showWindow();
            });
    tray_->show();
}

void MainWindow::setPetEnabled(bool on)
{
    Settings::setPetEnabled(on);
    applyPetSettings();
}

void MainWindow::applyPetSettings()
{
    const bool enabled = Settings::petEnabled();

    if (petNav_)
        petNav_->setChecked(enabled);
    if (petAction_)
        petAction_->setChecked(enabled);

    if (!enabled) {
        hidePet();
        return;
    }
    showPet();
}

void MainWindow::showPet()
{
    if (!pet_) {
        pet_ = new DesktopPet();
        connect(pet_, &DesktopPet::openToolboxRequested, this, [this]() {
            showWindow();
            raise();
            activateWindow();
        });
        connect(pet_, &DesktopPet::hideRequested, this, [this]() {
            Settings::setPetEnabled(false);
            applyPetSettings();
        });
        connect(pet_, &DesktopPet::quitRequested, qApp, &QApplication::quit);
    }
    pet_->applyScale(Settings::petScale());
    pet_->show();
}

void MainWindow::hidePet()
{
    if (pet_)
        pet_->hide();
}

bool MainWindow::petVisible() const
{
    return pet_ && pet_->isVisible();
}

void MainWindow::showWindow()
{
    showNormal();
    raise();
    activateWindow();
}
