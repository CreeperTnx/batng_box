#include "ui/pages/GitHubPage.h"

#include "core/GitHubClient.h"
#include "core/Settings.h"
#include "ui/Theme.h"
#include "ui/Widgets.h"

#include <QCheckBox>
#include <QDesktopServices>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QShortcut>
#include <QShowEvent>
#include <QSplitter>
#include <QTabWidget>
#include <QTableWidget>
#include <QUrl>
#include <QVBoxLayout>

namespace {

QTableWidget *makeTable(QWidget *parent, const QStringList &headers)
{
    auto *table = new QTableWidget(parent);
    table->setColumnCount(headers.size());
    table->setHorizontalHeaderLabels(headers);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setSelectionMode(QAbstractItemView::SingleSelection);
    table->verticalHeader()->setVisible(false);
    table->horizontalHeader()->setStretchLastSection(true);
    table->horizontalHeader()->setHighlightSections(false);
    table->setShowGrid(false);
    table->setAlternatingRowColors(false);
    return table;
}

} // namespace

GitHubPage::GitHubPage(QWidget *parent) : QWidget(parent)
{
    client_ = new GitHubClient(this);

    connect(client_, &GitHubClient::verified, this,
            [this](const QString &login, const QString &name, int publicRepos, int privateRepos) {
                Settings::setGithubUser(login);
                userLabel_->setText(QStringLiteral("@%1%2 · 公开仓库 %3 / 私有 %4")
                                        .arg(login,
                                             name.isEmpty() ? QString() : QStringLiteral("（%1）").arg(name))
                                        .arg(publicRepos)
                                        .arg(privateRepos));
                userLabel_->setStyleSheet(QStringLiteral("color:%1;").arg(Theme::success().name()));
                setStatus(QStringLiteral("登录成功，正在加载仓库…"));
                refreshRepos();
            });

    connect(client_, &GitHubClient::reposLoaded, this, [this](const QJsonArray &repos) {
        repoList_->clear();
        for (const QJsonValue &v : repos) {
            const QJsonObject repo = v.toObject();
            const QString fullName = repo.value(QStringLiteral("full_name")).toString();
            const bool priv = repo.value(QStringLiteral("private")).toBool();
            auto *item = new QListWidgetItem(
                QStringLiteral("%1%2").arg(priv ? QStringLiteral("🔒 ") : QStringLiteral(""), fullName));
            item->setData(Qt::UserRole, fullName);
            item->setToolTip(repo.value(QStringLiteral("description")).toString());
            repoList_->addItem(item);
        }
        setStatus(QStringLiteral("已加载 %1 个仓库").arg(repos.size()));
    });

    connect(client_, &GitHubClient::branchesLoaded, this, [this](const QString &repo, const QJsonArray &items) {
        if (repo != currentRepo_)
            return;
        fillTable(branchTable_, items, 0);
    });
    connect(client_, &GitHubClient::issuesLoaded, this, [this](const QString &repo, const QJsonArray &items) {
        if (repo != currentRepo_)
            return;
        fillTable(issueTable_, items, 1);
    });
    connect(client_, &GitHubClient::pullsLoaded, this, [this](const QString &repo, const QJsonArray &items) {
        if (repo != currentRepo_)
            return;
        fillTable(pullTable_, items, 2);
    });
    connect(client_, &GitHubClient::commitsLoaded, this, [this](const QString &repo, const QJsonArray &items) {
        if (repo != currentRepo_)
            return;
        fillTable(commitTable_, items, 3);
    });
    connect(client_, &GitHubClient::issueCreated, this,
            [this](const QString &repo, int number, const QString &url) {
                setStatus(QStringLiteral("已在 %1 创建 Issue #%2").arg(repo).arg(number));
                QDesktopServices::openUrl(QUrl(url));
                client_->listIssues(repo);
            });
    connect(client_, &GitHubClient::repoCreated, this,
            [this](const QString &fullName, const QString &url) {
                setStatus(QStringLiteral("仓库已创建：%1").arg(fullName));
                QDesktopServices::openUrl(QUrl(url));
                refreshRepos();
            });
    connect(client_, &GitHubClient::requestFailed, this,
            [this](const QString &context, const QString &message) {
                setStatus(QStringLiteral("%1失败：%2").arg(context, message), true);
                if (context == QLatin1String("登录"))
                    QMessageBox::warning(this, QStringLiteral("登录失败"), message);
            });

    buildUi();
}

