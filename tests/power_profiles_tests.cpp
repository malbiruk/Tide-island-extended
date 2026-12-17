#include "SystemServices.h"

#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusMetaType>
#include <QDBusVariant>
#include <QDBusVirtualObject>
#include <QDir>
#include <QFile>
#include <QRegularExpression>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QtTest>

namespace {
const QString kService = QStringLiteral("org.freedesktop.UPower.PowerProfiles");
const QString kPath = QStringLiteral("/org/freedesktop/UPower/PowerProfiles");
const QStringList kAllProfiles = {QStringLiteral("power-saver"), QStringLiteral("balanced"), QStringLiteral("performance")};

// Answers like power-profiles-daemon and tuned-ppd. It is served from the test's own thread,
// so a blocking call from SystemServices would time out instead of passing.
class FakePowerProfiles : public QDBusVirtualObject {
public:
    QStringList profiles;
    QString active;
    QString refusalName;
    QString refusalMessage;

    QString introspect(const QString &) const override { return {}; }

    bool handleMessage(const QDBusMessage &message, const QDBusConnection &bus) override {
        if (message.member() == QLatin1String("GetAll")) {
            QList<QVariantMap> offered;
            for (const QString &profile : profiles)
                offered.append({{QStringLiteral("Profile"), profile}, {QStringLiteral("Driver"), QStringLiteral("fake")}});
            bus.send(message.createReply(QVariantMap{{QStringLiteral("ActiveProfile"), active},
                                                     {QStringLiteral("Profiles"), QVariant::fromValue(offered)}}));
        } else if (message.member() == QLatin1String("Set") && !refusalName.isEmpty()) {
            bus.send(message.createErrorReply(refusalName, refusalMessage));
        } else if (message.member() == QLatin1String("Set")) {
            active = qvariant_cast<QDBusVariant>(message.arguments().value(2)).variant().toString();
            bus.send(message.createReply());
        } else {
            return false;
        }
        return true;
    }
};
}

class PowerProfilesTests : public QObject {
    Q_OBJECT

    QTemporaryDir m_bin;
    QTemporaryDir m_config;
    QDBusConnection m_daemonBus{QString()};
    FakePowerProfiles m_daemon;
    QString m_daemonService;
    QString m_daemonPath;

    void startDaemon(const QString &service, const QString &path, const QStringList &profiles) {
        m_daemon.profiles = profiles;
        m_daemon.active = QStringLiteral("balanced");
        m_daemon.refusalName.clear();
        m_daemonService = service;
        m_daemonPath = path;
        QVERIFY(m_daemonBus.registerService(service));
        QVERIFY(m_daemonBus.registerVirtualObject(path, &m_daemon));
    }

    // tlpStateReady's arguments: available, active profile, output, error.
    static QVariantList state(SystemServices &services, const QString &driver = QStringLiteral("auto")) {
        QSignalSpy ready(&services, &SystemServices::tlpStateReady);
        services.requestPowerProfileState(driver);
        return QTest::qWaitFor([&ready] { return !ready.isEmpty(); }, 5000) ? ready.first() : QVariantList();
    }

    void writeScript(const QString &name, const QByteArray &body) {
        QFile file(m_bin.filePath(name));
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write("#!/bin/sh\n" + body + "\n");
        file.close();
        QVERIFY(file.setPermissions(QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner));
    }

    void writeConfig(const QByteArray &contents) {
        QVERIFY(QDir().mkpath(m_config.filePath(QStringLiteral("flotsam"))));
        QFile file(m_config.filePath(QStringLiteral("flotsam/userconfig.json")));
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write(contents);
    }

    void installTlp() {
        writeScript(QStringLiteral("tlp"), "exit 0");
        writeScript(QStringLiteral("tlp-stat"), "echo 'TLP profile = power-saver'");
    }

private slots:
    void initTestCase() {
        QVERIFY2(!qEnvironmentVariableIsEmpty("DBUS_SESSION_BUS_ADDRESS"), "Run this test through CTest (dbus-run-session).");
        // The private bus stands in for the system bus.
        qputenv("DBUS_SYSTEM_BUS_ADDRESS", qgetenv("DBUS_SESSION_BUS_ADDRESS"));
        // No monitors and no TLP: nothing SystemServices looks for is on PATH.
        QVERIFY(m_bin.isValid());
        qputenv("PATH", m_bin.path().toUtf8());
        QVERIFY(m_config.isValid());
        qputenv("XDG_CONFIG_HOME", m_config.path().toUtf8());
        qDBusRegisterMetaType<QList<QVariantMap>>();
        m_daemonBus = QDBusConnection::connectToBus(qEnvironmentVariable("DBUS_SESSION_BUS_ADDRESS"), QStringLiteral("daemon"));
        QVERIFY(m_daemonBus.isConnected());
    }

