#include <QDir>
#include <QProcess>
#include <QScopeGuard>
#include <QTest>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QFile>
#include <sys/statvfs.h>
#include <unistd.h>
#include "SystemGlanceBackend.h"

class SystemGlanceTests : public QObject {
    Q_OBJECT

    QTemporaryDir m_tempConfigDir;
    QByteArray m_origXdgConfig;

private slots:
    void initTestCase() {
        m_origXdgConfig = qgetenv("XDG_CONFIG_HOME");
        QVERIFY(m_tempConfigDir.isValid());
        qputenv("XDG_CONFIG_HOME", m_tempConfigDir.path().toLocal8Bit());

        // The real checkupdates uses the network.
        const QString bin = m_tempConfigDir.filePath(QStringLiteral("bin"));
        QVERIFY(QDir().mkpath(bin));
        QFile fake(bin + QStringLiteral("/checkupdates"));
        QVERIFY(fake.open(QIODevice::WriteOnly));
        fake.write("#!/bin/sh\n[ \"$1\" != wait ] || read -r line\necho 'linux 6.17-1 -> 6.18-1'\necho 'qt6-base 6.10.1-1 -> 6.10.2-1'\n");
        fake.close();
        QVERIFY(fake.setPermissions(QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner));
        qputenv("PATH", bin.toLocal8Bit() + ':' + qgetenv("PATH"));
    }

    void cleanupTestCase() {
        if (!m_origXdgConfig.isEmpty()) {
            qputenv("XDG_CONFIG_HOME", m_origXdgConfig);
        } else {
            qunsetenv("XDG_CONFIG_HOME");
        }
    }

    void subvolumesOfOnePoolAreOneFilesystem() {
        struct statvfs root = {};
        root.f_fsid = 0x1111;
        root.f_blocks = 1000;
        root.f_bfree = 300;
        root.f_bavail = 200;
        struct statvfs home = root;
        home.f_fsid = 0x1112; // another subvolume: another id, the same counters
        QVERIFY(SystemGlanceBackend::sameFilesystem(root, home));

        home.f_bfree = 299; // another disk
        QVERIFY(!SystemGlanceBackend::sameFilesystem(root, home));

        home.f_fsid = root.f_fsid; // the same id
        QVERIFY(SystemGlanceBackend::sameFilesystem(root, home));
    }

    void testFormattingHelpers() {
        // Speed formatting
        QCOMPARE(SystemGlanceBackend::formatSpeed(0), QStringLiteral("0 B/s"));
        QCOMPARE(SystemGlanceBackend::formatSpeed(512), QStringLiteral("512 B/s"));
        QCOMPARE(SystemGlanceBackend::formatSpeed(1024), QStringLiteral("1.0 KB/s"));
        QCOMPARE(SystemGlanceBackend::formatSpeed(1536), QStringLiteral("1.5 KB/s"));
        QCOMPARE(SystemGlanceBackend::formatSpeed(1024 * 1024), QStringLiteral("1.0 MB/s"));
        QCOMPARE(SystemGlanceBackend::formatSpeed(5.5 * 1024 * 1024), QStringLiteral("5.5 MB/s"));
        QCOMPARE(SystemGlanceBackend::formatSpeed(2.5 * 1024 * 1024 * 1024.0), QStringLiteral("2.50 GB/s"));

        // Uptime formatting
        QCOMPARE(SystemGlanceBackend::formatUptime(45), QStringLiteral("0m"));
        QCOMPARE(SystemGlanceBackend::formatUptime(120), QStringLiteral("2m"));
        QCOMPARE(SystemGlanceBackend::formatUptime(3600), QStringLiteral("1h 0m"));
        QCOMPARE(SystemGlanceBackend::formatUptime(3665), QStringLiteral("1h 1m"));
        QCOMPARE(SystemGlanceBackend::formatUptime(90000), QStringLiteral("1d 1h"));
    }

    void testOnDemandLifecycle() {
        SystemGlanceBackend glance;

        // Initially inactive, 0 timer activity
        QVERIFY(!glance.isActive());

        QSignalSpy activeSpy(&glance, &SystemGlanceBackend::activeChanged);
        QSignalSpy statsSpy(&glance, &SystemGlanceBackend::statsUpdated);

        // Activating glance starts sampling
        glance.setActive(true);
        QVERIFY(glance.isActive());
        QCOMPARE(activeSpy.count(), 1);
        QVERIFY(statsSpy.count() >= 1);

        // Verify metrics are populated
        QVERIFY(glance.memoryTotalGb() > 0.0);
        QVERIFY(glance.memoryUsagePercent() >= 0.0 && glance.memoryUsagePercent() <= 100.0);
        QVERIFY(!glance.memoryText().isEmpty());
        QVERIFY(glance.diskTotalGb() > 0.0);
        QVERIFY(!glance.diskText().isEmpty());
        QVERIFY(!glance.userName().isEmpty());
        QVERIFY(!glance.hostName().isEmpty());

        // Home disk is only reported when home is on a different filesystem than "/"
        if (glance.homeDiskAvailable()) {
            QVERIFY(!glance.homeDiskText().isEmpty());
            QVERIFY(glance.homeDiskUsagePercent() >= 0.0 && glance.homeDiskUsagePercent() <= 100.0);
        }

        // Deactivating glance stops sampling
        glance.setActive(false);
        QVERIFY(!glance.isActive());
        QCOMPARE(activeSpy.count(), 2);
    }

