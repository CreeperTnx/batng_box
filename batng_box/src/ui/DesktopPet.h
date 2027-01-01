#pragma once

#include <QPoint>
#include <QWidget>

class QTimer;

// 桌面宠物：无边框透明置顶窗口，可拖动、右键菜单、双击打开工具箱。
class DesktopPet : public QWidget
{
    Q_OBJECT
public:
    explicit DesktopPet(QWidget *parent = nullptr);

    void applyScale(double scale);

signals:
    void openToolboxRequested();
    void hideRequested();
    void quitRequested();

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void mouseDoubleClickEvent(QMouseEvent *event) override;
    void contextMenuEvent(QContextMenuEvent *event) override;

private:
    void tick();
    void placeAtDefaultPosition();

    QTimer *timer_ = nullptr;
    int frame_ = 0;
    int blinkFrames_ = 0;
    int blinkCooldown_ = 90;
    bool dragging_ = false;
    QPoint dragOffset_;
    double scale_ = 1.0;
};
