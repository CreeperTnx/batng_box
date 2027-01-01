#include "ui/DesktopPet.h"

#include "core/Settings.h"
#include "ui/Theme.h"

#include <QApplication>
#include <QContextMenuEvent>
#include <QCursor>
#include <QGuiApplication>
#include <QLinearGradient>
#include <QMenu>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QRandomGenerator>
#include <QScreen>
#include <QTimer>

#include <cmath>

DesktopPet::DesktopPet(QWidget *parent) : QWidget(parent)
{
    setWindowFlags(Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint | Qt::Tool
                   | Qt::NoDropShadowWindowHint);
    setAttribute(Qt::WA_TranslucentBackground, true);
    setAttribute(Qt::WA_ShowWithoutActivating, true);
    setCursor(Qt::OpenHandCursor);
    setWindowTitle(QStringLiteral("batng_box 宠物"));

    applyScale(Settings::petScale());

    timer_ = new QTimer(this);
    timer_->setInterval(40);
    connect(timer_, &QTimer::timeout, this, &DesktopPet::tick);
    timer_->start();
}

void DesktopPet::applyScale(double scale)
{
    scale_ = qBound(0.6, scale, 2.2);
    const int w = int(150 * scale_);
    const int h = int(160 * scale_);
    const QPoint oldPos = pos();
    resize(w, h);

    const QPoint saved = Settings::petPos();
    if (saved.x() < 0 || saved.y() < 0)
        placeAtDefaultPosition();
    else if (oldPos.isNull())
        move(saved);
    update();
}

void DesktopPet::placeAtDefaultPosition()
{
    QScreen *screen = QGuiApplication::primaryScreen();
    if (!screen)
        return;
    const QRect area = screen->availableGeometry();
    move(area.right() - width() - 40, area.bottom() - height() - 40);
}

void DesktopPet::tick()
{
    ++frame_;
    if (--blinkCooldown_ <= 0) {
        blinkFrames_ = 6;
        blinkCooldown_ = 90 + int(QRandomGenerator::global()->bounded(80));
    }
    if (blinkFrames_ > 0)
        --blinkFrames_;
    update();
}

