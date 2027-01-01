#include "ui/pages/TrainPage.h"

#include "core/Settings.h"
#include "ui/Theme.h"
#include "ui/Widgets.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QProgressBar>
#include <QPushButton>
#include <QRegularExpression>
#include <QScrollArea>
#include <QSpinBox>
#include <QVBoxLayout>

TrainPage::TrainPage(QWidget *parent) : QWidget(parent)
{
    buildUi();
}

TrainPage::~TrainPage()
{
    if (worker_ && worker_->isRunning()) {
        worker_->cancel();
        worker_->wait(3000);
    }
}

void TrainPage::buildUi()
{
    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(30, 24, 30, 18);
    root->setSpacing(14);

    root->addWidget(Widgets::pageTitle(QStringLiteral("模型训练")));
    root->addWidget(Widgets::pageSubtitle(
        QStringLiteral("在本机训练一个小型神经网络（MLP）：导入 CSV、自定义结构与超参数，训练完可保存并直接推理。")));

    auto *columns = new QHBoxLayout();
    columns->setSpacing(14);

    auto *configScroll = new QScrollArea(this);
    configScroll->setWidgetResizable(true);
    configScroll->setFrameShape(QFrame::NoFrame);
    configScroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    configScroll->setFixedWidth(420);

    // -------------------------------------------------------------- 左：配置
    auto *configCard = Widgets::card(this);
    configCard->setMinimumWidth(340);
    auto *cfg = new QVBoxLayout(configCard);
    cfg->setContentsMargins(16, 14, 16, 14);
    cfg->setSpacing(9);

    cfg->addWidget(Widgets::section(QStringLiteral("数据集（CSV，最后一列为目标）"), configCard));
    auto *dataRow = new QHBoxLayout();
    auto *chooseBtn = new QPushButton(QStringLiteral("导入 CSV"), configCard);
    connect(chooseBtn, &QPushButton::clicked, this, &TrainPage::chooseDataset);
    auto *sampleBtn = new QPushButton(QStringLiteral("生成示例"), configCard);
    connect(sampleBtn, &QPushButton::clicked, this, &TrainPage::generateSample);
    dataRow->addWidget(chooseBtn);
    dataRow->addWidget(sampleBtn);
    dataRow->addStretch(1);
    cfg->addLayout(dataRow);
    datasetInfo_ = Widgets::hint(QStringLiteral("尚未导入数据"), configCard);
    cfg->addWidget(datasetInfo_);

    cfg->addWidget(Widgets::divider(configCard));

    cfg->addWidget(Widgets::section(QStringLiteral("模型结构"), configCard));
    auto *grid = new QGridLayout();
    grid->setHorizontalSpacing(10);
    grid->setVerticalSpacing(8);

    int row = 0;
    grid->addWidget(new QLabel(QStringLiteral("隐藏层"), configCard), row, 0);
    hiddenEdit_ = new QLineEdit(QStringLiteral("32,16"), configCard);
    hiddenEdit_->setToolTip(QStringLiteral("用逗号分隔，例如 64,32 表示两个隐藏层"));
    grid->addWidget(hiddenEdit_, row++, 1);

    grid->addWidget(new QLabel(QStringLiteral("激活函数"), configCard), row, 0);
    activationBox_ = new QComboBox(configCard);
    activationBox_->addItems({QStringLiteral("relu"), QStringLiteral("tanh"), QStringLiteral("sigmoid")});
    grid->addWidget(activationBox_, row++, 1);

    grid->addWidget(new QLabel(QStringLiteral("任务类型"), configCard), row, 0);
    taskBox_ = new QComboBox(configCard);
    taskBox_->addItem(QStringLiteral("分类"), true);
    taskBox_->addItem(QStringLiteral("回归"), false);
    grid->addWidget(taskBox_, row++, 1);

    grid->addWidget(new QLabel(QStringLiteral("学习率"), configCard), row, 0);
    lrSpin_ = new QDoubleSpinBox(configCard);
    lrSpin_->setDecimals(5);
    lrSpin_->setRange(0.00001, 5.0);
    lrSpin_->setSingleStep(0.01);
    lrSpin_->setValue(0.05);
    grid->addWidget(lrSpin_, row++, 1);

    grid->addWidget(new QLabel(QStringLiteral("L2 正则"), configCard), row, 0);
    l2Spin_ = new QDoubleSpinBox(configCard);
    l2Spin_->setDecimals(6);
    l2Spin_->setRange(0.0, 1.0);
    l2Spin_->setSingleStep(0.0001);
    l2Spin_->setValue(0.0001);
    grid->addWidget(l2Spin_, row++, 1);

    grid->addWidget(new QLabel(QStringLiteral("动量"), configCard), row, 0);
    momentumSpin_ = new QDoubleSpinBox(configCard);
    momentumSpin_->setDecimals(2);
    momentumSpin_->setRange(0.0, 0.99);
    momentumSpin_->setSingleStep(0.05);
    momentumSpin_->setValue(0.9);
    grid->addWidget(momentumSpin_, row++, 1);

    grid->addWidget(new QLabel(QStringLiteral("批大小"), configCard), row, 0);
    batchSpin_ = new QSpinBox(configCard);
    batchSpin_->setRange(1, 4096);
    batchSpin_->setValue(16);
    grid->addWidget(batchSpin_, row++, 1);

    grid->addWidget(new QLabel(QStringLiteral("训练轮次"), configCard), row, 0);
    epochSpin_ = new QSpinBox(configCard);
    epochSpin_->setRange(1, 5000);
    epochSpin_->setValue(150);
    grid->addWidget(epochSpin_, row++, 1);

    grid->addWidget(new QLabel(QStringLiteral("测试集比例"), configCard), row, 0);
    splitSpin_ = new QDoubleSpinBox(configCard);
    splitSpin_->setDecimals(2);
    splitSpin_->setRange(0.05, 0.5);
    splitSpin_->setSingleStep(0.05);
    splitSpin_->setValue(0.2);
    grid->addWidget(splitSpin_, row++, 1);

    grid->addWidget(new QLabel(QStringLiteral("随机种子"), configCard), row, 0);
    seedSpin_ = new QSpinBox(configCard);
    seedSpin_->setRange(0, 999999);
    seedSpin_->setValue(42);
    grid->addWidget(seedSpin_, row++, 1);

    cfg->addLayout(grid);

    normalizeBox_ = new QCheckBox(QStringLiteral("特征标准化（推荐）"), configCard);
    normalizeBox_->setChecked(true);
    cfg->addWidget(normalizeBox_);
    cfg->addStretch(1);

    configScroll->setWidget(configCard);

    auto *leftCol = new QWidget(this);
    auto *leftLay = new QVBoxLayout(leftCol);
    leftLay->setContentsMargins(0, 0, 0, 0);
    leftLay->setSpacing(12);
    leftLay->addWidget(configScroll, 1);

    auto *actionCard = Widgets::card(this);
    auto *actionLay = new QVBoxLayout(actionCard);
    actionLay->setContentsMargins(16, 12, 16, 12);
    actionLay->setSpacing(9);

    auto *startRow = new QHBoxLayout();
    startBtn_ = Widgets::primaryButton(QStringLiteral("开始训练"), actionCard);
    startBtn_->setMinimumHeight(34);
    connect(startBtn_, &QPushButton::clicked, this, &TrainPage::startTraining);
    stopBtn_ = new QPushButton(QStringLiteral("停止"), actionCard);
    stopBtn_->setEnabled(false);
    connect(stopBtn_, &QPushButton::clicked, this, &TrainPage::stopTraining);
    startRow->addWidget(startBtn_, 1);
    startRow->addWidget(stopBtn_);
    actionLay->addLayout(startRow);

    progress_ = new QProgressBar(actionCard);
    progress_->setRange(0, 100);
    progress_->setValue(0);
    actionLay->addWidget(progress_);

    leftLay->addWidget(actionCard);
    columns->addWidget(leftCol);

    // -------------------------------------------------------------- 右：训练与推理
    auto *rightCard = Widgets::card(this);
    auto *right = new QVBoxLayout(rightCard);
    right->setContentsMargins(16, 14, 16, 14);
    right->setSpacing(10);

    auto *metrics = new QHBoxLayout();
    metricTrain_ = Widgets::hint(QStringLiteral("训练损失 —"), rightCard);
    metricTest_ = Widgets::hint(QStringLiteral("验证损失 —"), rightCard);
    metricAcc_ = Widgets::hint(QStringLiteral("验证准确率 —"), rightCard);
    metrics->addWidget(metricTrain_);
    metrics->addSpacing(16);
    metrics->addWidget(metricTest_);
    metrics->addSpacing(16);
    metrics->addWidget(metricAcc_);
    metrics->addStretch(1);
    right->addLayout(metrics);

    chart_ = new LossChart(rightCard);
    right->addWidget(chart_, 1);

    auto *modelRow = new QHBoxLayout();
    saveBtn_ = new QPushButton(QStringLiteral("保存模型"), rightCard);
    saveBtn_->setEnabled(false);
    connect(saveBtn_, &QPushButton::clicked, this, &TrainPage::saveModel);
    loadBtn_ = new QPushButton(QStringLiteral("加载模型"), rightCard);
    connect(loadBtn_, &QPushButton::clicked, this, &TrainPage::loadModel);
    modelInfo_ = Widgets::hint(QStringLiteral("尚未训练或加载模型"), rightCard);
    modelRow->addWidget(saveBtn_);
    modelRow->addWidget(loadBtn_);
    modelRow->addSpacing(10);
    modelRow->addWidget(modelInfo_, 1);
    right->addLayout(modelRow);

    right->addWidget(Widgets::divider(rightCard));

    auto *predictRow = new QHBoxLayout();
    predictInput_ = new QLineEdit(rightCard);
    predictInput_->setPlaceholderText(QStringLiteral("输入一行特征值（逗号分隔）进行预测"));
    connect(predictInput_, &QLineEdit::returnPressed, this, &TrainPage::predict);
    auto *predictBtn = Widgets::primaryButton(QStringLiteral("预测"), rightCard);
    connect(predictBtn, &QPushButton::clicked, this, &TrainPage::predict);
    predictRow->addWidget(predictInput_, 1);
    predictRow->addWidget(predictBtn);
    right->addLayout(predictRow);

    predictResult_ = Widgets::hint(QStringLiteral("预测结果会显示在这里"), rightCard);
    right->addWidget(predictResult_);

    columns->addWidget(rightCard, 1);
    root->addLayout(columns, 1);
}

