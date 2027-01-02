#include "ui/Theme.h"

#include <QApplication>
#include <QFile>
#include <QFont>
#include <QPainter>
#include <QPainterPath>
#include <QPalette>
#include <QStyleFactory>

#include <cmath>

namespace {

void strokePath(QPainter &p, const QPainterPath &path)
{
    p.drawPath(path);
}

void drawDots(QPainter &p, const QColor &color, const QVector<QPointF> &points, qreal radius)
{
    p.setBrush(color);
    p.setPen(Qt::NoPen);
    for (const QPointF &pt : points)
        p.drawEllipse(pt, radius, radius);
    p.setBrush(Qt::NoBrush);
    QPen pen(color);
    pen.setWidthF(1.7);
    pen.setCapStyle(Qt::RoundCap);
    p.setPen(pen);
}

} // namespace

namespace Theme {

void paintGlyph(QPainter &p, const QString &kind, const QColor &color)
{
    QPen pen(color);
    pen.setWidthF(1.7);
    pen.setCapStyle(Qt::RoundCap);
    pen.setJoinStyle(Qt::RoundJoin);
    p.setPen(pen);
    p.setBrush(Qt::NoBrush);

    if (kind == QLatin1String("crypto")) {
        QPainterPath body;
        body.addRoundedRect(QRectF(5.0, 10.8, 14.0, 9.0), 2.4, 2.4);
        strokePath(p, body);
        QPainterPath shackle;
        shackle.moveTo(8.2, 10.9);
        shackle.cubicTo(8.2, 4.4, 15.8, 4.4, 15.8, 10.9);
        strokePath(p, shackle);
        drawDots(p, color, {QPointF(12.0, 15.4)}, 1.5);
        return;
    }
    if (kind == QLatin1String("translate")) {
        p.drawEllipse(QPointF(12, 12), 8.0, 8.0);
        p.drawEllipse(QPointF(12, 12), 3.6, 8.0);
        p.drawLine(QPointF(4.2, 12.0), QPointF(19.8, 12.0));
        return;
    }
    if (kind == QLatin1String("agent")) {
        QPainterPath head;
        head.addRoundedRect(QRectF(4.0, 8.6, 16.0, 10.8), 3.0, 3.0);
        strokePath(p, head);
        p.drawLine(QPointF(12.0, 8.6), QPointF(12.0, 5.4));
        drawDots(p, color, {QPointF(12.0, 4.3)}, 1.25);
        drawDots(p, color, {QPointF(9.2, 13.2), QPointF(14.8, 13.2)}, 1.15);
        p.drawLine(QPointF(9.8, 16.6), QPointF(14.2, 16.6));
        return;
    }
    if (kind == QLatin1String("github")) {
        drawDots(p, color, {QPointF(8.0, 5.4), QPointF(8.0, 18.6), QPointF(16.4, 9.2)}, 2.1);
        p.drawLine(QPointF(8.0, 7.6), QPointF(8.0, 16.4));
        QPainterPath link;
        link.moveTo(8.0, 11.6);
        link.cubicTo(8.6, 9.6, 13.6, 9.2, 14.6, 9.2);
        strokePath(p, link);
        return;
    }
    if (kind == QLatin1String("train")) {
        QPainterPath bars;
        bars.moveTo(5.2, 19.4);
        bars.lineTo(5.2, 15.0);
        bars.moveTo(9.8, 19.4);
        bars.lineTo(9.8, 11.4);
        bars.moveTo(14.4, 19.4);
        bars.lineTo(14.4, 14.2);
        bars.moveTo(19.0, 19.4);
        bars.lineTo(19.0, 6.8);
        strokePath(p, bars);
        p.drawLine(QPointF(3.2, 19.4), QPointF(21.0, 19.4));
        return;
    }
    if (kind == QLatin1String("settings")) {
        p.drawEllipse(QPointF(12, 12), 3.4, 3.4);
        for (int i = 0; i < 8; ++i) {
            const double a = i * M_PI / 4.0;
            p.drawLine(QPointF(12 + 5.9 * std::cos(a), 12 + 5.9 * std::sin(a)),
                       QPointF(12 + 7.8 * std::cos(a), 12 + 7.8 * std::sin(a)));
        }
        return;
    }
    if (kind == QLatin1String("pet")) {
        p.drawEllipse(QPointF(12, 13.6), 6.4, 6.0);
        QPainterPath ears;
        ears.moveTo(6.6, 9.6);
        ears.lineTo(7.4, 4.6);
        ears.lineTo(10.8, 7.6);
        ears.moveTo(17.4, 9.6);
        ears.lineTo(16.6, 4.6);
        ears.lineTo(13.2, 7.6);
        strokePath(p, ears);
        drawDots(p, color, {QPointF(9.6, 12.8), QPointF(14.4, 12.8)}, 1.05);
        p.drawLine(QPointF(12.0, 14.6), QPointF(12.0, 15.6));
        return;
    }
    if (kind == QLatin1String("home")) {
        QPainterPath roof;
        roof.moveTo(3.4, 11.2);
        roof.lineTo(12.0, 4.2);
        roof.lineTo(20.6, 11.2);
        strokePath(p, roof);
        QPainterPath body;
        body.moveTo(5.8, 10.4);
        body.lineTo(5.8, 19.6);
        body.lineTo(18.2, 19.6);
        body.lineTo(18.2, 10.4);
        strokePath(p, body);
        return;
    }
    // 默认：圆圈
    p.drawEllipse(QPointF(12, 12), 7.0, 7.0);
}

QPixmap glyphPixmap(const QString &kind, const QColor &color, int size, qreal dpr)
{
    const int px = qMax(8, int(size * dpr));
    QPixmap pm(px, px);
    pm.setDevicePixelRatio(dpr);
    pm.fill(Qt::transparent);

    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing, true);
    p.scale(px / 24.0, px / 24.0);
    paintGlyph(p, kind, color);
    p.end();
    return pm;
}

