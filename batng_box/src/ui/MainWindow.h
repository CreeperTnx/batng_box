#pragma once

#include <QMainWindow>
#include <QVector>

class DesktopPet;
class QAction;
class QLabel;
class QPushButton;
class QStackedWidget;
class QSystemTrayIcon;

class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

    void applyPetSettings();
    bool petVisible() const;

private:
    void buildUi();
    void setupTray();
    QPushButton *addNav(const QString &text, const QString &iconKind);
    void switchPage(int index);
    void setPetEnabled(bool on);
    void showPet();
    void hidePet();
    void showWindow();

    QStackedWidget *stack_ = nullptr;
    QVector<QPushButton *> navs_;
    QPushButton *petNav_ = nullptr;
    DesktopPet *pet_ = nullptr;
    QSystemTrayIcon *tray_ = nullptr;
    QAction *petAction_ = nullptr;
    QString releasePage_;
};
