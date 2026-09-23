#include "iec104servercontroller.h"
#include "iec104corecontract.h"
#include <QDateTime>
#include <cmath>

namespace {
bool parseFileIoa(const QString &text, int *ioa)
{
    QString digits = text.trimmed();
    int base = 10;
    if (digits.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) {
        digits.remove(0, 2);
        base = 16;
    }
    bool ok = false;
    const qlonglong value = digits.toLongLong(&ok, base);
    if (!ok || value < 1 || value > 0xffffff) return false;
    *ioa = int(value);
    return true;
}

struct CommandSpec {
    int feedbackTypeId = 0;
    int commandPointType = 0;
    int feedbackPointType = 0;
    enum ValueKind { Invalid, Single, Double, Step, Normalized, Scaled, ShortFloat, BitString } kind = Invalid;
};

CommandSpec commandSpec(int typeId)
{
    const int base = typeId >= 58 && typeId <= 64 ? typeId - 13 : typeId;
    const int yx = Iec104Shared::toValue(Iec104Shared::PointType::Yx);
    const int yc = Iec104Shared::toValue(Iec104Shared::PointType::Yc);
    const int yk = Iec104Shared::toValue(Iec104Shared::PointType::Yk);
    const int yt = Iec104Shared::toValue(Iec104Shared::PointType::Yt);
    switch (base) {
    case 45: return {1, yk, yx, CommandSpec::Single};
    case 46: return {3, yk, yx, CommandSpec::Double};
    case 47: return {5, yt, yc, CommandSpec::Step};
    case 48: return {9, yt, yc, CommandSpec::Normalized};
    case 49: return {11, yt, yc, CommandSpec::Scaled};
    case 50: return {13, yt, yc, CommandSpec::ShortFloat};
    case 51: return {7, yk, yc, CommandSpec::BitString};
    default: return {};
    }
}

bool validInitialValue(const CommandSpec &spec, double value)
{
    if (!std::isfinite(value)) return false;
    switch (spec.kind) {
    case CommandSpec::Single: return value == 0 || value == 1;
    case CommandSpec::Double: return value >= 0 && value <= 3 && std::trunc(value) == value;
    case CommandSpec::Step: return value >= -64 && value <= 63 && std::trunc(value) == value;
    case CommandSpec::Normalized: return value >= -1.0 && value <= 0.999969482421875;
    case CommandSpec::Scaled: return value >= -32768 && value <= 32767 && std::trunc(value) == value;
    case CommandSpec::ShortFloat: return std::isfinite(float(value));
    case CommandSpec::BitString: return value >= 0 && value <= 4294967295.0
        && std::trunc(value) == value;
    default: return false;
    }
}

QString feedbackTypeName(int typeId)
{
    switch (typeId) {
    case 1: return QStringLiteral("M_SP_NA_1");
    case 3: return QStringLiteral("M_DP_NA_1");
    case 5: return QStringLiteral("M_ST_NA_1");
    case 7: return QStringLiteral("M_BO_NA_1");
    case 9: return QStringLiteral("M_ME_NA_1");
    case 11: return QStringLiteral("M_ME_NB_1");
    case 13: return QStringLiteral("M_ME_NC_1");
    default: return QString();
    }
}
}

