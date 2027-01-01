#include "core/Mlp.h"

#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QRandomGenerator>
#include <QSet>
#include <QStringConverter>
#include <QTextStream>

#include <algorithm>
#include <cmath>
#include <random>

namespace {

double dot(const QVector<double> &a, const QVector<double> &b)
{
    double s = 0.0;
    const int n = qMin(a.size(), b.size());
    for (int i = 0; i < n; ++i)
        s += a[i] * b[i];
    return s;
}

void softmaxInPlace(QVector<double> &v)
{
    if (v.isEmpty())
        return;
    const double mx = *std::max_element(v.begin(), v.end());
    double sum = 0.0;
    for (double &x : v) {
        x = std::exp(x - mx);
        sum += x;
    }
    if (sum <= 0.0)
        sum = 1.0;
    for (double &x : v)
        x /= sum;
}

QStringList splitLine(const QString &line, QChar sep)
{
    QStringList parts;
    QString cur;
    bool inQuotes = false;
    for (int i = 0; i < line.size(); ++i) {
        const QChar c = line.at(i);
        if (c == QLatin1Char('"')) {
            inQuotes = !inQuotes;
            continue;
        }
        if (c == sep && !inQuotes) {
            parts << cur.trimmed();
            cur.clear();
            continue;
        }
        cur.append(c);
    }
    parts << cur.trimmed();
    return parts;
}

bool toDouble(const QString &s, double *out)
{
    bool ok = false;
    const double v = s.toDouble(&ok);
    if (ok)
        *out = v;
    return ok;
}

QString normalizedLabel(double v)
{
    if (std::abs(v - std::round(v)) < 1e-9)
        return QString::number(static_cast<qint64>(std::llround(v)));
    return QString::number(v, 'g', 8);
}

void evaluate(const Mlp &net, const QVector<QVector<double>> &x, const QVector<QVector<double>> &y,
              bool classification, double *loss, double *acc)
{
    double totalLoss = 0.0;
    int correct = 0;
    for (int r = 0; r < x.size(); ++r) {
        const QVector<double> out = net.forward(x.at(r));
        if (classification) {
            int best = 0;
            for (int k = 1; k < out.size(); ++k) {
                if (out[k] > out[best])
                    best = k;
            }
            int truth = 0;
            for (int k = 1; k < y.at(r).size(); ++k) {
                if (y.at(r)[k] > y.at(r)[truth])
                    truth = k;
            }
            if (best == truth)
                ++correct;
            totalLoss -= std::log(qMax(1e-12, out.value(best)));
        } else {
            const double diff = out.value(0) - y.at(r).value(0);
            totalLoss += 0.5 * diff * diff;
        }
    }
    if (loss)
        *loss = x.isEmpty() ? 0.0 : totalLoss / x.size();
    if (acc)
        *acc = x.isEmpty() || !classification ? 0.0 : double(correct) / x.size();
}

} // namespace

// ------------------------------------------------------------------------ Mlp

void Mlp::reset(const QVector<int> &sizes, const QString &activation, bool classification, quint32 seed)
{
    sizes_ = sizes;
    activation_ = activation;
    classification_ = classification;

    w_.clear();
    b_.clear();
    gw_.clear();
    gb_.clear();
    vw_.clear();
    vb_.clear();

    std::mt19937 rng(seed);
    for (int l = 1; l < sizes.size(); ++l) {
        const int in = qMax(1, sizes.at(l - 1));
        const int out = qMax(1, sizes.at(l));
        const double scale = (activation == QLatin1String("relu")) ? std::sqrt(2.0 / in) : std::sqrt(1.0 / in);
        std::normal_distribution<double> dist(0.0, scale);

        QVector<QVector<double>> w(out, QVector<double>(in, 0.0));
        QVector<QVector<double>> grad(out, QVector<double>(in, 0.0));
        for (int o = 0; o < out; ++o) {
            for (int i = 0; i < in; ++i)
                w[o][i] = dist(rng);
        }

        w_.append(w);
        b_.append(QVector<double>(out, 0.0));
        gw_.append(grad);
        gb_.append(QVector<double>(out, 0.0));
        vw_.append(QVector<QVector<double>>(out, QVector<double>(in, 0.0)));
        vb_.append(QVector<double>(out, 0.0));
    }
}

double Mlp::activate(double z) const
{
    if (activation_ == QLatin1String("tanh"))
        return std::tanh(z);
    if (activation_ == QLatin1String("sigmoid"))
        return 1.0 / (1.0 + std::exp(-z));
    return z > 0.0 ? z : 0.0; // relu
}