    void testRefreshNow() {
        SystemGlanceBackend glance;
        QSignalSpy statsSpy(&glance, &SystemGlanceBackend::statsUpdated);

        glance.refreshNow();
        QCOMPARE(statsSpy.count(), 1);
        QVERIFY(glance.cpuUsage() >= 0.0 && glance.cpuUsage() <= 100.0);
        QVERIFY(!glance.downloadSpeedText().isEmpty());
        QVERIFY(!glance.uploadSpeedText().isEmpty());
    }

    // The avatar is saved by UserConfig; the glance follows userconfig.json, comments and all.
    void avatarFollowsTheConfigFile() {
        SystemGlanceBackend glance;

        const QString testPath = m_tempConfigDir.filePath(QStringLiteral("test_avatar.png"));
        QFile file(testPath);
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write("dummy avatar data");
        file.close();

        QFile config(m_tempConfigDir.filePath(QStringLiteral("flotsam/userconfig.json")));
        QVERIFY(config.open(QIODevice::WriteOnly));
        config.write("// set from the glance\n{ \"avatarPath\": \"" + testPath.toUtf8() + "\" }\n");
        config.close();

        QTRY_COMPARE(glance.avatarPath(), QStringLiteral("file://") + testPath);
    }

    void testKernelAndBatteryTelemetry() {
        SystemGlanceBackend glance;
        QVERIFY(!glance.kernelRelease().isEmpty());

        glance.refreshNow();

        if (glance.hasBattery()) {
            QVERIFY(glance.batteryCapacity() >= 0 && glance.batteryCapacity() <= 100);
            QVERIFY(!glance.batteryStatus().isEmpty());
            QVERIFY(!glance.batteryRateText().isEmpty());
            QVERIFY(glance.batteryHealthPercent() >= 0 && glance.batteryHealthPercent() <= 100);
        }
    }

    void testSwapAndUpdates() {
        SystemGlanceBackend glance;
        glance.refreshNow();

        if (glance.hasSwap()) {
            QVERIFY(glance.swapTotalGb() > 0.0);
            QVERIFY(glance.swapUsagePercent() >= 0.0 && glance.swapUsagePercent() <= 100.0);
            QVERIFY(!glance.swapText().isEmpty());
        }

        glance.checkUpdatesAsync();
        QVERIFY(glance.checkingUpdates());
        QTRY_VERIFY(!glance.checkingUpdates());
        QCOMPARE(glance.pendingUpdatesCount(), 2);
    }

    // On Debian another pacman, the game, is in PATH.
    void testOnlyTheSystemsPacmanIsStarted() {
        const auto restorePath = qScopeGuard([path = qgetenv("PATH")] { qputenv("PATH", path); });
        QTemporaryDir games;
        QVERIFY(games.isValid());
        QFile game(games.filePath(QStringLiteral("pacman")));
        QVERIFY(game.open(QIODevice::WriteOnly));
        game.write("#!/bin/sh\n: > \"$0.started\"\n");
        game.close();
        QVERIFY(game.setPermissions(QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner));
        qputenv("PATH", games.path().toLocal8Bit());

        SystemGlanceBackend glance;
        glance.checkUpdatesAsync(true);
        QTRY_VERIFY(!glance.checkingUpdates());
        QVERIFY(!QFile::exists(games.filePath(QStringLiteral("pacman.started"))));
    }

    // The lock that a killed checkupdates left goes, but not the one of another that still runs.
    void testCheckupdatesLock() {
        qputenv("TMPDIR", m_tempConfigDir.path().toLocal8Bit());
        const QString folder = m_tempConfigDir.filePath(QStringLiteral("checkup-db-%1").arg(getuid()));
        QVERIFY(QDir().mkpath(folder));
        QFile lock(folder + QStringLiteral("/db.lck"));
        QVERIFY(lock.open(QIODevice::WriteOnly));
        SystemGlanceBackend glance;

        QProcess other;
        other.start(QStringLiteral("checkupdates"), {QStringLiteral("wait")});
        QVERIFY(other.waitForStarted());
        glance.checkUpdatesAsync(true);
        QVERIFY(lock.exists());
        QTRY_VERIFY(!glance.checkingUpdates());

        other.closeWriteChannel();
        QVERIFY(other.waitForFinished());
        glance.checkUpdatesAsync(true);
        QVERIFY(!lock.exists());
        QTRY_VERIFY(!glance.checkingUpdates());
    }
};

QTEST_MAIN(SystemGlanceTests)
#include "system_glance_tests.moc"
