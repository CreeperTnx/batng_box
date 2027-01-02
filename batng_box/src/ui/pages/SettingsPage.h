#pragma once

#include <QWidget>

class QCheckBox;
class QDoubleSpinBox;
class QLabel;
class QLineEdit;
class QProgressBar;
class QPushButton;
class QSpinBox;
class Updater;

class SettingsPage : public QWidget
{
    Q_OBJECT
public:
    explicit SettingsPage(QWidget *parent = nullptr);

signals:
    void petSettingsChanged();

protected:
    void showEvent(QShowEvent *event) override;

private:
    QWidget *buildGeneral();
    QWidget *buildAi();
    QWidget *buildUpdate();
    QWidget *buildSecurity();
    QWidget *buildData();
    void saveAi();
    void chooseDictionary();
    void openDataDir();
    void checkForUpdate();
    void downloadUpdate();

    QCheckBox *petToggle_ = nullptr;
    QDoubleSpinBox *petScale_ = nullptr;

    QLineEdit *baseUrl_ = nullptr;
    QLineEdit *apiKey_ = nullptr;
    QLineEdit *modelName_ = nullptr;
    QDoubleSpinBox *temperature_ = nullptr;
    QLineEdit *systemPrompt_ = nullptr;
    QLabel *aiStatus_ = nullptr;

    QLineEdit *updateRepo_ = nullptr;
    QCheckBox *autoCheck_ = nullptr;
    QLabel *updateStatus_ = nullptr;
    QPushButton *updateButton_ = nullptr;
    QPushButton *downloadButton_ = nullptr;
    QProgressBar *updateProgress_ = nullptr;
    Updater *updater_ = nullptr;
    QString assetName_;
    QString assetUrl_;
    QString releasePage_;

    QSpinBox *iterations_ = nullptr;
    QLineEdit *dictPath_ = nullptr;
    QLabel *dataDirLabel_ = nullptr;
};