bool Iec104ServerController::configureConformance(
    const QUrl &file, const QString &fileIoa, int number)
{
    if (running() || busy()) return fail(tr("请先停止监听再配置文件服务。"));
    if (!file.isEmpty() && !file.isLocalFile()) return fail(tr("请选择本地测试文件。"));
    int ioa = 0;
    if (!parseFileIoa(fileIoa, &ioa))
        return fail(tr("文件 IOA 必须是 1–16777215 的十进制数或 0x 十六进制数。"));
    if (!m_server.setConformanceOptions(true, file.toLocalFile(), ioa, number))
        return fail(tr("文件 IOA 必须在 1–16777215，文件编号必须在 1–255。"));
    // 每次开始一项新的规约测试都撤销上一项手工命令映射；若当前仍选择
    // 遥控/遥调，页面会紧接着按当前编辑值重新建立映射。
    if (m_conformanceCommandIoa > 0) {
        m_server.removeTypedCommandMapping(m_conformanceCommandIoa,
                                            quint8(m_conformanceCommandTypeId));
        m_controlTypes.remove(m_conformanceCommandIoa);
        m_server.removePoint(m_conformanceCommandIoa);
        m_points.remove(m_conformanceCommandIoa);
        if (m_conformanceFeedbackIoa != m_conformanceCommandIoa) {
            m_server.removePoint(m_conformanceFeedbackIoa);
            m_points.remove(m_conformanceFeedbackIoa);
        }
        m_conformanceCommandIoa = 0;
        m_conformanceFeedbackIoa = 0;
        m_conformanceCommandType = 0;
        m_conformanceCommandTypeId = 0;
        m_conformanceFeedbackTypeId = 0;
        m_conformanceFeedbackValue = 0.0;
        m_conformanceFeedbackQuality = 0x80;
        m_conformanceFeedbackSubmitted = false;
        m_conformanceFeedbackUpdatedAt.clear();
        emit pointsChanged();
        emit conformanceFeedbackChanged();
    }
    m_conformanceMode = true;
    return true;
}

bool Iec104ServerController::configureConformanceCommand(int typeId, int commandIoa,
                                                          int feedbackIoa,
                                                          double initialValue)
{
    return configureConformanceCommandOptions({
        {QStringLiteral("typeId"), typeId},
        {QStringLiteral("ioa"), commandIoa},
        {QStringLiteral("feedbackIoa"), feedbackIoa},
        {QStringLiteral("value"), initialValue},
        {QStringLiteral("requireSelect"), true},
        {QStringLiteral("qualifier"), 0}
    });
}