void DesktopPet::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);

    const double s = scale_;
    const double bob = std::sin(frame_ / 14.0) * 4.0 * s;
    const double cx = width() / 2.0;
    const double baseY = height() - 20 * s + bob;

    // 地面阴影
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(0, 0, 0, 70));
    p.drawEllipse(QPointF(cx, height() - 12 * s), 46 * s, 9 * s);

    const QRectF bodyRect(cx - 46 * s, baseY - 78 * s, 92 * s, 78 * s);

    // 尾巴
    p.setPen(QPen(Theme::violet(), 7 * s, Qt::SolidLine, Qt::RoundCap));
    QPainterPath tail;
    const double wag = std::sin(frame_ / 9.0) * 12.0 * s;
    tail.moveTo(cx + 38 * s, baseY - 26 * s);
    tail.cubicTo(cx + 66 * s, baseY - 30 * s + wag, cx + 70 * s, baseY - 62 * s + wag,
                 cx + 54 * s, baseY - 72 * s + wag);
    p.drawPath(tail);

    // 耳朵
    p.setPen(Qt::NoPen);
    QLinearGradient earGrad(cx, bodyRect.top() - 22 * s, cx, bodyRect.top());
    earGrad.setColorAt(0.0, Theme::violet());
    earGrad.setColorAt(1.0, Theme::accent());
    p.setBrush(earGrad);
    QPainterPath ears;
    ears.moveTo(cx - 34 * s, bodyRect.top() + 12 * s);
    ears.lineTo(cx - 30 * s, bodyRect.top() - 22 * s);
    ears.lineTo(cx - 10 * s, bodyRect.top() + 2 * s);
    ears.closeSubpath();
    ears.moveTo(cx + 34 * s, bodyRect.top() + 12 * s);
    ears.lineTo(cx + 30 * s, bodyRect.top() - 22 * s);
    ears.lineTo(cx + 10 * s, bodyRect.top() + 2 * s);
    ears.closeSubpath();
    p.drawPath(ears);

    // 身体
    QLinearGradient bodyGrad(bodyRect.topLeft(), bodyRect.bottomRight());
    bodyGrad.setColorAt(0.0, QColor(0x5a, 0xcb, 0xff));
    bodyGrad.setColorAt(1.0, QColor(0x7a, 0x6c, 0xff));
    p.setBrush(bodyGrad);
    QPainterPath body;
    body.addRoundedRect(bodyRect, 44 * s, 40 * s);
    p.drawPath(body);

    // 眼睛（跟随鼠标）
    const QPoint local = mapFromGlobal(QCursor::pos());
    const double lookX = qBound(-1.0, (local.x() - cx) / (width() * 0.5), 1.0);
    const double lookY = qBound(-1.0, (local.y() - bodyRect.center().y()) / (height() * 0.6), 1.0);

    const double eyeY = bodyRect.center().y() - 6 * s;
    for (int side = -1; side <= 1; side += 2) {
        const double eyeX = cx + side * 17 * s;
        p.setPen(Qt::NoPen);
        if (blinkFrames_ > 0) {
            p.setPen(QPen(QColor(0x0c, 0x16, 0x22), 2.6 * s, Qt::SolidLine, Qt::RoundCap));
            p.drawLine(QPointF(eyeX - 7 * s, eyeY), QPointF(eyeX + 7 * s, eyeY));
            p.setPen(Qt::NoPen);
        } else {
            p.setBrush(QColor(0xf7, 0xfb, 0xff));
            p.drawEllipse(QPointF(eyeX, eyeY), 9.5 * s, 10.5 * s);
            p.setBrush(QColor(0x10, 0x1a, 0x26));
            p.drawEllipse(QPointF(eyeX + lookX * 3.4 * s, eyeY + lookY * 3.2 * s), 5.2 * s, 5.8 * s);
            p.setBrush(QColor(255, 255, 255, 220));
            p.drawEllipse(QPointF(eyeX + lookX * 3.4 * s - 1.8 * s, eyeY + lookY * 3.2 * s - 2.2 * s),
                          1.7 * s, 1.7 * s);
        }
    }

    // 腮红
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(255, 150, 190, 90));
    p.drawEllipse(QPointF(cx - 31 * s, bodyRect.center().y() + 12 * s), 7 * s, 4.5 * s);
    p.drawEllipse(QPointF(cx + 31 * s, bodyRect.center().y() + 12 * s), 7 * s, 4.5 * s);

    // 嘴巴
    p.setPen(QPen(QColor(0x10, 0x1a, 0x26), 2.2 * s, Qt::SolidLine, Qt::RoundCap));
    QPainterPath mouth;
    mouth.moveTo(cx - 7 * s, bodyRect.center().y() + 17 * s);
    mouth.quadTo(cx, bodyRect.center().y() + 24 * s, cx + 7 * s, bodyRect.center().y() + 17 * s);
    p.drawPath(mouth);
}

void DesktopPet::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton) {
        dragging_ = true;
        dragOffset_ = event->globalPosition().toPoint() - frameGeometry().topLeft();
        setCursor(Qt::ClosedHandCursor);
    }
}

void DesktopPet::mouseMoveEvent(QMouseEvent *event)
{
    if (dragging_ && (event->buttons() & Qt::LeftButton))
        move(event->globalPosition().toPoint() - dragOffset_);
}

void DesktopPet::mouseReleaseEvent(QMouseEvent *event)
{
    if (event->button() != Qt::LeftButton)
        return;
    dragging_ = false;
    setCursor(Qt::OpenHandCursor);
    Settings::setPetPos(pos());
}

void DesktopPet::mouseDoubleClickEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton)
        emit openToolboxRequested();
}

void DesktopPet::contextMenuEvent(QContextMenuEvent *event)
{
    QMenu menu(this);
    QAction *openAction = menu.addAction(QStringLiteral("打开工具箱"));
    QAction *hideAction = menu.addAction(QStringLiteral("隐藏宠物"));
    menu.addSeparator();
    QAction *quitAction = menu.addAction(QStringLiteral("退出 batng_box"));

    QAction *chosen = menu.exec(event->globalPos());
    if (chosen == openAction)
        emit openToolboxRequested();
    else if (chosen == hideAction)
        emit hideRequested();
    else if (chosen == quitAction)
        emit quitRequested();
}
