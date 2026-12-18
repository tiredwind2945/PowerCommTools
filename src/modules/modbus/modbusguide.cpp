#include "modbusguide.h"

#include "toolguide.h"

ModbusGuide::ModbusGuide(QObject *parent) : QObject(parent)
{
    const QString images = QStringLiteral("qrc:/qt/qml/PowerComm/Modbus/docs/images/");
    m_chapters = ToolGuide::read(QStringLiteral(":/qt/qml/PowerComm/Modbus/docs/modbusguide.md"), {
        {QStringLiteral("TCP 主站"), {images + QStringLiteral("tcp.png"),
            tr("本机回环试读：解析结果 230.5 V，不代表现场验收。")}},
        {QStringLiteral("RTU 主站"), {images + QStringLiteral("rtu.png"),
            tr("Linux 界面示例，不代表实物串口联调。")}},
        {QStringLiteral("TCP 设备模拟"), {images + QStringLiteral("simulator.png"),
            tr("本机 TCP 电表模拟界面，不是现场装置。")}}
    });
}