void TrainPage::updateDatasetInfo()
{
    if (!hasDataset_) {
        datasetInfo_->setText(QStringLiteral("尚未导入数据"));
        return;
    }
    datasetInfo_->setText(QStringLiteral("样本 %1 · 特征 %2 · 类别 %3")
                              .arg(dataset_.rows())
                              .arg(dataset_.features())
                              .arg(dataset_.classNames.isEmpty() ? QStringLiteral("回归")
                                                                 : QString::number(dataset_.classNames.size())));
}

void TrainPage::chooseDataset()
{
    const QString path = QFileDialog::getOpenFileName(this, QStringLiteral("选择 CSV 数据集"), QString(),
                                                      QStringLiteral("CSV 文件 (*.csv *.txt);;所有文件 (*)"));
    if (path.isEmpty())
        return;

    const bool classification = taskBox_->currentData().toBool();
    Dataset ds;
    QString error;
    if (!DatasetIO::loadCsv(path, classification, &ds, &error)) {
        QMessageBox::warning(this, QStringLiteral("导入失败"), error);
        return;
    }
    dataset_ = ds;
    hasDataset_ = true;
    updateDatasetInfo();
    predictInput_->setPlaceholderText(QStringLiteral("输入 %1 个用逗号分隔的特征值").arg(ds.features()));
    modelInfo_->setText(QStringLiteral("数据集：%1").arg(QFileInfo(path).fileName()));
}

