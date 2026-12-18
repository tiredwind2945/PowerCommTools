#include "modbusguide.h"

#include "toolguide.h"

ModbusGuide::ModbusGuide(QObject *parent) : QObject(parent)
{
}

QVariantList ModbusGuide::chaptersForLanguage(const QString &language) const
{
    const QString docs = QStringLiteral(":/qt/qml/PowerComm/Modbus/docs/");
    const QString images = QStringLiteral("qrc:/qt/qml/PowerComm/Modbus/docs/images/");
    const QString tcp = tr("本机回环试读：解析结果 230.5 V，不代表现场验收。");
    const QString rtu = tr("Linux 界面示例，不代表实物串口联调。");
    const QString simulator = tr("本机 TCP 电表模拟界面，不是现场装置。");
    if (language == QStringLiteral("en")) {
        return ToolGuide::read(docs + QStringLiteral("modbusguide.en.md"), {
            {QStringLiteral("TCP Master"), {images + QStringLiteral("en/tcp.png"), tcp}},
            {QStringLiteral("RTU Master"), {images + QStringLiteral("en/rtu.png"), rtu}},
            {QStringLiteral("TCP Simulator"), {images + QStringLiteral("en/simulator.png"), simulator}}
        });
    }
    return ToolGuide::read(docs + QStringLiteral("modbusguide.md"), {
        {QStringLiteral("TCP 主站"), {images + QStringLiteral("tcp.png"), tcp}},
        {QStringLiteral("RTU 主站"), {images + QStringLiteral("rtu.png"), rtu}},
        {QStringLiteral("TCP 设备模拟"), {images + QStringLiteral("simulator.png"), simulator}}
    });
}