double Mlp::activateDerivative(double z, double a) const
{
    if (activation_ == QLatin1String("tanh"))
        return 1.0 - a * a;
    if (activation_ == QLatin1String("sigmoid"))
        return a * (1.0 - a);
    return z > 0.0 ? 1.0 : 0.0;
}

QVector<double> Mlp::forward(const QVector<double> &input) const
{
    QVector<double> a = input;
    const int layers = w_.size();
    for (int l = 0; l < layers; ++l) {
        const int outSize = w_.at(l).size();
        QVector<double> z(outSize, 0.0);
        for (int o = 0; o < outSize; ++o)
            z[o] = dot(w_.at(l).at(o), a) + b_.at(l).at(o);

        if (l == layers - 1) {
            if (classification_)
                softmaxInPlace(z);
            a = z;
        } else {
            QVector<double> next(outSize, 0.0);
            for (int o = 0; o < outSize; ++o)
                next[o] = activate(z[o]);
            a = next;
        }
    }
    return a;
}

void Mlp::zeroGrad()
{
    for (int l = 0; l < gw_.size(); ++l) {
        for (int o = 0; o < gw_[l].size(); ++o)
            gw_[l][o].fill(0.0);
        gb_[l].fill(0.0);
    }
}

double Mlp::accumulate(const QVector<double> &input, const QVector<double> &target)
{
    const int layers = w_.size();
    QVector<QVector<double>> acts;
    QVector<QVector<double>> zs;
    acts.reserve(layers + 1);
    zs.reserve(layers);

    acts.append(input);
    QVector<double> a = input;
    for (int l = 0; l < layers; ++l) {
        const int outSize = w_.at(l).size();
        QVector<double> z(outSize, 0.0);
        for (int o = 0; o < outSize; ++o)
            z[o] = dot(w_.at(l).at(o), a) + b_.at(l).at(o);
        zs.append(z);

        if (l == layers - 1) {
            if (classification_)
                softmaxInPlace(z);
            a = z;
        } else {
            QVector<double> next(outSize, 0.0);
            for (int o = 0; o < outSize; ++o)
                next[o] = activate(z[o]);
            a = next;
        }
        acts.append(a);
    }

    const QVector<double> &out = acts.last();
    double loss = 0.0;
    if (classification_) {
        for (int k = 0; k < qMin(target.size(), out.size()); ++k)
            loss -= target[k] * std::log(qMax(1e-12, out[k]));
    } else {
        const double diff = out.value(0) - target.value(0);
        loss = 0.5 * diff * diff;
    }

    QVector<QVector<double>> delta(layers);
    QVector<double> outDelta(out.size(), 0.0);
    for (int k = 0; k < out.size(); ++k) {
        const double t = target.value(k);
        outDelta[k] = classification_ ? (out[k] - t) : (out[k] - t);
    }
    delta[layers - 1] = outDelta;

    for (int l = layers - 2; l >= 0; --l) {
        const int size = w_.at(l).size();
        QVector<double> d(size, 0.0);
        for (int j = 0; j < size; ++j) {
            double s = 0.0;
            for (int o = 0; o < w_.at(l + 1).size(); ++o)
                s += w_.at(l + 1).at(o).at(j) * delta.at(l + 1).at(o);
            d[j] = s * activateDerivative(zs.at(l).at(j), acts.at(l + 1).at(j));
        }
        delta[l] = d;
    }

    for (int l = 0; l < layers; ++l) {
        for (int o = 0; o < w_.at(l).size(); ++o) {
            const double dv = delta.at(l).at(o);
            gb_[l][o] += dv;
            for (int i = 0; i < w_.at(l).at(o).size(); ++i)
                gw_[l][o][i] += dv * acts.at(l).at(i);
        }
    }
    return loss;
}

void Mlp::applyBatch(double lr, double l2, double momentum, int batchCount)
{
    const double inv = batchCount > 0 ? 1.0 / batchCount : 1.0;
    for (int l = 0; l < w_.size(); ++l) {
        for (int o = 0; o < w_.at(l).size(); ++o) {
            for (int i = 0; i < w_.at(l).at(o).size(); ++i) {
                const double g = gw_[l][o][i] * inv + l2 * w_[l][o][i];
                vw_[l][o][i] = momentum * vw_[l][o][i] - lr * g;
                w_[l][o][i] += vw_[l][o][i];
            }
            const double gb = gb_[l][o] * inv;
            vb_[l][o] = momentum * vb_[l][o] - lr * gb;
            b_[l][o] += vb_[l][o];
        }
    }
}

