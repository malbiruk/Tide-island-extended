#include "backend.hpp"

#include <QDBusConnection>
#include <QDBusMessage>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

namespace {
bool writeTextFile(const QString &path, const QByteArray &contents, QFileDevice::Permissions permissions = {})
{
    QFileInfo info(path);
    if (!QDir().mkpath(info.absolutePath()))
        return false;

    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text))
        return false;
    file.write(contents);
    file.close();

    if (permissions != QFileDevice::Permissions{})
        return file.setPermissions(permissions);
    return true;
}

QString readTextFile(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
        return QString();
    return QString::fromUtf8(file.readAll());
}
}

class ConfigAppTests : public QObject {
    Q_OBJECT

private slots:
    void initTestCase();
    void configAppColorSchemePersists();
    void powerProfileDetectionResolvesCorrectly();
    void saveWritesOnlyChangedKeysOverCurrentFile();
    void saveRefusesToOverwriteInvalidConfig();
    void followsChangesToTheFile();
    void saveKeepsAnOwnerOnlyFileOwnerOnly();
};

void ConfigAppTests::initTestCase()
{
    QVERIFY2(!qEnvironmentVariableIsEmpty("DBUS_SESSION_BUS_ADDRESS"), "Run this test through CTest (dbus-run-session).");
    // The private bus stands in for the system bus.
    qputenv("DBUS_SYSTEM_BUS_ADDRESS", qgetenv("DBUS_SESSION_BUS_ADDRESS"));
}

void ConfigAppTests::configAppColorSchemePersists()
{
    QTemporaryDir configHome;
    QVERIFY(configHome.isValid());
    qputenv("XDG_CONFIG_HOME", configHome.path().toLocal8Bit());

    Backend backend;
    QCOMPARE(backend.colorScheme(), QStringLiteral("light"));
    backend.setColorScheme(QStringLiteral("dark"));
    QCOMPARE(backend.colorScheme(), QStringLiteral("dark"));

    Backend reloaded;
    QCOMPARE(reloaded.colorScheme(), QStringLiteral("dark"));
    reloaded.setColorScheme(QStringLiteral("unsupported"));
    QCOMPARE(reloaded.colorScheme(), QStringLiteral("light"));
}

void ConfigAppTests::powerProfileDetectionResolvesCorrectly()
{
    QTemporaryDir fakeBin;
    QVERIFY(fakeBin.isValid());

    const QByteArray originalPath = qgetenv("PATH");
    qputenv("PATH", fakeBin.path().toLocal8Bit());

    const auto detected = [] {
        Backend backend;
        QSignalSpy lookedUp(&backend, &Backend::hasPowerProfilesChanged);
        if (!lookedUp.wait(5000))
            return QStringLiteral("no answer");
        return backend.detectedPowerProfileDriver();
    };
    QCOMPARE(detected(), QStringLiteral("none"));

    // power-profiles-daemon or tuned-ppd running.
    QDBusConnection bus = QDBusConnection::systemBus();
    QVERIFY(bus.registerService(QStringLiteral("org.freedesktop.UPower.PowerProfiles")));
    QCOMPARE(detected(), QStringLiteral("powerprofilesctl"));
    QVERIFY(bus.unregisterService(QStringLiteral("org.freedesktop.UPower.PowerProfiles")));

    // Not running, but the bus can start it (here an older daemon's name).
    const QString serviceFile = qEnvironmentVariable("XDG_DATA_HOME") + QStringLiteral("/dbus-1/services/net.hadess.PowerProfiles.service");
    const auto reloadBus = [&bus] {
        return bus.call(QDBusMessage::createMethodCall(QStringLiteral("org.freedesktop.DBus"), QStringLiteral("/org/freedesktop/DBus"),
                                                       QStringLiteral("org.freedesktop.DBus"), QStringLiteral("ReloadConfig")))
                   .type() == QDBusMessage::ReplyMessage;
    };
    QVERIFY(writeTextFile(serviceFile, "[D-BUS Service]\nName=net.hadess.PowerProfiles\nExec=/bin/false\n"));
    QVERIFY(reloadBus());
    QCOMPARE(detected(), QStringLiteral("powerprofilesctl"));
    QVERIFY(QFile::remove(serviceFile));
    QVERIFY(reloadBus());

    const QString fakeTlp = fakeBin.path() + QStringLiteral("/tlp");
    QVERIFY(writeTextFile(fakeTlp, "#!/bin/sh\nexit 0\n", QFileDevice::ReadOwner | QFileDevice::WriteOwner | QFileDevice::ExeOwner));
    QCOMPARE(detected(), QStringLiteral("tlp"));

    qputenv("PATH", originalPath);
}

