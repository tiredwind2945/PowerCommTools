#include "iec103guide.h"

#include "toolguide.h"

Iec103Guide::Iec103Guide(QObject *parent) : QObject(parent)
{
}

QVariantList Iec103Guide::chaptersForLanguage(const QString &language) const
{
    const QString docs = QStringLiteral(":/qt/qml/PowerComm/Iec103/docs/");
    const QString images = QStringLiteral("qrc:/qt/qml/PowerComm/Iec103/docs/images/");
    const QString caption = tr("PowerComm103 实际界面 · Linux 测试环境，不代表现场投用。");
    if (language == QStringLiteral("ja")) {
        return ToolGuide::read(docs + QStringLiteral("iec103master.ja.md"), {
            {QStringLiteral("クイックスタート"), {images + QStringLiteral("en/modes.png"), caption}},
            {QStringLiteral("保護リレーシミュレーター"), {images + QStringLiteral("en/station.png"), caption}},
            {QStringLiteral("トラブルシューティング"), {images + QStringLiteral("diagnostics.png"), tr("通信诊断界面（中文）。")}},
            {QStringLiteral("フレームと SOE"), {images + QStringLiteral("evidence.png"), tr("虚拟串口台架：SOE 接收帧示例（中文界面）。")}}
        });
    }
    if (language == QStringLiteral("ko")) {
        return ToolGuide::read(docs + QStringLiteral("iec103master.ko.md"), {
            {QStringLiteral("빠른 시작"), {images + QStringLiteral("en/modes.png"), caption}},
            {QStringLiteral("장치 시뮬레이터"), {images + QStringLiteral("en/station.png"), caption}},
            {QStringLiteral("문제 해결"), {images + QStringLiteral("diagnostics.png"), tr("通信诊断界面（中文）。")}},
            {QStringLiteral("프레임 및 SOE"), {images + QStringLiteral("evidence.png"), tr("虚拟串口台架：SOE 接收帧示例（中文界面）。")}}
        });
    }
    if (language == QStringLiteral("fr")) {
        return ToolGuide::read(docs + QStringLiteral("iec103master.fr.md"), {
            {QStringLiteral("Prise en main"), {images + QStringLiteral("en/modes.png"), caption}},
            {QStringLiteral("Simulateur d’appareil"), {images + QStringLiteral("en/station.png"), caption}},
            {QStringLiteral("Dépannage"), {images + QStringLiteral("diagnostics.png"), tr("通信诊断界面（中文）。")}},
            {QStringLiteral("Trames et événements SOE"), {images + QStringLiteral("evidence.png"), tr("虚拟串口台架：SOE 接收帧示例（中文界面）。")}}
        });
    }
    if (language == QStringLiteral("en")) {
        return ToolGuide::read(docs + QStringLiteral("iec103master.en.md"), {
            {QStringLiteral("Quick Start"), {images + QStringLiteral("en/modes.png"), caption}},
            {QStringLiteral("Station Simulator"), {images + QStringLiteral("en/station.png"), caption}},
            {QStringLiteral("Troubleshooting"), {images + QStringLiteral("diagnostics.png"),
                tr("通信诊断界面（中文）。")}},
            {QStringLiteral("Frames and SOE"), {images + QStringLiteral("evidence.png"),
                tr("虚拟串口台架：SOE 接收帧示例（中文界面）。")}}
        });
    }
    return ToolGuide::read(docs + QStringLiteral("iec103master.md"), {
        {QStringLiteral("快速开始"), {images + QStringLiteral("modes.png"), caption}},
        {QStringLiteral("装置模拟"), {images + QStringLiteral("station.png"), caption}},
        {QStringLiteral("故障排查"), {images + QStringLiteral("diagnostics.png"), caption}},
        {QStringLiteral("报文与 SOE"), {images + QStringLiteral("evidence.png"),
            tr("虚拟串口台架：从一条模拟 SOE 定位到接收帧。")}}
    });
}