QJsonObject Mlp::toJson() const
{
    QJsonObject root;
    QJsonArray sizes;
    for (int s : sizes_)
        sizes.append(s);
    root.insert(QStringLiteral("sizes"), sizes);
    root.insert(QStringLiteral("activation"), activation_);
    root.insert(QStringLiteral("classification"), classification_);

    QJsonArray layers;
    for (int l = 0; l < w_.size(); ++l) {
        QJsonArray weights;
        for (int o = 0; o < w_.at(l).size(); ++o) {
            QJsonArray row;
            for (double v : w_.at(l).at(o))
                row.append(v);
            weights.append(row);
        }
        QJsonArray bias;
        for (double v : b_.at(l))
            bias.append(v);

        QJsonObject layer;
        layer.insert(QStringLiteral("weights"), weights);
        layer.insert(QStringLiteral("bias"), bias);
        layers.append(layer);
    }
    root.insert(QStringLiteral("layers"), layers);
    return root;
}

bool Mlp::fromJson(const QJsonObject &obj, QString *error)
{
    const QJsonArray sizesArr = obj.value(QStringLiteral("sizes")).toArray();
    QVector<int> sizes;
    for (const QJsonValue &v : sizesArr)
        sizes.append(v.toInt());
    if (sizes.size() < 2) {
        if (error)
            *error = QStringLiteral("模型结构缺失");
        return false;
    }

    const QString act = obj.value(QStringLiteral("activation")).toString(QStringLiteral("relu"));
    const bool cls = obj.value(QStringLiteral("classification")).toBool(true);
    reset(sizes, act, cls, 1);

    const QJsonArray layers = obj.value(QStringLiteral("layers")).toArray();
    if (layers.size() != w_.size()) {
        if (error)
            *error = QStringLiteral("模型层数与结构不一致");
        return false;
    }
    for (int l = 0; l < layers.size(); ++l) {
        const QJsonObject layer = layers.at(l).toObject();
        const QJsonArray weights = layer.value(QStringLiteral("weights")).toArray();
        const QJsonArray bias = layer.value(QStringLiteral("bias")).toArray();
        if (weights.size() != w_.at(l).size() || bias.size() != b_.at(l).size()) {
            if (error)
                *error = QStringLiteral("第 %1 层参数尺寸不匹配").arg(l + 1);
            return false;
        }
        for (int o = 0; o < weights.size(); ++o) {
            const QJsonArray row = weights.at(o).toArray();
            if (row.size() != w_.at(l).at(o).size()) {
                if (error)
                    *error = QStringLiteral("第 %1 层权重尺寸不匹配").arg(l + 1);
                return false;
            }
            for (int i = 0; i < row.size(); ++i)
                w_[l][o][i] = row.at(i).toDouble();
            b_[l][o] = bias.at(o).toDouble();
        }
    }
    return true;
}

// ---------------------------------------------------------------- ModelBundle

QVector<double> ModelBundle::predict(const QVector<double> &rawInput, QString *label, double *confidence) const
{
    QVector<double> input = rawInput;
    if (config.normalize && !means.isEmpty() && means.size() == input.size()) {
        for (int i = 0; i < input.size(); ++i) {
            const double sd = (i < stds.size() && stds[i] > 1e-9) ? stds[i] : 1.0;
            input[i] = (input[i] - means[i]) / sd;
        }
    }
    const QVector<double> out = net.forward(input);

    if (label) {
        if (net.classification()) {
            int best = 0;
            for (int k = 1; k < out.size(); ++k) {
                if (out[k] > out[best])
                    best = k;
            }
            *label = classes.value(best, QString::number(best));
            if (confidence)
                *confidence = out.value(best);
        } else {
            *label = QString::number(out.value(0), 'f', 4);
            if (confidence)
                *confidence = 1.0;
        }
    }
    return out;
}

