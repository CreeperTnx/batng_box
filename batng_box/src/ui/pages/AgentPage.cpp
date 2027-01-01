#include "ui/pages/AgentPage.h"

#include "core/LocalAgent.h"
#include "core/Settings.h"
#include "core/Translator.h"
#include "ui/Theme.h"
#include "ui/Widgets.h"

#include <QCheckBox>
#include <QEvent>
#include <QHBoxLayout>
#include <QJsonObject>
#include <QKeyEvent>
#include <QLabel>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QRegularExpression>
#include <QScrollBar>
#include <QShowEvent>
#include <QTextBrowser>
#include <QTextDocument>
#include <QVBoxLayout>

#include <memory>

namespace {

QString escapeHtml(const QString &text)
{
    QString out = text;
    out.replace(QLatin1Char('&'), QStringLiteral("&amp;"));
    out.replace(QLatin1Char('<'), QStringLiteral("&lt;"));
    out.replace(QLatin1Char('>'), QStringLiteral("&gt;"));
    return out;
}

QString markdownLite(const QString &text)
{
    QString html = escapeHtml(text);

    // `code` → 行内代码
    html.replace(QRegularExpression(QStringLiteral("`([^`]+)`")),
                 QStringLiteral("<span style=\"font-family:Consolas,Menlo,monospace;color:#9fe0ff;\">\\1</span>"));
    // **bold**
    html.replace(QRegularExpression(QStringLiteral("\\*\\*([^*]+)\\*\\*")), QStringLiteral("<b>\\1</b>"));
    // 引用行
    html.replace(QRegularExpression(QStringLiteral("(?m)^&gt; (.*)$")),
                 QStringLiteral("<span style=\"color:#8b9ab3;\">▎\\1</span>"));
    html.replace(QStringLiteral("\n"), QStringLiteral("<br/>"));
    return html;
}

} // namespace

AgentPage::AgentPage(QWidget *parent) : QWidget(parent)
{
    translator_ = new Translator();
    translator_->loadBuiltin();
    localAgent_ = new LocalAgent(translator_);
    api_ = new AgentApi(this);

    connect(api_, &AgentApi::answered, this, [this](const QString &text, const QString &model) {
        Q_UNUSED(model);
        setBusy(false);
        appendMessage(QStringLiteral("bot"), text);
        QJsonObject assistant;
        assistant.insert(QStringLiteral("role"), QStringLiteral("assistant"));
        assistant.insert(QStringLiteral("content"), text);
        history_.append(assistant);
    });
    connect(api_, &AgentApi::failed, this, [this](const QString &message) {
        setBusy(false);
        appendMessage(QStringLiteral("bot"), QStringLiteral("在线请求失败：%1").arg(message));
    });

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(30, 24, 30, 18);
    root->setSpacing(14);

    root->addWidget(Widgets::pageTitle(QStringLiteral("AI Agent")));
    root->addWidget(Widgets::pageSubtitle(
        QStringLiteral("默认离线：内置意图识别与本地工具（计算、翻译、哈希、编码、随机口令、知识库）。"
                       "填入你自己的 API 后可切换为在线大模型自由对话。")));

    auto *bar = Widgets::card(this);
    auto *barLay = new QHBoxLayout(bar);
    barLay->setContentsMargins(16, 12, 16, 12);
    barLay->setSpacing(10);

    modeLabel_ = Widgets::section(QStringLiteral("离线模式"), bar);
    barLay->addWidget(modeLabel_);
    barLay->addStretch(1);

    onlineToggle_ = new QCheckBox(QStringLiteral("使用在线大模型"), bar);
    connect(onlineToggle_, &QCheckBox::toggled, this, [this](bool) { refreshMode(); });
    barLay->addWidget(onlineToggle_);

    auto *configBtn = new QPushButton(QStringLiteral("API 设置"), bar);
    connect(configBtn, &QPushButton::clicked, this, &AgentPage::settingsRequested);
    barLay->addWidget(configBtn);

    auto *clearBtn = new QPushButton(QStringLiteral("清空对话"), bar);
    connect(clearBtn, &QPushButton::clicked, this, &AgentPage::clearChat);
    barLay->addWidget(clearBtn);
    root->addWidget(bar);

    auto *chatCard = Widgets::card(this);
    auto *chatLay = new QVBoxLayout(chatCard);
    chatLay->setContentsMargins(16, 14, 16, 14);
    chatLay->setSpacing(10);
    chat_ = new QTextBrowser(chatCard);
    chat_->setOpenExternalLinks(true);
    chat_->setFrameShape(QFrame::NoFrame);
    chat_->document()->setDefaultStyleSheet(
        QStringLiteral("body { color:#dfe8f5; font-size:13px; } "
                       "p { margin: 2px 0; } "
                       "b { color:#eaf3ff; }"));
    chatLay->addWidget(chat_, 1);

    auto *inputRow = new QHBoxLayout();
    inputRow->setSpacing(10);
    input_ = new QPlainTextEdit(chatCard);
    input_->setPlaceholderText(QStringLiteral("输入问题，回车发送（Shift+回车换行）…"));
    input_->setFixedHeight(76);
    input_->installEventFilter(this);
    inputRow->addWidget(input_, 1);

    auto *right = new QVBoxLayout();
    right->setSpacing(8);
    sendBtn_ = Widgets::primaryButton(QStringLiteral("发送"), chatCard);
    sendBtn_->setMinimumHeight(34);
    connect(sendBtn_, &QPushButton::clicked, this, &AgentPage::send);
    auto *helpBtn = new QPushButton(QStringLiteral("能力"), chatCard);
    connect(helpBtn, &QPushButton::clicked, this, [this]() {
        input_->setPlainText(QStringLiteral("帮助"));
        send();
    });
    right->addWidget(sendBtn_);
    right->addWidget(helpBtn);
    inputRow->addLayout(right);
    chatLay->addLayout(inputRow);

    root->addWidget(chatCard, 1);

    appendMessage(QStringLiteral("bot"),
                  QStringLiteral("你好，我是 **batng_box** 本地助手。\n"
                                 "可以试试：`计算 (3+5)*2`、`翻译 今天天气很好`、`sha256 hello`、"
                                 "`随机密码 20`、或问 `AES 是什么`。"));
    refreshMode();
}