void GitHubPage::buildUi()
{
    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(30, 24, 30, 18);
    root->setSpacing(14);

    root->addWidget(Widgets::pageTitle(QStringLiteral("GitHub 管理")));
    root->addWidget(Widgets::pageSubtitle(
        QStringLiteral("使用个人访问令牌（PAT，仅需 repo 权限）管理仓库、分支、Issue、Pull Request 与提交。")));

    auto *authCard = Widgets::card(this);
    auto *authLay = new QHBoxLayout(authCard);
    authLay->setContentsMargins(16, 12, 16, 12);
    authLay->setSpacing(10);
    authLay->addWidget(Widgets::section(QStringLiteral("令牌"), authCard));

    tokenEdit_ = new QLineEdit(authCard);
    tokenEdit_->setEchoMode(QLineEdit::Password);
    tokenEdit_->setPlaceholderText(QStringLiteral("ghp_... 或 github_pat_..."));
    tokenEdit_->setText(Settings::githubToken());
    authLay->addWidget(tokenEdit_, 1);

    userLabel_ = Widgets::hint(Settings::githubUser().isEmpty()
                                   ? QStringLiteral("未登录")
                                   : QStringLiteral("@%1").arg(Settings::githubUser()),
                               authCard);
    authLay->addWidget(userLabel_);

    auto *loginBtn = Widgets::primaryButton(QStringLiteral("登录"), authCard);
    connect(loginBtn, &QPushButton::clicked, this, &GitHubPage::login);
    connect(tokenEdit_, &QLineEdit::returnPressed, this, &GitHubPage::login);
    authLay->addWidget(loginBtn);
    root->addWidget(authCard);

    auto *splitter = new QSplitter(Qt::Horizontal, this);
    splitter->setChildrenCollapsible(false);

    auto *leftCard = Widgets::card(this);
    auto *leftLay = new QVBoxLayout(leftCard);
    leftLay->setContentsMargins(14, 12, 14, 12);
    leftLay->setSpacing(10);
    auto *leftHead = new QHBoxLayout();
    leftHead->addWidget(Widgets::section(QStringLiteral("我的仓库"), leftCard));
    leftHead->addStretch(1);
    auto *refreshBtn = new QPushButton(QStringLiteral("刷新"), leftCard);
    connect(refreshBtn, &QPushButton::clicked, this, &GitHubPage::refreshRepos);
    auto *newRepoBtn = new QPushButton(QStringLiteral("新建"), leftCard);
    connect(newRepoBtn, &QPushButton::clicked, this, &GitHubPage::createRepo);
    leftHead->addWidget(refreshBtn);
    leftHead->addWidget(newRepoBtn);
    leftLay->addLayout(leftHead);

    repoList_ = new QListWidget(leftCard);
    repoList_->setMinimumWidth(240);
    connect(repoList_, &QListWidget::itemClicked, this, [this](QListWidgetItem *item) {
        openRepo(item->data(Qt::UserRole).toString());
    });
    leftLay->addWidget(repoList_, 1);
    splitter->addWidget(leftCard);

    auto *rightCard = Widgets::card(this);
    auto *rightLay = new QVBoxLayout(rightCard);
    rightLay->setContentsMargins(14, 12, 14, 12);
    rightLay->setSpacing(10);

    auto *repoHead = new QHBoxLayout();
    repoTitle_ = Widgets::section(QStringLiteral("未选择仓库"), rightCard);
    repoTitle_->setStyleSheet(QStringLiteral("font-size:14px;color:#e6edf7;"));
    repoMeta_ = Widgets::hint(QString(), rightCard);
    repoHead->addWidget(repoTitle_);
    repoHead->addSpacing(8);
    repoHead->addWidget(repoMeta_);
    repoHead->addStretch(1);
    auto *reloadBtn = new QPushButton(QStringLiteral("刷新"), rightCard);
    connect(reloadBtn, &QPushButton::clicked, this, &GitHubPage::reloadCurrentRepo);
    auto *newIssueBtn = new QPushButton(QStringLiteral("新建 Issue"), rightCard);
    connect(newIssueBtn, &QPushButton::clicked, this, &GitHubPage::createIssue);
    repoHead->addWidget(reloadBtn);
    repoHead->addWidget(newIssueBtn);
    rightLay->addLayout(repoHead);

    tabs_ = new QTabWidget(rightCard);
    branchTable_ = makeTable(tabs_, {QStringLiteral("分支"), QStringLiteral("最新提交")});
    issueTable_ = makeTable(tabs_, {QStringLiteral("#"), QStringLiteral("标题"), QStringLiteral("状态"), QStringLiteral("创建时间")});
    pullTable_ = makeTable(tabs_, {QStringLiteral("#"), QStringLiteral("标题"), QStringLiteral("状态"), QStringLiteral("创建时间")});
    commitTable_ = makeTable(tabs_, {QStringLiteral("SHA"), QStringLiteral("提交信息"), QStringLiteral("作者"), QStringLiteral("时间")});

    tabs_->addTab(branchTable_, QStringLiteral("分支"));
    tabs_->addTab(issueTable_, QStringLiteral("Issue"));
    tabs_->addTab(pullTable_, QStringLiteral("Pull Request"));
    tabs_->addTab(commitTable_, QStringLiteral("提交"));
    rightLay->addWidget(tabs_, 1);

    auto openLink = [this](QTableWidget *table, int urlColumn) {
        connect(table, &QTableWidget::cellDoubleClicked, this, [table, urlColumn](int row, int) {
            const auto *item = table->item(row, urlColumn);
            if (item && !item->data(Qt::UserRole).toString().isEmpty())
                QDesktopServices::openUrl(QUrl(item->data(Qt::UserRole).toString()));
        });
    };
    openLink(issueTable_, 1);
    openLink(pullTable_, 1);
    openLink(commitTable_, 0);

    splitter->addWidget(rightCard);
    splitter->setStretchFactor(0, 0);
    splitter->setStretchFactor(1, 1);
    splitter->setSizes({300, 900});
    root->addWidget(splitter, 1);

    statusLabel_ = Widgets::hint(QStringLiteral("就绪"), this);
    root->addWidget(statusLabel_);
}