QJsonObject ModelBundle::toJson() const
{
    QJsonObject root;
    root.insert(QStringLiteral("format"), QStringLiteral("batng-mlp"));
    root.insert(QStringLiteral("version"), 1);

    QJsonObject cfg;
    QJsonArray hidden;
    for (int h : config.hidden)
        hidden.append(h);
    cfg.insert(QStringLiteral("hidden"), hidden);
    cfg.insert(QStringLiteral("activation"), config.activation);
    cfg.insert(QStringLiteral("classification"), config.classification);
    cfg.insert(QStringLiteral("learningRate"), config.learningRate);
    cfg.insert(QStringLiteral("l2"), config.l2);
    cfg.insert(QStringLiteral("momentum"), config.momentum);
    cfg.insert(QStringLiteral("epochs"), config.epochs);
    cfg.insert(QStringLiteral("batchSize"), config.batchSize);
    cfg.insert(QStringLiteral("testSplit"), config.testSplit);
    cfg.insert(QStringLiteral("normalize"), config.normalize);
    root.insert(QStringLiteral("config"), cfg);

    QJsonArray meansArr, stdsArr, classesArr, featuresArr;
    for (double v : means)
        meansArr.append(v);
    for (double v : stds)
        stdsArr.append(v);
    for (const QString &c : classes)
        classesArr.append(c);
    for (const QString &f : featureNames)
        featuresArr.append(f);
    root.insert(QStringLiteral("means"), meansArr);
    root.insert(QStringLiteral("stds"), stdsArr);
    root.insert(QStringLiteral("classes"), classesArr);
    root.insert(QStringLiteral("featureNames"), featuresArr);
    root.insert(QStringLiteral("net"), net.toJson());
    return root;
}

bool ModelBundle::fromJson(const QJsonObject &obj, QString *error)
{
    if (obj.value(QStringLiteral("format")).toString() != QLatin1String("batng-mlp")) {
        if (error)
            *error = QStringLiteral("不是 batng_box 模型文件");
        return false;
    }
    const QJsonObject cfg = obj.value(QStringLiteral("config")).toObject();
    QVector<int> hidden;
    for (const QJsonValue &v : cfg.value(QStringLiteral("hidden")).toArray())
        hidden.append(v.toInt());
    config.hidden = hidden;
    config.activation = cfg.value(QStringLiteral("activation")).toString(QStringLiteral("relu"));
    config.classification = cfg.value(QStringLiteral("classification")).toBool(true);
    config.learningRate = cfg.value(QStringLiteral("learningRate")).toDouble(0.05);
    config.l2 = cfg.value(QStringLiteral("l2")).toDouble(1e-4);
    config.momentum = cfg.value(QStringLiteral("momentum")).toDouble(0.9);
    config.epochs = cfg.value(QStringLiteral("epochs")).toInt(120);
    config.batchSize = cfg.value(QStringLiteral("batchSize")).toInt(16);
    config.testSplit = cfg.value(QStringLiteral("testSplit")).toDouble(0.2);
    config.normalize = cfg.value(QStringLiteral("normalize")).toBool(true);

    means.clear();
    stds.clear();
    for (const QJsonValue &v : obj.value(QStringLiteral("means")).toArray())
        means.append(v.toDouble());
    for (const QJsonValue &v : obj.value(QStringLiteral("stds")).toArray())
        stds.append(v.toDouble());
    classes.clear();
    for (const QJsonValue &v : obj.value(QStringLiteral("classes")).toArray())
        classes.append(v.toString());
    featureNames.clear();
    for (const QJsonValue &v : obj.value(QStringLiteral("featureNames")).toArray())
        featureNames.append(v.toString());

    if (!net.fromJson(obj.value(QStringLiteral("net")).toObject(), error))
        return false;
    return true;
}

// ----------------------------------------------------------------- DatasetIO

