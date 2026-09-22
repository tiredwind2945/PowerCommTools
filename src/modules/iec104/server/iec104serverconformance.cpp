#include "iec104servercontroller.h"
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
    m_conformanceMode = true;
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
