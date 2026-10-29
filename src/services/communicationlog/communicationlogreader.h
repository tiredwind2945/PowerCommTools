#pragma once

#include "communicationlogrecords.h"

// 只读取本产品的日志存档，不解释协议字节；调用方负责后台执行和原子发布结果。
class CommunicationLogReader final
{
public:
    struct Limits {
        qint64 maximumInputBytes = 128 * 1024 * 1024;
        int maximumRecords = 200000;
        qint64 maximumLineBytes = 16 * 1024 * 1024;
        int maximumParts = 4096;
    };
    struct Result {
        CommunicationLogSnapshot snapshot;
        QString sourcePath;
        QString sourceDescription;
        // session.json 的原始摘要；不把缺失分卷、丢弃记录或录制错误解释为完整采集。
        QVariantMap recordingSummary;
        QString error;
        qint64 pageStart = 0;
        qint64 pageNext = -1;
        bool pagedPart = false;
        qint64 pageFileSize = -1;
        QDateTime pageFileModified;
        bool success = false;
        explicit operator bool() const { return success; }
    };

    static Result read(const QString &path);
    static Result read(const QString &path, const Limits &limits);
    static Result readPartPage(const QString &path, qint64 offset, const Limits &limits);
    static Result readPartPage(const QString &path, qint64 offset);
};