void AgentPage::showEvent(QShowEvent *)
{
    refreshMode();
}

AgentPage::~AgentPage()
{
    delete localAgent_;
    delete translator_;
}

bool AgentPage::eventFilter(QObject *object, QEvent *event)
{
    if (object == input_ && event->type() == QEvent::KeyPress) {
        auto *key = static_cast<QKeyEvent *>(event);
        if ((key->key() == Qt::Key_Return || key->key() == Qt::Key_Enter)
            && !(key->modifiers() & Qt::ShiftModifier)) {
            send();
            return true;
        }
    }
    return QWidget::eventFilter(object, event);
}

void AgentPage::refreshMode()
{
    const bool online = onlineToggle_->isChecked() && AgentApi::configured();
    if (onlineToggle_->isChecked() && !AgentApi::configured()) {
        modeLabel_->setText(QStringLiteral("在线模式未配置 —— 请先在「API 设置」填入 Base URL 与 Key"));
        modeLabel_->setStyleSheet(QStringLiteral("color:%1;").arg(Theme::warning().name()));
        return;
    }
    if (online) {
        modeLabel_->setText(QStringLiteral("在线模式 · %1")
                                .arg(Settings::aiModel().isEmpty() ? QStringLiteral("默认模型")
                                                                   : Settings::aiModel()));
        modeLabel_->setStyleSheet(QStringLiteral("color:%1;").arg(Theme::success().name()));
    } else {
        modeLabel_->setText(QStringLiteral("离线模式 · 本地工具链"));
        modeLabel_->setStyleSheet(QStringLiteral("color:%1;").arg(Theme::accent().name()));
    }
}

void AgentPage::appendMessage(const QString &role, const QString &text)
{
    const bool user = role == QLatin1String("user");
    const QString who = user ? QStringLiteral("你") : QStringLiteral("batng_box");
    const QString color = user ? Theme::violet().name() : Theme::accent().name();

    chat_->append(QStringLiteral(
                      "<p style=\"margin:14px 0 6px 0;color:%1;\"><b>%2</b></p>"
                      "<p style=\"margin:0 0 10px 0;\">%3</p>")
                      .arg(color, who, markdownLite(text)));
    chat_->verticalScrollBar()->setValue(chat_->verticalScrollBar()->maximum());
}

void AgentPage::clearChat()
{
    chat_->clear();
    history_ = QJsonArray();
    appendMessage(QStringLiteral("bot"), QStringLiteral("对话已清空，随时可以开始新的问题。"));
}

void AgentPage::setBusy(bool busy)
{
    busy_ = busy;
    sendBtn_->setEnabled(!busy);
    input_->setEnabled(!busy);
    sendBtn_->setText(busy ? QStringLiteral("思考中…") : QStringLiteral("发送"));
}

void AgentPage::send()
{
    if (busy_)
        return;
    const QString text = input_->toPlainText().trimmed();
    if (text.isEmpty())
        return;

    appendMessage(QStringLiteral("user"), text);
    input_->clear();

    const bool online = onlineToggle_->isChecked() && AgentApi::configured();
    if (!online) {
        QString tool;
        const QString reply = localAgent_->respond(text, &tool);
        appendMessage(QStringLiteral("bot"), reply);
        return;
    }

    QJsonObject userMessage;
    userMessage.insert(QStringLiteral("role"), QStringLiteral("user"));
    userMessage.insert(QStringLiteral("content"), text);
    history_.append(userMessage);
    while (history_.size() > 20)
        history_.removeFirst();

    QJsonArray messages;
    QJsonObject system;
    system.insert(QStringLiteral("role"), QStringLiteral("system"));
    system.insert(QStringLiteral("content"), Settings::aiSystemPrompt());
    messages.append(system);
    for (const QJsonValue &v : history_)
        messages.append(v);

    setBusy(true);
    api_->ask(messages);
}
