#pragma once

#include <QString>

// Modbus TCP/RTU 连接参数持久化：分组名、schema 版本与各键名只在这里维护一份，
// 避免 TCP 与 RTU 控制器各自散落一套配置键。
namespace ModbusShared {

struct RtuConnectionSettings
{
    QString portName;
    int baudRate = 9600;
    QString frameFormat = QStringLiteral("8-N-1");
    // 半双工 RS-485 收发方向控制；全双工链路或自带方向控制的转换器保持关闭。
    bool rs485Mode = false;
};

RtuConnectionSettings loadRtuConnectionSettings();
bool saveRtuConnectionSettings(const RtuConnectionSettings &settings);

struct TcpConnectionSettings
{
    QString host = QStringLiteral("192.168.1.50");
    int port = 502;
    int unitId = 1;
};

TcpConnectionSettings loadTcpConnectionSettings();
bool saveTcpConnectionSettings(const TcpConnectionSettings &settings);

}
