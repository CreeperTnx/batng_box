#pragma once

#include <QJsonObject>
#include <QStringList>
#include <QThread>
#include <QVector>

#include <atomic>

// 可自定义的离线多层感知机（MLP）。纯 C++ 实现，无任何外部依赖：
// 隐藏层结构、激活函数、学习率、L2、动量、批大小、轮次、测试集比例全部可配。
struct MlpConfig
{
    QVector<int> hidden = {32, 16};
    QString activation = QStringLiteral("relu");
    bool classification = true;
    double learningRate = 0.05;
    double l2 = 0.0001;
    double momentum = 0.9;
    int epochs = 120;
    int batchSize = 16;
    double testSplit = 0.2;
    quint32 seed = 42;
    bool normalize = true;
};

struct Dataset
{
    QVector<QVector<double>> X;
    QVector<QVector<double>> Y; // one-hot（分类）或单值（回归）
    QStringList featureNames;
    QStringList classNames;

    int rows() const { return X.size(); }
    int features() const { return X.isEmpty() ? 0 : X.first().size(); }
};

class Mlp
{
public:
    void reset(const QVector<int> &sizes, const QString &activation, bool classification, quint32 seed);

    QVector<double> forward(const QVector<double> &input) const;

    void zeroGrad();
    double accumulate(const QVector<double> &input, const QVector<double> &target);
    void applyBatch(double lr, double l2, double momentum, int batchCount);

    QJsonObject toJson() const;
    bool fromJson(const QJsonObject &obj, QString *error = nullptr);

    QVector<int> sizes() const { return sizes_; }
    QString activation() const { return activation_; }
    bool classification() const { return classification_; }
    bool isValid() const { return sizes_.size() >= 2; }

private:
    double activate(double z) const;
    double activateDerivative(double z, double a) const;

    QVector<int> sizes_;
    QString activation_ = QStringLiteral("relu");
    bool classification_ = true;
    QVector<QVector<QVector<double>>> w_;
    QVector<QVector<double>> b_;
    QVector<QVector<QVector<double>>> gw_;
    QVector<QVector<double>> gb_;
    QVector<QVector<QVector<double>>> vw_;
    QVector<QVector<double>> vb_;
};

struct ModelBundle
{
    MlpConfig config;
    Mlp net;
    QVector<double> means;
    QVector<double> stds;
    QStringList classes;
    QStringList featureNames;

    QVector<double> predict(const QVector<double> &rawInput, QString *label = nullptr, double *confidence = nullptr) const;
    QJsonObject toJson() const;
    bool fromJson(const QJsonObject &obj, QString *error = nullptr);
};

namespace DatasetIO {
bool loadCsv(const QString &path, bool classification, Dataset *out, QString *error = nullptr);
bool saveSampleCsv(const QString &path, bool classification, QString *error = nullptr);
} // namespace DatasetIO

// 在后台线程训练，通过信号回报每轮进度。
class TrainWorker : public QThread
{
    Q_OBJECT
public:
    TrainWorker(Dataset data, ModelBundle *result, QObject *parent = nullptr);

    void cancel() { canceled_ = true; }

    double finalTrainLoss = 0.0;
    double finalTestLoss = 0.0;
    double finalTestAcc = 0.0;
    QString error;

signals:
    void epochFinished(int epoch, int total, double trainLoss, double trainAcc,
                       double testLoss, double testAcc);
    void trainingFailed(const QString &message);
    void trainingDone();

protected:
    void run() override;

private:
    Dataset data_;
    ModelBundle *result_ = nullptr;
    std::atomic<bool> canceled_{false};
};
