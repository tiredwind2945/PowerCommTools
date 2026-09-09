#pragma once

#include <QString>
#include <QStringList>

struct Iec61850NetworkOperation
{
    int interfaceIndex = 0;
    QString systemName;
    QString displayName;
    QStringList addresses;
    bool remove = false;
    bool retainAddresses = false;
};

struct Iec61850NetworkOperationResult
{
    bool success = false;
    bool cancelled = false;
    QString error;
    QStringList changedAddresses;
};

/// 在后台线程中启动提权助手；请求和结果走受控管道，管理员侧保存崩溃恢复记录。
Iec61850NetworkOperationResult executeIec61850NetworkOperation(
    const Iec61850NetworkOperation &operation);

/// main() 创建 GUI 应用前使用，避免提权助手加载 QML 或主窗口。
bool isIec61850NetworkHelperInvocation(int argc, char *argv[]);
int runIec61850NetworkHelper(int argc, char *argv[]);
