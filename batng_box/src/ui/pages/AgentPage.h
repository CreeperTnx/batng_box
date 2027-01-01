#pragma once

#include <QJsonArray>
#include <QWidget>

class AgentApi;
class LocalAgent;
class QCheckBox;
class QLabel;
class QPlainTextEdit;
class QPushButton;
class QTextBrowser;
class Translator;
class QShowEvent;
class QEvent;

class AgentPage : public QWidget
{
    Q_OBJECT
public:
    explicit AgentPage(QWidget *parent = nullptr);
    ~AgentPage() override;

signals:
    void settingsRequested();

protected:
    void showEvent(QShowEvent *event) override;
    bool eventFilter(QObject *object, QEvent *event) override;

private:
    void send();
    void clearChat();
    void appendMessage(const QString &role, const QString &text);
    void setBusy(bool busy);
    void refreshMode();

    Translator *translator_ = nullptr;
    LocalAgent *localAgent_ = nullptr;
    AgentApi *api_ = nullptr;

    QTextBrowser *chat_ = nullptr;
    QPlainTextEdit *input_ = nullptr;
    QPushButton *sendBtn_ = nullptr;
    QCheckBox *onlineToggle_ = nullptr;
    QLabel *modeLabel_ = nullptr;
    QJsonArray history_;
    bool busy_ = false;
};