bool Iec104ServerController::configureConformanceCommandOptions(const QVariantMap &options)
{
    using namespace PowerComm::Iec104;
    const int typeId = options.value(QStringLiteral("typeId")).toInt();
    const int commandIoa = options.value(QStringLiteral("ioa")).toInt();
    const int feedbackIoa = options.value(QStringLiteral("feedbackIoa")).toInt();
    const double initialValue = options.value(QStringLiteral("value")).toDouble();
    const bool requireSelect = options.value(QStringLiteral("requireSelect"), true).toBool();
    const int qualifier = options.value(QStringLiteral("qualifier"), 0).toInt();
    const CommandSpec spec = commandSpec(typeId);
    if (!m_conformanceMode)
        return fail(tr("请先启用规约测试配置。"));
    if (running() || busy())
        return fail(tr("请先停止监听再配置遥控/遥调受检点。"));
    if (spec.kind == CommandSpec::Invalid)
        return fail(tr("命令类型必须是 45–51 或带 CP56Time2a 的 58–64。"));
    if (commandIoa < Iec104Shared::MinimumIoa || commandIoa > Iec104Shared::MaximumIoa)
        return fail(tr("命令 IOA 必须在 1–16777215 之间。"));
    if (feedbackIoa < Iec104Shared::MinimumIoa || feedbackIoa > Iec104Shared::MaximumIoa)
        return fail(tr("反馈 IOA 必须在 1–16777215 之间。"));
    if (commandIoa == feedbackIoa)
        return fail(tr("命令 IOA 与反馈 IOA 必须使用不同地址。"));

    if (!validInitialValue(spec, initialValue))
        return fail(tr("初始反馈值不符合关联反馈类型 %1 的取值范围。")
                        .arg(feedbackTypeName(spec.feedbackTypeId)));
    const int maximumQualifier = spec.kind == CommandSpec::Normalized
            || spec.kind == CommandSpec::Scaled || spec.kind == CommandSpec::ShortFloat ? 127
        : spec.kind == CommandSpec::BitString ? 0 : 31;
    if (qualifier < 0 || qualifier > maximumQualifier)
        return fail(tr("命令限定词超出当前类型允许范围 0–%1。").arg(maximumQualifier));

    const int commandType = spec.commandPointType;
    const int feedbackType = spec.feedbackPointType;
    const bool replacingCurrent = m_conformanceCommandIoa == commandIoa
        && m_conformanceFeedbackIoa == feedbackIoa
        && m_conformanceCommandTypeId == typeId;
    const bool commandBelongsToCurrent = m_conformanceCommandIoa == commandIoa
        && m_conformanceCommandTypeId == typeId;
    const bool replacesManualSource = m_manualTestCount > 0
        && feedbackIoa >= m_manualTestPointIoa
        && feedbackIoa < m_manualTestPointIoa + m_manualTestCount;
    const auto *existingCommandPoint = m_points.point(commandIoa);
    if (existingCommandPoint && !commandBelongsToCurrent)
        return fail(tr("命令 IOA %1 已被其它测试数据占用。请更换地址。").arg(commandIoa));
    const auto *existingFeedbackPoint = m_points.point(feedbackIoa);
    if (existingFeedbackPoint && existingFeedbackPoint->type != feedbackType
        && !replacesManualSource
        && (!replacingCurrent || feedbackIoa != m_conformanceFeedbackIoa))
        return fail(tr("反馈 IOA %1 已被其它类型的测试数据占用。请更换地址。")
                        .arg(feedbackIoa));
    const QString existingFeedbackName = existingFeedbackPoint
        ? existingFeedbackPoint->name : QString();

    if (m_conformanceCommandIoa > 0
        && !replacingCurrent) {
        m_server.removeTypedCommandMapping(m_conformanceCommandIoa,
                                            quint8(m_conformanceCommandTypeId));
        m_controlTypes.remove(m_conformanceCommandIoa);
        m_server.removePoint(m_conformanceCommandIoa);
        m_points.remove(m_conformanceCommandIoa);
        if (m_conformanceFeedbackIoa != m_conformanceCommandIoa) {
            m_server.removePoint(m_conformanceFeedbackIoa);
            m_points.remove(m_conformanceFeedbackIoa);
        }
    }
    if (replacesManualSource) {
        for (int index = 0; index < m_manualTestCount; ++index)
            m_server.removePoint(m_manualTestPointIoa + index);
        m_points.remove(m_manualTestPointIoa);
        m_manualTestPointIoa = 0;
        m_manualTestCount = 0;
    }

    Iec104ServerPoint commandPoint;
    commandPoint.ioa = commandIoa;
    commandPoint.type = commandType;
    commandPoint.name = commandType == Iec104Shared::toValue(Iec104Shared::PointType::Yt)
        ? tr("规约测试遥调点") : tr("规约测试遥控点");
    commandPoint.value = initialValue;
    commandPoint.quality = 0x80;
    commandPoint.selected = true;
    if (!m_points.upsert(commandPoint))
        return fail(tr("点表已达到 10000 点上限，无法配置受检点。"));

    Iec104ServerPoint feedbackPoint;
    feedbackPoint.ioa = feedbackIoa;
    feedbackPoint.type = feedbackType;
    feedbackPoint.name = !existingFeedbackName.isEmpty()
        ? existingFeedbackName
        : feedbackType == Iec104Shared::toValue(Iec104Shared::PointType::Yx)
            ? tr("规约测试遥信反馈点") : tr("规约测试遥测反馈点");
    feedbackPoint.value = commandPoint.value;
    feedbackPoint.quality = 0x80;
    feedbackPoint.selected = true;
    if (!m_points.upsert(feedbackPoint)) {
        m_points.remove(commandIoa);
        return fail(tr("点表已达到 10000 点上限，无法配置反馈点。"));
    }

    DataUpdate update;
    update.ioa = quint32(feedbackIoa);
    update.typeId = quint8(spec.feedbackTypeId);
    update.value = spec.kind == CommandSpec::Single ? QVariant(initialValue != 0.0)
                                                    : QVariant(initialValue);
    update.quality = 0x80;
    update.spontaneous = false;
    if (m_server.requestPointUpdate(update) == 0) {
        m_points.remove(commandIoa);
        m_points.remove(feedbackIoa);
        return fail(tr("无法配置命令关联反馈点。"));
    }
    m_controlTypes.insert(commandIoa, commandType);
    m_server.setTypedCommandMapping(commandIoa, quint8(typeId), feedbackIoa,
                                    quint8(spec.feedbackTypeId),
                                    spec.kind == CommandSpec::BitString ? false : requireSelect,
                                    qualifier);
    m_conformanceCommandIoa = commandIoa;
    m_conformanceFeedbackIoa = feedbackIoa;
    m_conformanceCommandType = commandType;
    m_conformanceCommandTypeId = typeId;
    m_conformanceFeedbackTypeId = spec.feedbackTypeId;
    m_conformanceFeedbackValue = feedbackPoint.value;
    m_conformanceFeedbackQuality = feedbackPoint.quality;
    m_conformanceFeedbackSubmitted = false;
    m_conformanceFeedbackUpdatedAt.clear();
    clearError();
    event(tr("已配置命令 TI=%1，IOA %2 → %3 反馈 IOA %4；%5，限定词=%6。")
              .arg(typeId).arg(commandIoa).arg(feedbackTypeName(spec.feedbackTypeId))
              .arg(feedbackIoa)
              .arg(spec.kind == CommandSpec::BitString || !requireSelect
                       ? tr("允许直接执行") : tr("要求预置后执行"))
              .arg(qualifier));
    emit pointsChanged();
    emit conformanceFeedbackChanged();
    return true;
}