    void cleanup() {
        QFile::remove(m_bin.filePath(QStringLiteral("tlp")));
        QFile::remove(m_bin.filePath(QStringLiteral("tlp-stat")));
        if (m_daemonService.isEmpty())
            return;
        m_daemonBus.unregisterObject(m_daemonPath);
        QVERIFY(m_daemonBus.unregisterService(m_daemonService));
        m_daemonService.clear();
    }

    void showsOfferedAndActiveProfiles_data() {
        QTest::addColumn<QString>("service");
        QTest::addColumn<QString>("path");
        QTest::addColumn<QStringList>("profiles");
        QTest::newRow("power-profiles-daemon or tuned-ppd") << kService << kPath << kAllProfiles;
        QTest::newRow("older daemon with only the net.hadess name")
            << QStringLiteral("net.hadess.PowerProfiles") << QStringLiteral("/net/hadess/PowerProfiles") << kAllProfiles;
        QTest::newRow("no performance profile")
            << kService << kPath << QStringList{QStringLiteral("power-saver"), QStringLiteral("balanced")};
    }

    void showsOfferedAndActiveProfiles() {
        QFETCH(QString, service);
        QFETCH(QString, path);
        QFETCH(QStringList, profiles);
        startDaemon(service, path, profiles);

        SystemServices services;
        const QVariantList ready = state(services);
        QCOMPARE(ready.value(0).toBool(), true);
        QCOMPARE(ready.value(1).toString(), QStringLiteral("balanced"));
        QCOMPARE(services.powerProfiles(), profiles);
    }

    void settingAProfileReachesTheService() {
        startDaemon(kService, kPath, kAllProfiles);

        SystemServices services;
        QSignalSpy finished(&services, &SystemServices::tlpSetFinished);
        // The driver name older configs have.
        services.setPowerProfileMode(QStringLiteral("powerprofilesctl"), QStringLiteral("performance"));
        QTRY_VERIFY(!finished.isEmpty());
        QCOMPARE(finished.first().value(0).toBool(), true);
        QCOMPARE(m_daemon.active, QStringLiteral("performance"));
        QCOMPARE(state(services, QStringLiteral("powerprofilesctl")).value(1).toString(), QStringLiteral("performance"));
    }

    void refusalGivesAReadableError_data() {
        QTest::addColumn<QString>("errorName");
        QTest::addColumn<QString>("errorMessage");
        QTest::newRow("tuned-ppd") << QStringLiteral("org.freedesktop.DBus.Python.dbus.exceptions.DBusException")
                                   << QStringLiteral("Unauthorized");
        QTest::newRow("power-profiles-daemon") << QStringLiteral("org.freedesktop.DBus.Error.AccessDenied")
                                               << QStringLiteral("Not Authorized");
    }

    void refusalGivesAReadableError() {
        QFETCH(QString, errorName);
        QFETCH(QString, errorMessage);
        startDaemon(kService, kPath, kAllProfiles);
        m_daemon.refusalName = errorName;
        m_daemon.refusalMessage = errorMessage;

        SystemServices services;
        QSignalSpy finished(&services, &SystemServices::tlpSetFinished);
        services.setPowerProfileMode(QStringLiteral("auto"), QStringLiteral("performance"));
        QTRY_VERIFY(!finished.isEmpty());
        QCOMPARE(finished.first().value(0).toBool(), false);
        QCOMPARE(finished.first().value(3).toString(), QStringLiteral("Not allowed to switch power profiles."));
        QCOMPARE(m_daemon.active, QStringLiteral("balanced"));
    }

    void withoutAServiceSaysWhatToInstall() {
        SystemServices services;
        const QVariantList ready = state(services);
        QCOMPARE(ready.value(0).toBool(), false);
        QCOMPARE(ready.value(3).toString(),
                 QStringLiteral("No power profile service found (install power-profiles-daemon, tuned-ppd or tlp)."));
        QVERIFY(services.powerProfiles().isEmpty());
    }

    void autoUsesTlpWithoutAService() {
        installTlp();
        writeConfig(R"({"tlpPermissionMode": "ask"})");

        SystemServices services;
        const QVariantList ready = state(services);
        QCOMPARE(ready.value(0).toBool(), true);
        QCOMPARE(ready.value(1).toString(), QStringLiteral("power-saver"));
        QCOMPARE(services.powerProfiles(), kAllProfiles);
    }

    void autoOffersNoTlpModesWhenTheyAreDisabled() {
        installTlp();
        writeConfig(R"({"tlpPermissionMode": "skip"})");

        SystemServices services;
        const QVariantList ready = state(services);
        QCOMPARE(ready.value(0).toBool(), false);
        QCOMPARE(ready.value(3).toString(), QStringLiteral("TLP power modes are off in settings."));
        QVERIFY(services.powerProfiles().isEmpty());
    }