void ConfigAppTests::saveWritesOnlyChangedKeysOverCurrentFile()
{
    QTemporaryDir configHome;
    QVERIFY(configHome.isValid());
    qputenv("XDG_CONFIG_HOME", configHome.path().toLocal8Bit());

    const QString configPath = configHome.path() + QStringLiteral("/tide-island/userconfig.json");
    QVERIFY(writeTextFile(configPath,
        "{ \"doNotDisturb\": false, \"islandWidth\": 140, \"avatarPath\": \"/a.png\" }\n"));

    Backend backend;
    QCOMPARE(backend.userConfig().value(QStringLiteral("doNotDisturb")).toBool(), false);

    // The shell changes the file after the app has loaded it.
    QVERIFY(writeTextFile(configPath,
        "// toggled from the island\n"
        "{ \"doNotDisturb\": true, \"islandWidth\": 140, \"avatarPath\": \"/a.png\" }\n"));

    QVariantMap changes;
    changes.insert(QStringLiteral("islandWidth"), 200);
    QVERIFY(backend.save(changes, {QStringLiteral("avatarPath")}));

    const QJsonObject saved = QJsonDocument::fromJson(readTextFile(configPath).toUtf8()).object();
    QCOMPARE(saved.value(QStringLiteral("doNotDisturb")).toBool(), true);
    QCOMPARE(saved.value(QStringLiteral("islandWidth")).toInt(), 200);
    QVERIFY(!saved.contains(QStringLiteral("avatarPath")));
    QCOMPARE(backend.userConfig().value(QStringLiteral("doNotDisturb")).toBool(), true);
    QVERIFY(backend.errorString().isEmpty());
}

void ConfigAppTests::saveRefusesToOverwriteInvalidConfig()
{
    QTemporaryDir configHome;
    QVERIFY(configHome.isValid());
    qputenv("XDG_CONFIG_HOME", configHome.path().toLocal8Bit());

    const QString configPath = configHome.path() + QStringLiteral("/tide-island/userconfig.json");
    const QByteArray broken = "{ \"doNotDisturb\": true,\n";
    QVERIFY(writeTextFile(configPath, broken));

    Backend backend;
    QVERIFY(!backend.errorString().isEmpty());

    QVariantMap changes;
    changes.insert(QStringLiteral("islandWidth"), 200);
    QVERIFY(!backend.save(changes));
    QCOMPARE(readTextFile(configPath), QString::fromUtf8(broken));
    QVERIFY(!backend.errorString().isEmpty());
}

void ConfigAppTests::followsChangesToTheFile()
{
    QTemporaryDir configHome;
    QVERIFY(configHome.isValid());
    qputenv("XDG_CONFIG_HOME", configHome.path().toLocal8Bit());

    const QString configPath = configHome.path() + QStringLiteral("/tide-island/userconfig.json");
    QVERIFY(writeTextFile(configPath, "{ \"doNotDisturb\": false }\n"));
    Backend backend;
    QCOMPARE(backend.userConfig().value(QStringLiteral("doNotDisturb")).toBool(), false);

    QVERIFY(writeTextFile(configPath, "{ \"doNotDisturb\": true }\n"));
    QTRY_COMPARE(backend.userConfig().value(QStringLiteral("doNotDisturb")).toBool(), true);

    // Replaced atomically, the way the shell saves it.
    QSaveFile replacement(configPath);
    QVERIFY(replacement.open(QIODevice::WriteOnly));
    replacement.write("{ \"doNotDisturb\": false }\n");
    QVERIFY(replacement.commit());
    QTRY_COMPARE(backend.userConfig().value(QStringLiteral("doNotDisturb")).toBool(), false);

    QVERIFY(writeTextFile(configPath, "{ \"doNotDisturb\": true }\n"));
    QTRY_COMPARE(backend.userConfig().value(QStringLiteral("doNotDisturb")).toBool(), true);
}

void ConfigAppTests::saveKeepsAnOwnerOnlyFileOwnerOnly()
{
    QTemporaryDir configHome;
    QVERIFY(configHome.isValid());
    qputenv("XDG_CONFIG_HOME", configHome.path().toLocal8Bit());

    const QString configPath = configHome.path() + QStringLiteral("/tide-island/userconfig.json");
    QVERIFY(writeTextFile(configPath, "{}\n", QFileDevice::ReadOwner | QFileDevice::WriteOwner));

    Backend backend;
    QVariantMap changes;
    changes.insert(QStringLiteral("doNotDisturb"), true);
    QVERIFY(backend.save(changes));

    const QFileDevice::Permissions permissions = QFile::permissions(configPath);
    QVERIFY(permissions & QFileDevice::ReadOwner);
    QVERIFY(!(permissions & (QFileDevice::ReadGroup | QFileDevice::ReadOther
                             | QFileDevice::WriteGroup | QFileDevice::WriteOther)));
}

QTEST_GUILESS_MAIN(ConfigAppTests)

#include "config_app_tests.moc"
