#pragma once

#include <QFutureWatcher>
#include <QObject>
#include <QUrl>
#include <QVector>

/// 点表地址换算规则。
enum class AddressRule
{
    HeaderRules = 0,   ///< 工程规则：遥测进入 0x4000 段，遥控优先使用表头起始地址。
    RawPointNo = 1,    ///< 点号直接作为 IOA（忽略表头和分段规则）。
    FixedSegments = 2  ///< 四遥固定分段：IOA = 段基址 + 点号（基准见 pointNoBase）。
};

struct Iec104PointDefinition
{
    int ioa = 0;
    int type = 1;
    /// 原始点表点号，原样保存、允许 0 基/1 基与跳号，不参与显示重排；
    /// -1 表示来源只有绝对 IOA（如 CSV 的 IOA 列），无点号可用。
    int pointNo = -1;
    QString name;
    QString unit;
    QString source;
};

struct Iec104PointImportResult
{
    QVector<Iec104PointDefinition> points;
    QVector<Iec104PointDefinition> controls;
    QString error;
    int ignoredControls = 0;
    int skippedRows = 0;
    int overwrittenRows = 0;
};

// Product import policy and asynchronous scheduling; file syntax belongs to Core.
class Iec104PointImporter : public QObject
{
    Q_OBJECT
public:
    explicit Iec104PointImporter(QObject *parent = nullptr);
    bool loading() const { return m_loading; }
    /// pointNoBase 仅在 FixedSegments 规则下使用：0 = 点号从 0 起（IOA = 基址 + 点号），
    /// 1 = 点号从 1 起（IOA = 基址 + 点号 - 1）。
    bool load(const QUrl &url, AddressRule rule, int pointNoBase,
              const QString &encoding, int maximumPoints, bool uniqueAcrossTypes,
              bool includeControls = false);
    static Iec104PointImportResult read(const QString &path, AddressRule rule,
                                         int pointNoBase, const QString &encoding,
                                         int maximumPoints, bool uniqueAcrossTypes,
                                         bool includeControls = false);
signals:
    void loadingChanged();
    void completed(const Iec104PointImportResult &result);
private:
    bool m_loading = false;
    QFutureWatcher<Iec104PointImportResult> m_watcher;
};
