#pragma once

#include "core/Mlp.h"

#include <QWidget>

class LossChart;
class QCheckBox;
class QComboBox;
class QDoubleSpinBox;
class QLabel;
class QLineEdit;
class QProgressBar;
class QPushButton;
class QSpinBox;

class TrainPage : public QWidget
{
    Q_OBJECT
public:
    explicit TrainPage(QWidget *parent = nullptr);
    ~TrainPage() override;

private:
    void buildUi();
    void chooseDataset();
    void generateSample();
    void startTraining();
    void stopTraining();
    void onEpoch(int epoch, int total, double trainLoss, double trainAcc, double testLoss, double testAcc);
    void onFinished();
    void saveModel();
    void loadModel();
    void predict();
    void updateDatasetInfo();

    Dataset dataset_;
    ModelBundle bundle_;
    bool hasDataset_ = false;
    TrainWorker *worker_ = nullptr;

    QLabel *datasetInfo_ = nullptr;
    QLineEdit *hiddenEdit_ = nullptr;
    QComboBox *activationBox_ = nullptr;
    QComboBox *taskBox_ = nullptr;
    QCheckBox *normalizeBox_ = nullptr;
    QDoubleSpinBox *lrSpin_ = nullptr;
    QDoubleSpinBox *l2Spin_ = nullptr;
    QDoubleSpinBox *momentumSpin_ = nullptr;
    QSpinBox *batchSpin_ = nullptr;
    QSpinBox *epochSpin_ = nullptr;
    QDoubleSpinBox *splitSpin_ = nullptr;
    QSpinBox *seedSpin_ = nullptr;

    QPushButton *startBtn_ = nullptr;
    QPushButton *stopBtn_ = nullptr;
    QPushButton *saveBtn_ = nullptr;
    QPushButton *loadBtn_ = nullptr;
    QProgressBar *progress_ = nullptr;
    LossChart *chart_ = nullptr;
    QLabel *metricTrain_ = nullptr;
    QLabel *metricTest_ = nullptr;
    QLabel *metricAcc_ = nullptr;
    QLabel *modelInfo_ = nullptr;

    QLineEdit *predictInput_ = nullptr;
    QLabel *predictResult_ = nullptr;
};