bool Iec104ServerController::cacheManualTestEvent(const QVariantMap &options)
{
    const int type = options.value(QStringLiteral("typeId")).toInt();
    if (type != 1 && type != 3 && type != 30 && type != 31)
        return fail(tr("事件缓存仅适用于遥信。"));
    if (m_cachedTestEvents.size() >= 1000) return fail(tr("事件缓存已达到 1000 条上限。"));
    if (!applyManualTestData(options, false)) return false;
    auto eventOptions = options;
    if (eventOptions.value(QStringLiteral("timestamp")).toString().isEmpty())
        eventOptions.insert(QStringLiteral("timestamp"), QDateTime::currentDateTime().toString(Qt::ISODateWithMs));
    eventOptions.insert(QStringLiteral("quality"), options.value(QStringLiteral("quality")).toInt() | 0x40);
    m_cachedTestEvents.append(eventOptions);
    emit cachedTestEventsChanged();
    event(tr("已缓存遥信事件；补送时保持原时标并置 NT=1。"));
    return true;
}

bool Iec104ServerController::sendCachedTestEvents()
{
    if (m_cachedTestEvents.isEmpty()) return fail(tr("没有缓存事件。"));
    if (sending()) return false;
    if (!applyManualTestData(m_cachedTestEvents.first(), true)) return false;
    m_drainingTestEvents = true;
    return true;
}

void Iec104ServerController::clearCachedTestEvents()
{
    if (m_drainingTestEvents) { fail(tr("请等待缓存事件上送完成。")); return; }
    m_cachedTestEvents.clear(); emit cachedTestEventsChanged();
}

bool Iec104ServerController::prepareManualTestPoint(int typeId, int ioa, const QString &name)
{
    return applyManualTestData({{QStringLiteral("typeId"), typeId},
        {QStringLiteral("ioa"), ioa}, {QStringLiteral("value"), 0.0},
        {QStringLiteral("name"), name}}, false);
}

bool Iec104ServerController::submitManualTestPoint(int typeId, int ioa, double value,
    bool invalid, bool notTopical, bool substituted, bool blocked, bool test)
{
    return applyManualTestData({{QStringLiteral("typeId"), typeId},
        {QStringLiteral("ioa"), ioa}, {QStringLiteral("value"), value},
        {QStringLiteral("quality"), (invalid ? 0x80 : 0) | (notTopical ? 0x40 : 0)
            | (substituted ? 0x20 : 0) | (blocked ? 0x10 : 0)},
        {QStringLiteral("test"), test}}, true);
}