namespace DatasetIO {

bool loadCsv(const QString &path, bool classification, Dataset *out, QString *error)
{
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly | QIODevice::Text)) {
        if (error)
            *error = QStringLiteral("无法打开数据集：%1").arg(f.errorString());
        return false;
    }
    QTextStream ts(&f);
    ts.setEncoding(QStringConverter::Utf8);
    QStringList lines;
    while (!ts.atEnd()) {
        const QString line = ts.readLine().trimmed();
        if (!line.isEmpty() && !line.startsWith(QLatin1Char('#')))
            lines << line;
    }
    if (lines.size() < 4) {
        if (error)
            *error = QStringLiteral("数据行太少（至少 4 行，最后一行是目标列）");
        return false;
    }

    QChar sep = QLatin1Char(',');
    const int commas = lines.first().count(QLatin1Char(','));
    const int semis = lines.first().count(QLatin1Char(';'));
    const int tabs = lines.first().count(QLatin1Char('\t'));
    if (tabs > commas && tabs >= semis)
        sep = QLatin1Char('\t');
    else if (semis > commas)
        sep = QLatin1Char(';');

    QStringList header = splitLine(lines.first(), sep);
    bool hasHeader = false;
    for (const QString &h : header) {
        double tmp = 0.0;
        if (!toDouble(h, &tmp)) {
            hasHeader = true;
            break;
        }
    }

    Dataset ds;
    const int start = hasHeader ? 1 : 0;
    const int cols = splitLine(lines.first(), sep).size();
    if (cols < 2) {
        if (error)
            *error = QStringLiteral("至少需要 1 个特征列 + 1 个目标列");
        return false;
    }

    QVector<QVector<double>> rows;
    QVector<double> targets;
    int skipped = 0;
    for (int i = start; i < lines.size(); ++i) {
        const QStringList parts = splitLine(lines.at(i), sep);
        if (parts.size() != cols) {
            ++skipped;
            continue;
        }
        QVector<double> row;
        bool ok = true;
        for (int c = 0; c < cols; ++c) {
            double v = 0.0;
            if (!toDouble(parts.at(c), &v)) {
                ok = false;
                break;
            }
            row.append(v);
        }
        if (!ok) {
            ++skipped;
            continue;
        }
        targets.append(row.takeLast());
        rows.append(row);
    }
    if (rows.size() < 2) {
        if (error)
            *error = QStringLiteral("有效数据行不足");
        return false;
    }

    ds.X = rows;
    ds.featureNames = hasHeader ? header.mid(0, cols - 1) : QStringList();
    if (ds.featureNames.isEmpty()) {
        for (int i = 0; i < rows.first().size(); ++i)
            ds.featureNames << QStringLiteral("x%1").arg(i + 1);
    }

    if (classification) {
        QSet<QString> uniq;
        for (double t : targets)
            uniq.insert(normalizedLabel(t));
        QStringList classes = QStringList(uniq.begin(), uniq.end());
        classes.sort();
        if (classes.size() < 2) {
            if (error)
                *error = QStringLiteral("分类任务需要至少 2 个不同类别");
            return false;
        }
        if (classes.size() > 64) {
            if (error)
                *error = QStringLiteral("类别过多（%1），请使用回归模式").arg(classes.size());
            return false;
        }
        ds.classNames = classes;
        for (double t : targets) {
            const int idx = classes.indexOf(normalizedLabel(t));
            QVector<double> oneHot(classes.size(), 0.0);
            oneHot[qBound(0, idx, oneHot.size() - 1)] = 1.0;
            ds.Y.append(oneHot);
        }
    } else {
        for (double t : targets)
            ds.Y.append(QVector<double>{t});
    }

    if (skipped > 0)
        qInfo("batng_box: 数据集跳过 %d 行非法记录", skipped);

    *out = ds;
    return true;
}

bool saveSampleCsv(const QString &path, bool classification, QString *error)
{
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text)) {
        if (error)
            *error = QStringLiteral("无法写入：%1").arg(f.errorString());
        return false;
    }
    QTextStream ts(&f);
    ts.setEncoding(QStringConverter::Utf8);
    ts << "sepal_length,sepal_width,petal_length,petal_width,target\n";

    std::mt19937 rng(20270101u);
    std::normal_distribution<double> noise(0.0, 0.35);
    for (int i = 0; i < 90; ++i) {
        const bool positive = (i % 2 == 1);
        const double x1 = (positive ? 6.2 : 4.9) + noise(rng);
        const double x2 = (positive ? 2.9 : 3.4) + noise(rng);
        const double x3 = (positive ? 5.1 : 1.4) + noise(rng);
        const double x4 = (positive ? 1.9 : 0.25) + noise(rng);
        ts << QString::number(x1, 'f', 2) << ',' << QString::number(x2, 'f', 2) << ','
           << QString::number(x3, 'f', 2) << ',' << QString::number(x4, 'f', 2) << ','
           << (positive ? 1 : 0) << '\n';
    }
    if (!classification)
        ts << "# 回归任务请把 target 换成连续数值列\n";
    return true;
}

} // namespace DatasetIO

// --------------------------------------------------------------- TrainWorker

TrainWorker::TrainWorker(Dataset data, ModelBundle *result, QObject *parent)
    : QThread(parent), data_(std::move(data)), result_(result)
{
}