void TrainPage::generateSample()
{
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("保存示例数据"),
                                                      QStringLiteral("batng_sample.csv"),
                                                      QStringLiteral("CSV 文件 (*.csv)"));
    if (path.isEmpty())
        return;
    QString error;
    if (!DatasetIO::saveSampleCsv(path, true, &error)) {
        QMessageBox::warning(this, QStringLiteral("生成失败"), error);
        return;
    }

    Dataset ds;
    if (!DatasetIO::loadCsv(path, true, &ds, &error)) {
        QMessageBox::warning(this, QStringLiteral("读取示例失败"), error);
        return;
    }
    dataset_ = ds;
    hasDataset_ = true;
    taskBox_->setCurrentIndex(0);
    updateDatasetInfo();
    predictInput_->setPlaceholderText(QStringLiteral("输入 %1 个用逗号分隔的特征值").arg(ds.features()));
    modelInfo_->setText(QStringLiteral("示例数据：%1（二分类，4 个特征）").arg(QFileInfo(path).fileName()));
}

void TrainPage::startTraining()
{
    if (!hasDataset_) {
        QMessageBox::information(this, QStringLiteral("缺少数据"),
                                 QStringLiteral("请先导入 CSV 数据集，或点击「生成示例」快速体验。"));
        return;
    }
    if (worker_ && worker_->isRunning())
        return;

    MlpConfig cfg;
    const QStringList parts = hiddenEdit_->text().split(QRegularExpression(QStringLiteral("[,，\\s]+")),
                                                        Qt::SkipEmptyParts);
    cfg.hidden.clear();
    for (const QString &p : parts) {
        bool ok = false;
        const int v = p.toInt(&ok);
        if (ok && v > 0)
            cfg.hidden.append(qMin(v, 512));
    }
    if (cfg.hidden.isEmpty())
        cfg.hidden = {32, 16};

    cfg.activation = activationBox_->currentText();
    cfg.classification = taskBox_->currentData().toBool();
    cfg.learningRate = lrSpin_->value();
    cfg.l2 = l2Spin_->value();
    cfg.momentum = momentumSpin_->value();
    cfg.batchSize = batchSpin_->value();
    cfg.epochs = epochSpin_->value();
    cfg.testSplit = splitSpin_->value();
    cfg.seed = static_cast<quint32>(seedSpin_->value());
    cfg.normalize = normalizeBox_->isChecked();

    // 任务类型变化后需要按新类型重新编码数据（分类 ↔ 回归）
    Dataset ds = dataset_;
    if (cfg.classification != !dataset_.classNames.isEmpty()) {
        QMessageBox::information(this, QStringLiteral("任务类型不匹配"),
                                 QStringLiteral("当前数据集是按「%1」模式加载的，请重新导入数据后再切换。")
                                     .arg(cfg.classification ? QStringLiteral("回归") : QStringLiteral("分类")));
        return;
    }
    ds = dataset_;

    bundle_ = ModelBundle();
    bundle_.config = cfg;

    chart_->clear();
    progress_->setRange(0, cfg.epochs);
    progress_->setValue(0);
    startBtn_->setEnabled(false);
    stopBtn_->setEnabled(true);
    saveBtn_->setEnabled(false);
    metricAcc_->setText(QStringLiteral("验证准确率 —"));

    worker_ = new TrainWorker(ds, &bundle_, this);
    connect(worker_, &TrainWorker::epochFinished, this, &TrainPage::onEpoch);
    connect(worker_, &TrainWorker::trainingDone, this, &TrainPage::onFinished);
    connect(worker_, &TrainWorker::trainingFailed, this, [this](const QString &message) {
        startBtn_->setEnabled(true);
        stopBtn_->setEnabled(false);
        progress_->setValue(0);
        modelInfo_->setText(QStringLiteral("训练未完成：%1").arg(message));
    });
    connect(worker_, &QThread::finished, worker_, &QObject::deleteLater);
    connect(worker_, &QThread::finished, this, [this]() { worker_ = nullptr; });
    worker_->start();
}

