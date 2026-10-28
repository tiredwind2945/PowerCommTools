#pragma once

#include <QString>
#include <QStringList>
#include <QVector>

/// IEC104 服务端（模拟子站）的"快速排查"判定。
/// 五步骨架与客户端不同：监听建立 → 主站会话 → 数据传输 → 点表就绪 → 数据上送。
/// 约束同客户端：只做确定性判定，不从日志文案猜原因，手动查看必须重新判定。
namespace Iec104ServerTriage {

enum class Severity { Ok, Warning, Critical };
enum class StepState { Done, Failed, Skipped, Running };
enum class Applicability { Holds, DoesNotHold, Insufficient };

struct Input
{
    bool running = false;
    bool busy = false;
    /// 最近一次"启动监听"失败的原因；为空表示启动没有失败。
    /// 只承载启动动作的结果，不能塞入赋值失败、配置保存失败等运行期错误，
    /// 否则停止监听后会被误报成"监听没有启动成功"。
    QString startError;
    int clientCount = 0;
    int activeClientCount = 0;
    int maximumClients = 5;
    int listenPort = 0;
    int pointCount = 0;
    /// 监听周期内的 APDU 计数，包括控制帧和已关闭会话的帧。
    quint64 sentFrames = 0;
    quint64 receivedFrames = 0;
    /// 当前活动会话中观察到本端发送业务数据帧的会话数。
    int sessionsWithBusinessData = 0;
};

struct Excluded
{
    QString text;
    bool passed = true;
};

struct Step
{
    StepState state = StepState::Skipped;
    QString text;
};

struct Verdict
{
    QString sceneKey;
    Applicability applicability = Applicability::Holds;
    Severity severity = Severity::Ok;
    QString where;
    QString headline;
    QString reason;
    QStringList actions;
    QVector<Excluded> excluded;
    /// 固定 5 项：监听 / 主站会话 / 数据传输 / 点表 / 上送。
    QVector<Step> steps;
    QString boundary;
};

QStringList sceneKeys();
QString sceneTitle(const QString &sceneKey);

Verdict evaluate(const Input &input);
Verdict evaluateScene(const QString &sceneKey, const Input &input);

} // namespace Iec104ServerTriage
