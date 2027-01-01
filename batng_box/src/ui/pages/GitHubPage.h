#pragma once

#include <QJsonArray>
#include <QWidget>

class GitHubClient;
class QLabel;
class QLineEdit;
class QListWidget;
class QPushButton;
class QTableWidget;
class QTabWidget;
class QShowEvent;

class GitHubPage : public QWidget
{
    Q_OBJECT
public:
    explicit GitHubPage(QWidget *parent = nullptr);

protected:
    void showEvent(QShowEvent *event) override;

private:
    void buildUi();
    void login();
    void refreshRepos();
    void openRepo(const QString &fullName);
    void reloadCurrentRepo();
    void createIssue();
    void createRepo();
    void fillTable(QTableWidget *table, const QJsonArray &items, int kind);
    void setStatus(const QString &text, bool error = false);

    GitHubClient *client_ = nullptr;
    QLineEdit *tokenEdit_ = nullptr;
    QLabel *userLabel_ = nullptr;
    QLabel *statusLabel_ = nullptr;
    QListWidget *repoList_ = nullptr;
    QLabel *repoTitle_ = nullptr;
    QLabel *repoMeta_ = nullptr;
    QTabWidget *tabs_ = nullptr;
    QTableWidget *branchTable_ = nullptr;
    QTableWidget *issueTable_ = nullptr;
    QTableWidget *pullTable_ = nullptr;
    QTableWidget *commitTable_ = nullptr;
    QString currentRepo_;
};