void GitHubPage::showEvent(QShowEvent *)
{
    if (!client_->hasToken() && !Settings::githubToken().isEmpty())
        client_->setToken(Settings::githubToken());
}

void GitHubPage::setStatus(const QString &text, bool error)
{
    statusLabel_->setText(text);
    statusLabel_->setStyleSheet(
        QStringLiteral("color:%1;").arg(error ? Theme::danger().name() : Theme::muted().name()));
}

void GitHubPage::login()
{
    const QString token = tokenEdit_->text().trimmed();
    if (token.isEmpty()) {
        QMessageBox::information(this, QStringLiteral("需要令牌"),
                                 QStringLiteral("请先在 GitHub 生成个人访问令牌（PAT），粘贴到上方输入框。"));
        return;
    }
    Settings::setGithubToken(token);
    client_->setToken(token);
    setStatus(QStringLiteral("正在验证令牌…"));
    client_->verify();
}

void GitHubPage::refreshRepos()
{
    if (!client_->hasToken()) {
        setStatus(QStringLiteral("请先登录"), true);
        return;
    }
    setStatus(QStringLiteral("正在加载仓库…"));
    client_->listRepos();
}

void GitHubPage::openRepo(const QString &fullName)
{
    if (fullName.isEmpty())
        return;
    currentRepo_ = fullName;
    repoTitle_->setText(fullName);
    repoMeta_->setText(QStringLiteral("正在加载…"));
    client_->listBranches(fullName);
    client_->listIssues(fullName);
    client_->listPulls(fullName);
    client_->listCommits(fullName);
    setStatus(QStringLiteral("已选择 %1").arg(fullName));
}

void GitHubPage::reloadCurrentRepo()
{
    if (currentRepo_.isEmpty()) {
        setStatus(QStringLiteral("请先选择仓库"), true);
        return;
    }
    openRepo(currentRepo_);
}

