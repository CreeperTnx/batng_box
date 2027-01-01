#include "ui/Widgets.h"

#include "ui/Theme.h"

#include <QPainter>
#include <QPainterPath>
#include <QPushButton>

#include <algorithm>
#include <cmath>

namespace Widgets {

QFrame *card(QWidget *parent)
{
    auto *frame = new QFrame(parent);
    frame->setObjectName(QStringLiteral("card"));
    frame->setFrameShape(QFrame::NoFrame);
    return frame;
}

QLabel *section(const QString &text, QWidget *parent)
{
    auto *label = new QLabel(text, parent);
    label->setObjectName(QStringLiteral("section"));
    return label;
}

QLabel *hint(const QString &text, QWidget *parent)
{
    auto *label = new QLabel(text, parent);
    label->setObjectName(QStringLiteral("hint"));
    label->setWordWrap(true);
    return label;
}

QLabel *pageTitle(const QString &text, QWidget *parent)
{
    auto *label = new QLabel(text, parent);
    label->setObjectName(QStringLiteral("pageTitle"));
    return label;
}

QLabel *pageSubtitle(const QString &text, QWidget *parent)
{
    auto *label = new QLabel(text, parent);
    label->setObjectName(QStringLiteral("pageSub"));
    label->setWordWrap(true);
    return label;
}

QFrame *divider(QWidget *parent)
{
    auto *line = new QFrame(parent);
    line->setObjectName(QStringLiteral("divider"));
    line->setFrameShape(QFrame::HLine);
    line->setFixedHeight(1);
    return line;
}

QPushButton *primaryButton(const QString &text, QWidget *parent)
{
    auto *btn = new QPushButton(text, parent);
    btn->setObjectName(QStringLiteral("primary"));
    btn->setCursor(Qt::PointingHandCursor);
    return btn;
}

} // namespace Widgets

LossChart::LossChart(QWidget *parent) : QWidget(parent)
{
    setMinimumHeight(180);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
}

void LossChart::clear()
{
    train_.clear();
    test_.clear();
    trainAcc_ = 0.0;
    testAcc_ = 0.0;
    update();
}

void LossChart::appendPoint(double trainLoss, double testLoss)
{
    train_.append(trainLoss);
    test_.append(testLoss);
    if (train_.size() > 4000) {
        train_.remove(0);
        test_.remove(0);
    }
    update();
}

void LossChart::setMetrics(double trainAcc, double testAcc)
{
    trainAcc_ = trainAcc;
    testAcc_ = testAcc;
    update();
}

void LossChart::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);

    const QRectF area = QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5);
    p.setPen(QPen(Theme::border(), 1));
    p.setBrush(QColor(0x0f, 0x16, 0x21));
    p.drawRoundedRect(area, 12, 12);

    const QRectF plot = area.adjusted(44, 26, -18, -28);

    p.setPen(QPen(QColor(0x1e, 0x29, 0x38), 1, Qt::DashLine));
    for (int i = 0; i <= 4; ++i) {
        const double y = plot.top() + plot.height() * i / 4.0;
        p.drawLine(QPointF(plot.left(), y), QPointF(plot.right(), y));
    }

    if (train_.size() < 2) {
        p.setPen(Theme::muted());
        p.drawText(plot, Qt::AlignCenter, QStringLiteral("训练开始后将显示损失曲线"));
        return;
    }

    double maxV = 0.0;
    for (double v : train_)
        maxV = std::max(maxV, v);
    for (double v : test_)
        maxV = std::max(maxV, v);
    if (maxV <= 1e-9)
        maxV = 1.0;

    auto makePath = [&](const QVector<double> &series) {
        QPainterPath path;
        for (int i = 0; i < series.size(); ++i) {
            const double x = plot.left() + plot.width() * i / double(series.size() - 1);
            const double y = plot.bottom() - plot.height() * std::min(1.0, series.at(i) / maxV);
            if (i == 0)
                path.moveTo(x, y);
            else
                path.lineTo(x, y);
        }
        return path;
    };

    p.setPen(QPen(Theme::accent(), 2));
    p.drawPath(makePath(train_));
    p.setPen(QPen(Theme::violet(), 2, Qt::DashLine));
    p.drawPath(makePath(test_));

    // 坐标标注
    p.setPen(Theme::muted());
    QFont small = font();
    small.setPointSizeF(8.5);
    p.setFont(small);
    p.drawText(QRectF(plot.left() - 40, plot.top() - 8, 40, 14), Qt::AlignRight,
               QString::number(maxV, 'g', 3));
    p.drawText(QRectF(plot.left() - 40, plot.bottom() - 6, 40, 14), Qt::AlignRight,
               QStringLiteral("0"));
    p.drawText(QRectF(plot.left(), plot.bottom() + 8, 160, 14), Qt::AlignLeft,
               QStringLiteral("轮次 1 → %1").arg(train_.size()));
    p.drawText(QRectF(plot.right() - 180, plot.bottom() + 8, 180, 14), Qt::AlignRight,
               QStringLiteral("测试准确率 %1%").arg(testAcc_ * 100.0, 0, 'f', 1));

    // 图例
    p.setPen(QPen(Theme::accent(), 2));
    p.drawLine(QPointF(plot.left(), area.top() + 14), QPointF(plot.left() + 16, area.top() + 14));
    p.setPen(Theme::muted());
    p.drawText(QRectF(plot.left() + 22, area.top() + 6, 60, 16), Qt::AlignLeft, QStringLiteral("训练损失"));

    p.setPen(QPen(Theme::violet(), 2, Qt::DashLine));
    p.drawLine(QPointF(plot.left() + 92, area.top() + 14), QPointF(plot.left() + 108, area.top() + 14));
    p.setPen(Theme::muted());
    p.drawText(QRectF(plot.left() + 114, area.top() + 6, 60, 16), Qt::AlignLeft, QStringLiteral("验证损失"));
}