    // A service the bus knows but cannot start, like a masked power-profiles-daemon.
    void autoUsesTlpWhenTheServiceDoesNotStart() {
        const QString serviceDir = qEnvironmentVariable("XDG_DATA_HOME") + QStringLiteral("/dbus-1/services");
        QVERIFY2(!qEnvironmentVariableIsEmpty("XDG_DATA_HOME"), "Run this test through CTest.");
        QVERIFY(QDir().mkpath(serviceDir));
        QFile service(serviceDir + QStringLiteral("/power-profiles.service"));
        QVERIFY(service.open(QIODevice::WriteOnly));
        service.write("[D-BUS Service]\nName=" + kService.toUtf8() + "\nExec=/bin/false\n");
        service.close();
        const auto reloadBus = [] {
            QDBusConnection::sessionBus().call(QDBusMessage::createMethodCall(
                QStringLiteral("org.freedesktop.DBus"), QStringLiteral("/org/freedesktop/DBus"),
                QStringLiteral("org.freedesktop.DBus"), QStringLiteral("ReloadConfig")));
        };
        reloadBus();
        const auto removeService = qScopeGuard([&] {
            service.remove();
            reloadBus();
        });
        installTlp();
        writeScript(QStringLiteral("tlp"), R"(echo "$@" > "$0.args")");
        writeScript(QStringLiteral("pkexec"), R"(exec "$@")");
        writeConfig(R"({"tlpPermissionMode": "ask"})");

        SystemServices services;
        QCOMPARE(state(services).value(1).toString(), QStringLiteral("power-saver"));
        QSignalSpy finished(&services, &SystemServices::tlpSetFinished);
        services.setPowerProfileMode(QStringLiteral("auto"), QStringLiteral("performance"));
        QTRY_VERIFY(!finished.isEmpty());
        QFile args(m_bin.filePath(QStringLiteral("tlp.args")));
        QVERIFY(args.open(QIODevice::ReadOnly));
        QCOMPARE(args.readAll().trimmed(), QByteArray("performance"));
    }

    // Once pkexec runs tlp as root, canceling cannot stop it: the mode is read when the command
    // really ends, and what it set shows.
    void aCanceledTlpChangeIsReadWhenItEnds() {
        installTlp();
        writeScript(QStringLiteral("tlp-stat"), R"(read -r mode < "$0.mode" 2>/dev/null || mode=power-saver; echo "TLP profile = $mode")");
        // Has changed the mode when the cancel comes. (PATH has only the fakes.)
        writeScript(QStringLiteral("tlp"), R"(echo "$1" > "$0-stat.mode"; : > "$0.started"; exec /bin/sleep 10)");
        writeScript(QStringLiteral("pkexec"), R"(exec "$@")");
        writeConfig(R"({"tlpPermissionMode": "ask"})");
        const auto removeFiles = qScopeGuard([this] {
            QFile::remove(m_bin.filePath(QStringLiteral("tlp-stat.mode")));
            QFile::remove(m_bin.filePath(QStringLiteral("tlp.started")));
        });

        SystemServices services;
        QCOMPARE(state(services, QStringLiteral("tlp")).value(1).toString(), QStringLiteral("power-saver"));
        QSignalSpy ready(&services, &SystemServices::tlpStateReady);
        services.setPowerProfileMode(QStringLiteral("tlp"), QStringLiteral("performance"));
        QTRY_VERIFY(QFile::exists(m_bin.filePath(QStringLiteral("tlp.started"))));
        QVERIFY(services.cancelPowerProfileApply());
        QTRY_COMPARE_WITH_TIMEOUT(ready.isEmpty() ? QString() : ready.last().value(1).toString(),
                                  QStringLiteral("performance"), 1500);
    }

    // As when the shell quits right after the cancel: ~QProcess ends the command and emits finished.
    void aCanceledTlpChangeIsNotReadByADestroyedObject() {
        installTlp();
        writeScript(QStringLiteral("tlp"), R"(: > "$0.started"; exec /bin/sleep 10)");
        writeScript(QStringLiteral("pkexec"), R"(exec "$@")");
        writeConfig(R"({"tlpPermissionMode": "ask"})");
        const auto removeFile = qScopeGuard([this] { QFile::remove(m_bin.filePath(QStringLiteral("tlp.started"))); });
        // QProcess's warning about the read it would start.
        QTest::failOnWarning(QRegularExpression(QStringLiteral("tlp-stat")));

        SystemServices services;
        services.setPowerProfileMode(QStringLiteral("tlp"), QStringLiteral("performance"));
        QTRY_VERIFY(QFile::exists(m_bin.filePath(QStringLiteral("tlp.started"))));
        QVERIFY(services.cancelPowerProfileApply());
    }
};

QTEST_GUILESS_MAIN(PowerProfilesTests)

#include "power_profiles_tests.moc"