void GitHubPage::fillTable(QTableWidget *table, const QJsonArray &items, int kind)
{
    table->setRowCount(items.size());
    for (int row = 0; row < items.size(); ++row) {
        const QJsonObject obj = items.at(row).toObject();
        auto setCell = [table, row](int col, const QString &text, const QString &link = QString()) {
            auto *item = new QTableWidgetItem(text);
            if (!link.isEmpty())
                item->setData(Qt::UserRole, link);
            item->setToolTip(text);
            table->setItem(row, col, item);
        };

        if (kind == 0) {
            setCell(0, obj.value(QStringLiteral("name")).toString());
            const QJsonObject commit = obj.value(QStringLiteral("commit")).toObject();
            setCell(1, commit.value(QStringLiteral("sha")).toString().left(7) + QStringLiteral("  ")
                           + commit.value(QStringLiteral("commit")).toObject()
                                 .value(QStringLiteral("message")).toString().section(QLatin1Char('\n'), 0, 0));
        } else if (kind == 1) {
            setCell(0, QStringLiteral("#%1").arg(obj.value(QStringLiteral("number")).toInt()));
            setCell(1, obj.value(QStringLiteral("title")).toString(),
                    obj.value(QStringLiteral("html_url")).toString());
            setCell(2, obj.value(QStringLiteral("state")).toString());
            setCell(3, obj.value(QStringLiteral("created_at")).toString().left(10));
        } else if (kind == 2) {
            setCell(0, QStringLiteral("#%1").arg(obj.value(QStringLiteral("number")).toInt()));
            setCell(1, obj.value(QStringLiteral("title")).toString(),
                    obj.value(QStringLiteral("html_url")).toString());
            setCell(2, obj.value(QStringLiteral("state")).toString());
            setCell(3, obj.value(QStringLiteral("created_at")).toString().left(10));
        } else {
            setCell(0, obj.value(QStringLiteral("sha")).toString().left(8),
                    obj.value(QStringLiteral("html_url")).toString());
            setCell(1, obj.value(QStringLiteral("commit")).toObject()
                           .value(QStringLiteral("message")).toString().section(QLatin1Char('\n'), 0, 0));
            setCell(2, obj.value(QStringLiteral("commit")).toObject()
                           .value(QStringLiteral("author")).toObject()
                           .value(QStringLiteral("name")).toString());
            setCell(3, obj.value(QStringLiteral("commit")).toObject()
                           .value(QStringLiteral("author")).toObject()
                           .value(QStringLiteral("date")).toString().left(10));
        }
    }
    table->resizeColumnsToContents();
}

void GitHubPage::createIssue()
{
    if (currentRepo_.isEmpty()) {
        setStatus(QStringLiteral("请先选择仓库"), true);
        return;
    }

    QDialog dialog(this);
    dialog.setWindowTitle(QStringLiteral("在 %1 新建 Issue").arg(currentRepo_));
    dialog.setMinimumWidth(520);
    auto *lay = new QVBoxLayout(&dialog);
    lay->setSpacing(10);
    lay->addWidget(Widgets::section(QStringLiteral("标题"), &dialog));
    auto *titleEdit = new QLineEdit(&dialog);
    lay->addWidget(titleEdit);
    lay->addWidget(Widgets::section(QStringLiteral("描述"), &dialog));
    auto *bodyEdit = new QPlainTextEdit(&dialog);
    bodyEdit->setMinimumHeight(160);
    lay->addWidget(bodyEdit);
    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
    buttons->button(QDialogButtonBox::Ok)->setText(QStringLiteral("创建"));
    buttons->button(QDialogButtonBox::Cancel)->setText(QStringLiteral("取消"));
    connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    lay->addWidget(buttons);

    if (dialog.exec() != QDialog::Accepted)
        return;
    if (titleEdit->text().trimmed().isEmpty()) {
        setStatus(QStringLiteral("Issue 标题不能为空"), true);
        return;
    }
    client_->createIssue(currentRepo_, titleEdit->text().trimmed(), bodyEdit->toPlainText());
    setStatus(QStringLiteral("正在创建 Issue…"));
}

void GitHubPage::createRepo()
{
    QDialog dialog(this);
    dialog.setWindowTitle(QStringLiteral("新建仓库"));
    dialog.setMinimumWidth(460);
    auto *lay = new QVBoxLayout(&dialog);
    lay->setSpacing(10);
    lay->addWidget(Widgets::section(QStringLiteral("仓库名"), &dialog));
    auto *nameEdit = new QLineEdit(&dialog);
    nameEdit->setPlaceholderText(QStringLiteral("my-new-repo"));
    lay->addWidget(nameEdit);
    lay->addWidget(Widgets::section(QStringLiteral("描述"), &dialog));
    auto *descEdit = new QLineEdit(&dialog);
    lay->addWidget(descEdit);
    auto *privateBox = new QCheckBox(QStringLiteral("私有仓库"), &dialog);
    lay->addWidget(privateBox);
    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
    buttons->button(QDialogButtonBox::Ok)->setText(QStringLiteral("创建"));
    buttons->button(QDialogButtonBox::Cancel)->setText(QStringLiteral("取消"));
    connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    lay->addWidget(buttons);

    if (dialog.exec() != QDialog::Accepted)
        return;
    client_->createRepo(nameEdit->text().trimmed(), privateBox->isChecked(), descEdit->text());
    setStatus(QStringLiteral("正在创建仓库…"));
}
