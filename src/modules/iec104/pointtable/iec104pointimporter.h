#pragma once

#include <QByteArray>
#include <QFutureWatcher>
#include <QObject>
#include <QUrl>
#include <QVector>

struct Iec104PointDefinition
{
    int ioa = 0;
    int type = 1;
    /// 原始点表点号，原样保存、允许 0 基/1 基与跳号，不参与显示重排；
    /// 仅有绝对 IOA 或从无点号清单生成模拟地址时，-1 表示没有原始点号。
    int pointNo = -1;
    QString name;
    QString unit;
    QString source;
};

struct Iec104PointBaseInfo
{
    int base = -1; // 0 or 1, -1 for absolute IOA or empty groups
    bool hasDeclaredStartIoa = false;
    int declaredStartIoa = -1;
    int count = 0;
    QString typeLabel; // YX/YC/YK/YT
};

struct Iec104PointImportResult
{
    QVector<Iec104PointDefinition> points;
    QVector<Iec104PointDefinition> controls;
    QString error;
    QString encodingWarning;
    QString generatedPath; // Set when generation succeeds; ordinary imports leave it empty.
    int ignoredControls = 0;
    int skippedRows = 0;
    int overwrittenRows = 0;
    // --- 新增：基址判定显式反馈 ---
    Iec104PointBaseInfo yxBase;
    Iec104PointBaseInfo ycBase;
    Iec104PointBaseInfo ykBase;
    Iec104PointBaseInfo ytBase;
    QString baseSummary; // 人类可读的汇总，如 "YX:0基(起始0) YC:1基(默认1001) ..."
    QByteArray fileDigest; // 点表内容身份，供服务端安全恢复用户配置的反馈关联。
    bool isCsvAbsolute = false; // CSV 使用绝对 IOA，无基址概念
    bool sourceMissing = false; // 区分找不到源文件与文件格式、大小等错误。
};

// Product import policy and asynchronous scheduling; file syntax belongs to Core.
class Iec104PointImporter : public QObject
{
    Q_OBJECT
public:
    static constexpr int QuickPointLimit = 10000;

    explicit Iec104PointImporter(QObject *parent = nullptr);
    bool loading() const { return m_loading; }
    /// CSV 的 IOA 和 Excel 的显式信息对象地址不做换算。Excel/RCD 点号按四遥分组判断基准：
    /// 包含点号 0 时为 0 基，否则为 1 基。Excel 表头起始地址优先于默认分段基址。
    bool load(const QUrl &url, const QString &encoding,
              int maximumPoints, bool uniqueAcrossTypes,
              bool includeControls = false);
    /// 内置来源用稳定的资源路径标识，另存的文件按普通本地点表处理。
    static QString examplePath();
    static QString exampleName();
    bool loadExample(int maximumPoints, bool uniqueAcrossTypes);
    bool saveExample(const QUrl &url);
    /// Write and import a user-local CSV using the same asynchronous lifecycle as load().
    bool generate(int statusCount, int analogCount, int counterCount);
    static Iec104PointImportResult read(const QString &path, const QString &encoding,
                                         int maximumPoints, bool uniqueAcrossTypes,
                                         bool includeControls = false);
signals:
    void loadingChanged();
    void completed(const Iec104PointImportResult &result);
    void exampleSaved(bool success, const QString &message);
private:
    bool loadPath(const QString &path, const QString &encoding, int maximumPoints,
                  bool uniqueAcrossTypes, bool includeControls);
    bool m_loading = false;
    QFutureWatcher<Iec104PointImportResult> m_watcher;
    bool m_saving = false;
    QFutureWatcher<QString> m_saveWatcher;
};