void TrainPage::stopTraining()
{
    if (worker_ && worker_->isRunning()) {
        worker_->cancel();
        stopBtn_->setEnabled(false);
        modelInfo_->setText(QStringLiteral("正在停止训练…"));
    }
}

void TrainPage::onEpoch(int epoch, int total, double trainLoss, double trainAcc, double testLoss,
                        double testAcc)
{
    chart_->appendPoint(trainLoss, testLoss);
    chart_->setMetrics(trainAcc, testAcc);
    progress_->setValue(epoch);
    metricTrain_->setText(QStringLiteral("训练损失 %1").arg(trainLoss, 0, 'f', 4));
    metricTest_->setText(QStringLiteral("验证损失 %1").arg(testLoss, 0, 'f', 4));
    metricAcc_->setText(QStringLiteral("验证准确率 %1%").arg(testAcc * 100.0, 0, 'f', 1));
}

void TrainPage::onFinished()
{
    startBtn_->setEnabled(true);
    stopBtn_->setEnabled(false);
    saveBtn_->setEnabled(true);
    modelInfo_->setText(QStringLiteral("训练完成 · 隐藏层 [%1] · 激活 %2")
                            .arg([this]() {
                                QStringList list;
                                for (int h : bundle_.config.hidden)
                                    list << QString::number(h);
                                return list.join(QLatin1Char(','));
                            }(),
                                 bundle_.config.activation));
}