void TrainWorker::run()
{
    if (!result_) {
        emit trainingFailed(QStringLiteral("内部错误：结果容器为空"));
        return;
    }
    if (data_.rows() < 4 || data_.features() < 1) {
        emit trainingFailed(QStringLiteral("数据量不足，无法训练"));
        return;
    }

    const MlpConfig cfg = result_->config;
    const int rows = data_.rows();
    const bool classification = cfg.classification;
    const int outSize = classification ? data_.classNames.size() : 1;
    if (outSize < 1) {
        emit trainingFailed(QStringLiteral("输出维度不合法"));
        return;
    }

    QVector<int> indices(rows);
    for (int i = 0; i < rows; ++i)
        indices[i] = i;

    std::mt19937 rng(cfg.seed);
    std::shuffle(indices.begin(), indices.end(), rng);

    int testCount = qMax(1, int(std::round(cfg.testSplit * rows)));
    testCount = qMin(testCount, rows - 1);
    const int trainCount = rows - testCount;

    QVector<QVector<double>> trainX, trainY, testX, testY;
    for (int k = 0; k < rows; ++k) {
        const int idx = indices.at(k);
        if (k < trainCount) {
            trainX.append(data_.X.at(idx));
            trainY.append(data_.Y.at(idx));
        } else {
            testX.append(data_.X.at(idx));
            testY.append(data_.Y.at(idx));
        }
    }

    // 归一化统计量
    const int features = data_.features();
    QVector<double> means(features, 0.0), stds(features, 1.0);
    if (cfg.normalize) {
        for (int i = 0; i < features; ++i) {
            double sum = 0.0;
            for (int r = 0; r < trainX.size(); ++r)
                sum += trainX.at(r).at(i);
            const double mean = trainX.isEmpty() ? 0.0 : sum / trainX.size();
            double var = 0.0;
            for (int r = 0; r < trainX.size(); ++r) {
                const double d = trainX.at(r).at(i) - mean;
                var += d * d;
            }
            var = trainX.isEmpty() ? 0.0 : var / trainX.size();
            means[i] = mean;
            stds[i] = var > 1e-12 ? std::sqrt(var) : 1.0;
        }
        auto normalize = [&](QVector<QVector<double>> &x) {
            for (QVector<double> &row : x) {
                for (int i = 0; i < row.size(); ++i)
                    row[i] = (row[i] - means.at(i)) / stds.at(i);
            }
        };
        normalize(trainX);
        normalize(testX);
    }

    QVector<int> sizes;
    sizes.append(features);
    for (int h : cfg.hidden)
        sizes.append(qMax(1, h));
    sizes.append(outSize);

    Mlp net;
    net.reset(sizes, cfg.activation, classification, cfg.seed);

    const int batch = qMax(1, cfg.batchSize);
    QVector<int> order(trainCount);
    for (int i = 0; i < trainCount; ++i)
        order[i] = i;

    double trainLoss = 0.0, trainAcc = 0.0, testLoss = 0.0, testAcc = 0.0;

    for (int epoch = 1; epoch <= cfg.epochs; ++epoch) {
        if (canceled_) {
            emit trainingFailed(QStringLiteral("已取消"));
            return;
        }
        std::shuffle(order.begin(), order.end(), rng);

        for (int startIdx = 0; startIdx < trainCount; startIdx += batch) {
            const int endIdx = qMin(startIdx + batch, trainCount);
            net.zeroGrad();
            int used = 0;
            for (int k = startIdx; k < endIdx; ++k) {
                const int idx = order.at(k);
                net.accumulate(trainX.at(idx), trainY.at(idx));
                ++used;
            }
            net.applyBatch(cfg.learningRate, cfg.l2, cfg.momentum, used);
        }

        evaluate(net, trainX, trainY, classification, &trainLoss, &trainAcc);
        evaluate(net, testX, testY, classification, &testLoss, &testAcc);
        if (!std::isfinite(trainLoss)) {
            emit trainingFailed(QStringLiteral("训练发散：学习率过大或数据异常"));
            return;
        }
        emit epochFinished(epoch, cfg.epochs, trainLoss, trainAcc, testLoss, testAcc);
    }

    result_->net = net;
    result_->means = cfg.normalize ? means : QVector<double>();
    result_->stds = cfg.normalize ? stds : QVector<double>();
    result_->classes = data_.classNames;
    result_->featureNames = data_.featureNames;
    result_->config.classification = classification;

    finalTrainLoss = trainLoss;
    finalTestLoss = testLoss;
    finalTestAcc = testAcc;
    emit trainingDone();
}
