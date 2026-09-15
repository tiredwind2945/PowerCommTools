#include "powercommappruntimeservice.h"

#include <QtTest>

using namespace PowerComm::App;

namespace {

class FakeEndpoint final : public IProtocolEndpoint
{
    Q_OBJECT

public:
    explicit FakeEndpoint(ChannelId id) : m_id(std::move(id)) {}

    ChannelId channelId() const override { return m_id; }
    EndpointCapabilities capabilities() const override
    {
        return {true, false, true, false, 1};
    }
    AppStatus start() override
    {
        publishState(ChannelState::Running);
        return AppStatus::success();
    }
    AppStatus stop() override
    {
        publishState(ChannelState::Stopped);
        return AppStatus::success();
    }
    AppStatus submit(const EndpointRequest &) override
    {
        return AppStatus::success();
    }
    void cancel(RequestId) override {}

private:
    ChannelId m_id;
};

class FakeEndpointFactory final : public EndpointFactory
{
public:
    AppResult<std::unique_ptr<IProtocolEndpoint>> create(
        const ChannelDefinition &channel,
        const QVector<PointBinding> &,
        const ResolvedProjectResources &) override
    {
        return AppResult<std::unique_ptr<IProtocolEndpoint>>::success(
            std::make_unique<FakeEndpoint>(channel.id));
    }
};

ProjectModel validProject()
{
    ChannelDefinition channel;
    channel.id = {QStringLiteral("iec104-server")};
    channel.name = QStringLiteral("IEC104 server");
    channel.protocol = ProtocolKind::Iec104;
    channel.role = ChannelRole::Server;
    channel.config = Iec104ServerConfig{};

    ProjectModel project;
    project.channels = {channel};
    return project;
}

} // namespace

class PowerCommAppRuntimeServiceTest : public QObject
{
    Q_OBJECT

private slots:
    void rejectsStartBeforeProjectLoad();
    void ownsProjectRuntimeLifecycle();
};

void PowerCommAppRuntimeServiceTest::rejectsStartBeforeProjectLoad()
{
    PowerCommAppRuntimeService service;
    QCOMPARE(service.state(), static_cast<int>(ProjectRuntimeState::Empty));
    QVERIFY(!service.loaded());
    QVERIFY(!service.start());
    QCOMPARE(service.lastErrorCode(), static_cast<int>(AppErrorCode::InvalidState));
    QVERIFY(!service.lastError().isEmpty());
}

void PowerCommAppRuntimeServiceTest::ownsProjectRuntimeLifecycle()
{
    PowerCommAppRuntimeService service;
    QSignalSpy stateChanged(&service, &PowerCommAppRuntimeService::stateChanged);
    const auto status = service.loadProject(
        validProject(), {}, std::make_shared<FakeEndpointFactory>());
    QVERIFY2(status.isSuccess(), qPrintable(status.error().message));
    QVERIFY(service.loaded());
    QCOMPARE(service.state(), static_cast<int>(ProjectRuntimeState::Ready));

    QVERIFY(service.start());
    QTRY_VERIFY(service.running());
    QCOMPARE(service.state(), static_cast<int>(ProjectRuntimeState::Running));

    QVERIFY(service.stop());
    QTRY_COMPARE(service.state(), static_cast<int>(ProjectRuntimeState::Stopped));
    QVERIFY(!service.running());
    QVERIFY(!stateChanged.isEmpty());
}

QTEST_MAIN(PowerCommAppRuntimeServiceTest)

#include "tstpowercommappruntimeservice.moc"