QIcon icon(const QString &kind, const QColor &color, int size)
{
    QIcon ic;
    ic.addPixmap(glyphPixmap(kind, color, size, 1.0), QIcon::Normal);
    ic.addPixmap(glyphPixmap(kind, color.lighter(120), size, 2.0), QIcon::Active);
    return ic;
}

QPixmap appPixmap(int size)
{
    const int px = qMax(16, size);

    // 优先使用打包进来的图标资源，资源缺失时回落到现场绘制的备用图标
    static const QPixmap embedded(QStringLiteral(":/icons/app-256.png"));
    if (!embedded.isNull()) {
        QPixmap pm = embedded.scaled(px, px, Qt::KeepAspectRatio, Qt::SmoothTransformation);
        pm.setDevicePixelRatio(1.0);
        return pm;
    }

    QPixmap pm(px, px);
    pm.setDevicePixelRatio(1.0);
    pm.fill(Qt::transparent);

    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing, true);
    const qreal radius = px * 0.235;

    // 纯色平涂，不使用渐变
    p.setPen(Qt::NoPen);
    p.setBrush(accent());
    p.drawRoundedRect(QRectF(0, 0, px, px), radius, radius);

    p.scale(px / 24.0, px / 24.0);
    paintGlyph(p, QStringLiteral("crypto"), QColor(0xff, 0xff, 0xff));
    p.end();
    return pm;
}

QIcon appIcon()
{
    QIcon ic;
    for (int s : {16, 24, 32, 48, 64, 128, 256, 512})
        ic.addPixmap(appPixmap(s));
    return ic;
}

void apply(QApplication &app)
{
    app.setStyle(QStyleFactory::create(QStringLiteral("Fusion")));

    QFont font = app.font();
    font.setFamilies({QStringLiteral("PingFang SC"), QStringLiteral("Microsoft YaHei UI"),
                      QStringLiteral("Noto Sans CJK SC"), QStringLiteral("Source Han Sans SC"),
                      QStringLiteral("Segoe UI"), QStringLiteral("Ubuntu"), QStringLiteral("sans-serif")});
    font.setPointSizeF(10.5);
    app.setFont(font);

    QPalette pal = app.palette();
    pal.setColor(QPalette::Window, bg());
    pal.setColor(QPalette::WindowText, text());
    pal.setColor(QPalette::Base, base());
    pal.setColor(QPalette::AlternateBase, bg());
    pal.setColor(QPalette::Text, text());
    pal.setColor(QPalette::Button, panel());
    pal.setColor(QPalette::ButtonText, text());
    pal.setColor(QPalette::Highlight, accent());
    pal.setColor(QPalette::HighlightedText, QColor(0xff, 0xff, 0xff));
    pal.setColor(QPalette::ToolTipBase, panel());
    pal.setColor(QPalette::ToolTipText, text());
    pal.setColor(QPalette::PlaceholderText, QColor(0x8f, 0xa9, 0xcd));
    app.setPalette(pal);

    QFile qss(QStringLiteral(":/style/app.qss"));
    if (qss.open(QIODevice::ReadOnly))
        app.setStyleSheet(QString::fromUtf8(qss.readAll()));

    app.setWindowIcon(appIcon());
}

} // namespace Theme