bool Iec104ServerController::applyManualTestData(const QVariantMap &options, bool spontaneous)
{
    if (sending()) return fail(tr("请等待上一次数据提交完成。"));
    using namespace PowerComm::Iec104;
    const int type = options.value(QStringLiteral("typeId")).toInt();
    const QList<int> supported{1, 3, 5, 7, 9, 11, 13, 15, 20, 21, 30, 31};
    if (!supported.contains(type)) return fail(tr("当前测试类型不支持手工数据上送。"));
    bool ioaOk = false, valueOk = false, countOk = false, qualityOk = false;
    const double ioaValue = options.value(QStringLiteral("ioa")).toDouble(&ioaOk);
    const double number = options.value(QStringLiteral("value")).toDouble(&valueOk);
    const double countValue = options.value(QStringLiteral("count"), 1).toDouble(&countOk);
    const double qualityValue = options.value(QStringLiteral("quality"), 0).toDouble(&qualityOk);
    if (!ioaOk || !std::isfinite(ioaValue) || ioaValue < 1 || ioaValue > 0xffffff
        || std::trunc(ioaValue) != ioaValue) return fail(tr("IOA 必须在 1–16777215 之间。"));
    if (!countOk || countValue < 1 || countValue > 127 || std::trunc(countValue) != countValue
        || !qualityOk || qualityValue < 0 || qualityValue > 255 || std::trunc(qualityValue) != qualityValue)
        return fail(tr("对象数或品质码非法。"));
    if (!valueOk || !std::isfinite(number)) return fail(tr("测试值必须为有限数值。"));
    const bool single = type == 1 || type == 30;
    if (single && number != 0 && number != 1) return fail(tr("单点值必须为 0 或 1。"));
    if (spontaneous && (!running() || activeClientCount() == 0))
        return fail(tr("请先启动监听并等待实验室主站进入传输状态。"));
    DataUpdate update;
    update.ioa = quint32(ioaValue);
    update.typeId = quint8(type);
    update.value = single ? QVariant(number != 0) : QVariant(number);
    update.quality = quint8(qualityValue);
    update.test = options.value(QStringLiteral("test")).toBool();
    update.spontaneous = spontaneous;
    update.objectCount = int(countValue);
    update.sequence = options.value(QStringLiteral("sequence")).toBool();
    update.transient = options.value(QStringLiteral("transient")).toBool();
    update.counterGroup = options.value(QStringLiteral("counterGroup"), 1).toInt();
    if (type == 30 || type == 31) {
        const QString text = options.value(QStringLiteral("timestamp")).toString();
        const auto date = text.isEmpty() ? QDateTime::currentDateTime()
            : QDateTime::fromString(text, Qt::ISODateWithMs);
        if (!date.isValid()) return fail(tr("时标格式应为 ISO 日期时间，例如 2026-09-21T12:30:00.000。"));
        update.timestamp.kind = TimestampKind::Cp56Time2a;
        update.timestamp.date = date.date(); update.timestamp.time = date.time();
        update.timestamp.invalid = options.value(QStringLiteral("timeInvalid")).toBool();
        update.timestamp.summerTime = options.value(QStringLiteral("summerTime"), date.isDaylightTime()).toBool();
    }
    const quint64 request = m_server.requestPointUpdate(update);
    if (!request) return fail(tr("值、IOA 范围或对象数不符合类型要求（单帧 ASDU 最大 249 字节）。"));
    // Only replace the previous manual range after all input has been validated.
    for (int i = 0; i < m_manualTestCount; ++i) {
        const int old = m_manualTestPointIoa + i;
        if (old < int(update.ioa) || old >= int(update.ioa) + update.objectCount)
            m_server.removePoint(old);
    }
    if (m_manualTestPointIoa != int(update.ioa)) m_points.remove(m_manualTestPointIoa);
    m_manualTestPointIoa = int(update.ioa);
    m_manualTestCount = update.objectCount;
    Iec104ServerPoint point;
    point.ioa = int(update.ioa);
    point.type = type == 1 || type == 3 || type == 30 || type == 31 ? 1 : 2;
    point.name = options.value(QStringLiteral("name"), tr("规约测试点")).toString();
    point.value = number; point.quality = update.quality; point.selected = true;
    m_points.upsert(point);
    clearError();
    if (spontaneous) {
        m_manualRequest = request;
        m_pendingAssignments.insert(request,
            {point.ioa, type, number != 0, number, update.quality, update.test});
    } else {
        event(tr("已配置测试数据源，等待主站召唤。"));
    }
    emit pointsChanged();
    return true;
}
