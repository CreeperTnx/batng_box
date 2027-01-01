#pragma once

#include <QFrame>
#include <QLabel>
#include <QVector>
#include <QWidget>

class QPushButton;

namespace Widgets {

QFrame *card(QWidget *parent = nullptr);
QLabel *section(const QString &text, QWidget *parent = nullptr);
QLabel *hint(const QString &text, QWidget *parent = nullptr);
QLabel *pageTitle(const QString &text, QWidget *parent = nullptr);
QLabel *pageSubtitle(const QString &text, QWidget *parent = nullptr);
QFrame *divider(QWidget *parent = nullptr);
QPushButton *primaryButton(const QString &text, QWidget *parent = nullptr);

} // namespace Widgets

// 训练损失 / 准确率曲线
class LossChart : public QWidget
{
    Q_OBJECT
public:
    explicit LossChart(QWidget *parent = nullptr);

    void clear();
    void appendPoint(double trainLoss, double testLoss);
    void setMetrics(double trainAcc, double testAcc);

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    QVector<double> train_;
    QVector<double> test_;
    double trainAcc_ = 0.0;
    double testAcc_ = 0.0;
};
