#pragma once

#include <QWidget>

class QCheckBox;
class QDoubleSpinBox;
class QLabel;
class QLineEdit;
class QSpinBox;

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
    QWidget *buildSecurity();
    QWidget *buildData();
    void saveAi();
    void chooseDictionary();
    void openDataDir();

    QCheckBox *petToggle_ = nullptr;
    QDoubleSpinBox *petScale_ = nullptr;

    QLineEdit *baseUrl_ = nullptr;
    QLineEdit *apiKey_ = nullptr;
    QLineEdit *modelName_ = nullptr;
    QDoubleSpinBox *temperature_ = nullptr;
    QLineEdit *systemPrompt_ = nullptr;
    QLabel *aiStatus_ = nullptr;

    QSpinBox *iterations_ = nullptr;
    QLineEdit *dictPath_ = nullptr;
    QLabel *dataDirLabel_ = nullptr;
};