void TrainPage::saveModel()
{
    if (!bundle_.net.isValid()) {
        QMessageBox::information(this, QStringLiteral("没有模型"), QStringLiteral("请先训练或加载一个模型。"));
        return;
    }
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("保存模型"),
                                                      QStringLiteral("batng_model.json"),
                                                      QStringLiteral("模型文件 (*.json)"));
    if (path.isEmpty())
        return;

    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        QMessageBox::warning(this, QStringLiteral("保存失败"), file.errorString());
        return;
    }
    file.write(QJsonDocument(bundle_.toJson()).toJson(QJsonDocument::Indented));
    Settings::setLastModelPath(path);
    modelInfo_->setText(QStringLiteral("模型已保存：%1").arg(QFileInfo(path).fileName()));
}

void TrainPage::loadModel()
{
    const QString path = QFileDialog::getOpenFileName(this, QStringLiteral("加载模型"),
                                                      Settings::lastModelPath(),
                                                      QStringLiteral("模型文件 (*.json)"));
    if (path.isEmpty())
        return;

    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        QMessageBox::warning(this, QStringLiteral("加载失败"), file.errorString());
        return;
    }
    const QJsonDocument doc = QJsonDocument::fromJson(file.readAll());
    if (!doc.isObject()) {
        QMessageBox::warning(this, QStringLiteral("加载失败"), QStringLiteral("模型文件不是有效的 JSON 对象。"));
        return;
    }
    ModelBundle loaded;
    QString error;
    if (!loaded.fromJson(doc.object(), &error)) {
        QMessageBox::warning(this, QStringLiteral("加载失败"), error);
        return;
    }
    bundle_ = loaded;
    saveBtn_->setEnabled(true);
    modelInfo_->setText(QStringLiteral("已加载模型：%1").arg(QFileInfo(path).fileName()));

    if (!bundle_.featureNames.isEmpty()) {
        predictInput_->setPlaceholderText(
            QStringLiteral("特征顺序：%1").arg(bundle_.featureNames.join(QStringLiteral(", "))));
    }
    QMessageBox::information(this, QStringLiteral("加载成功"),
                             QStringLiteral("模型已载入，可直接在上方输入特征进行预测。"));
}

void TrainPage::predict()
{
    if (!bundle_.net.isValid()) {
        QMessageBox::information(this, QStringLiteral("没有模型"), QStringLiteral("请先训练或加载一个模型。"));
        return;
    }
    const QStringList parts = predictInput_->text().split(QRegularExpression(QStringLiteral("[,，\\s]+")),
                                                          Qt::SkipEmptyParts);
    QVector<double> input;
    for (const QString &p : parts) {
        bool ok = false;
        const double v = p.toDouble(&ok);
        if (!ok) {
            predictResult_->setText(QStringLiteral("无法解析数值：%1").arg(p));
            return;
        }
        input.append(v);
    }
    if (input.isEmpty()) {
        predictResult_->setText(QStringLiteral("请输入至少一个特征值。"));
        return;
    }
    if (input.size() != bundle_.net.sizes().value(0)) {
        predictResult_->setText(QStringLiteral("特征数量不匹配：模型需要 %1 个，实际给了 %2 个。")
                                    .arg(bundle_.net.sizes().value(0))
                                    .arg(input.size()));
        return;
    }

    QString label;
    double confidence = 0.0;
    bundle_.predict(input, &label, &confidence);
    if (bundle_.net.classification())
        predictResult_->setText(QStringLiteral("预测类别：%1（置信度 %2%）")
                                    .arg(label)
                                    .arg(confidence * 100.0, 0, 'f', 1));
    else
        predictResult_->setText(QStringLiteral("预测值：%1").arg(label));
}
