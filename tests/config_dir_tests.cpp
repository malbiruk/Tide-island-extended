#include "../common/ConfigDir.h"

#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QTemporaryDir>
#include <QtTest>

#include <atomic>
#include <memory>
#include <thread>
#include <vector>

#include <sys/stat.h>

namespace {
// Invented, shaped like a long-used config: 44 keys of every kind the settings have.
const QByteArray kFullConfig = R"json({
    "bodyFontSize": 15,
    "clockFormat": "hh:mm",
    "colorPaletteEnabled": false,
    "doNotDisturb": false,
    "dynamicBatteryColorEnabled": true,
    "dynamicIslandLeftSwipeItems": ["player", "weather"],
    "dynamicIslandMiddleAction": "none",
    "dynamicIslandMiddleButton": 4,
    "dynamicIslandPrimaryAction": "control_center",
    "dynamicIslandPrimaryButton": 1,
    "dynamicIslandSecondaryAction": "clipboard",
    "dynamicIslandSecondaryButton": 2,
    "heroFontFamily": "Serif",
    "hoverExpandAction": 0,
    "iconFontFamily": "Symbols Nerd Font",
    "iconFontSize": 17,
    "idleInhibitCommand": "systemd-inhibit --what=idle sleep infinity",
    "islandAboveFullscreen": false,
    "islandAutoHideEnabled": false,
    "islandAutoHideKeepActivities": true,
    "islandBackgroundOpacity": 80,
    "islandBatteryMode": "threshold",
    "islandBatteryThreshold": 25,
    "islandBlurEnabled": true,
    "islandEdge": "top",
    "islandExclusiveZone": 40,
    "islandHeight": 36,
    "islandOutputs": ["DP-1"],
    "islandPositionX": 50,
    "islandShowWorkspaceOnAutoHide": true,
    "islandStyle": "pill",
    "islandTopMargin": 6,
    "islandWidth": 220,
    "lockCommand": "~/bin/lock --fade",
    "lockscreenEnabled": false,
    "notificationTimeout": 7,
    "powerProfileDriver": "auto",
    "privacyCameraBubbleEnabled": true,
    "privacyMicBubbleEnabled": false,
    "textFontFamily": "Sans Serif",
    "timeFontFamily": "Monospace",
    "titleFontSize": 19,
    "weatherEnabled": false,
    "weatherLocation": "Sometown"
}
)json";

const QByteArray kWithPassword = R"json({ "islandWidth": 300, "tlpSudoPassword": "hunter2" })json";

bool writeFile(const QString &path, const QByteArray &contents)
{
    QFile file(path);
    return QDir().mkpath(QFileInfo(path).absolutePath()) && file.open(QIODevice::WriteOnly)
        && file.write(contents) == contents.size();
}

QByteArray readFile(const QString &path)
{
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
}

QJsonObject readJson(const QString &path)
{
    return QJsonDocument::fromJson(readFile(path)).object();
}

int mode(const QString &path)
{
    struct stat status {};
    return ::stat(QFile::encodeName(path).constData(), &status) == 0 ? int(status.st_mode & 0777) : -1;
}

QStringList entries(const QString &dir)
{
    return QDir(dir).entryList(QDir::AllEntries | QDir::Hidden | QDir::System | QDir::NoDotAndDotDot, QDir::Name);
}

QJsonObject record(bool linked, const QString &password)
{
    return {{QStringLiteral("linked"), linked}, {QStringLiteral("password"), password}};
}

const QJsonObject kMovedPasswordConfig{{QStringLiteral("islandWidth"), 300}, {QStringLiteral("lyricsEnabled"), true},
                                       {QStringLiteral("weatherEnabled"), true}, {QStringLiteral("islandAutoHideEnabled"), true}};
}

class ConfigDirTests : public QObject {
    Q_OBJECT

    std::unique_ptr<QTemporaryDir> m_home;

    QString config() const { return m_home->path() + QStringLiteral("/.config"); }
    QString oldDir() const { return config() + QStringLiteral("/tide-island"); }
    QString newDir() const { return config() + QStringLiteral("/flotsam"); }

private slots:
    void init()
    {
        m_home = std::make_unique<QTemporaryDir>();
        QVERIFY(m_home->isValid());
        QVERIFY(QDir().mkpath(config()));
        qputenv("HOME", m_home->path().toLocal8Bit());
        qputenv("XDG_CONFIG_HOME", config().toLocal8Bit());
        QTest::failOnWarning(QRegularExpression(QStringLiteral(".*")));
    }

    void keepsEveryKeyAndValue()
    {
        QVERIFY(writeFile(oldDir() + QStringLiteral("/userconfig.json"), kFullConfig));
        QJsonObject expected = QJsonDocument::fromJson(kFullConfig).object();
        QCOMPARE(expected.size(), 44);

        QCOMPARE(ConfigDir::path(), newDir());

        // Lyrics were always on in Tide Island; weather and auto-hide keep the values they have.
        expected.insert(QStringLiteral("lyricsEnabled"), true);
        QCOMPARE(readJson(newDir() + QStringLiteral("/userconfig.json")), expected);
        QCOMPARE(readFile(oldDir() + QStringLiteral("/userconfig.json")), kFullConfig);
        QCOMPARE(readJson(newDir() + QStringLiteral("/updated.json")), record(false, QStringLiteral("none")));
    }

    void linkedFilesBecomePlainFilesAndThePasswordGoesFromBoth()
    {
        const QString dotfiles = m_home->path() + QStringLiteral("/dotfiles");
        QVERIFY(writeFile(dotfiles + QStringLiteral("/userconfig.json"), kWithPassword));
        QCOMPARE(::chmod(QFile::encodeName(dotfiles + QStringLiteral("/userconfig.json")).constData(), 0600), 0);
        QVERIFY(writeFile(dotfiles + QStringLiteral("/colors.json"), R"({"primary": "#ffffff"})"));
        QVERIFY(QDir().mkpath(oldDir()));
        for (const QString name : {QStringLiteral("userconfig.json"), QStringLiteral("colors.json")})
            QVERIFY(QFile::link(dotfiles + QLatin1Char('/') + name, oldDir() + QLatin1Char('/') + name));

        ConfigDir::path();

        for (const QString name : {QStringLiteral("userconfig.json"), QStringLiteral("colors.json")}) {
            QVERIFY(!QFileInfo(newDir() + QLatin1Char('/') + name).isSymLink());
            QVERIFY(QFileInfo(oldDir() + QLatin1Char('/') + name).isSymLink());
        }
        QCOMPARE(readFile(newDir() + QStringLiteral("/colors.json")), readFile(dotfiles + QStringLiteral("/colors.json")));
        QCOMPARE(readJson(newDir() + QStringLiteral("/userconfig.json")), kMovedPasswordConfig);
        QCOMPARE(mode(newDir() + QStringLiteral("/userconfig.json")), 0600);
        // The linked file lost the password and nothing else.
        QCOMPARE(readJson(dotfiles + QStringLiteral("/userconfig.json")), (QJsonObject{{QStringLiteral("islandWidth"), 300}}));
        QCOMPARE(mode(dotfiles + QStringLiteral("/userconfig.json")), 0600);
        for (const QString &file : {newDir() + QStringLiteral("/userconfig.json"), dotfiles + QStringLiteral("/userconfig.json"),
                                    newDir() + QStringLiteral("/updated.json")})
            QVERIFY2(!readFile(file).contains("hunter2"), qPrintable(file));

        // Read until the shell has shown it, then removed; once the password notice was shown, it
        // says no more about the password.
        QCOMPARE(ConfigDir::readUpdateRecord(), record(true, QStringLiteral("deleted")).toVariantMap());
        QCOMPARE(ConfigDir::readUpdateRecord(), record(true, QStringLiteral("deleted")).toVariantMap());
        ConfigDir::markPasswordNoticeShown();
        QCOMPARE(ConfigDir::readUpdateRecord(), record(true, QStringLiteral("none")).toVariantMap());
        ConfigDir::removeUpdateRecord();
        QCOMPARE(ConfigDir::readUpdateRecord(), QVariantMap());
    }

    void anOldFolderThatIsALinkStaysOne()
    {
        const QString dotfiles = m_home->path() + QStringLiteral("/dotfiles/tide-island");
        QVERIFY(writeFile(dotfiles + QStringLiteral("/userconfig.json"), kWithPassword));
        QVERIFY(QFile::link(dotfiles, oldDir()));

        ConfigDir::path();

        QVERIFY(!QFileInfo(newDir()).isSymLink());
        QCOMPARE(readJson(newDir() + QStringLiteral("/userconfig.json")), kMovedPasswordConfig);
        QVERIFY(QFileInfo(oldDir()).isSymLink());
        QCOMPARE(readJson(dotfiles + QStringLiteral("/userconfig.json")), (QJsonObject{{QStringLiteral("islandWidth"), 300}}));
        QCOMPARE(readJson(newDir() + QStringLiteral("/updated.json")), record(true, QStringLiteral("deleted")));
    }

    void anEmptyPasswordIsNone()
    {
        const QByteArray empty = R"json({ "islandWidth": 300, "tlpSudoPassword": "" })json";
        QVERIFY(writeFile(oldDir() + QStringLiteral("/userconfig.json"), empty));

        ConfigDir::path();

        QCOMPARE(readJson(newDir() + QStringLiteral("/userconfig.json")), kMovedPasswordConfig);
        QCOMPARE(readJson(newDir() + QStringLiteral("/updated.json")), record(false, QStringLiteral("none")));
    }

    void aTrailingSlashInXdgConfigHome()
    {
        QVERIFY(writeFile(oldDir() + QStringLiteral("/userconfig.json"), QJsonDocument(QJsonObject{
            {QStringLiteral("avatarPath"), oldDir() + QStringLiteral("/me.png")}}).toJson()));
        qputenv("XDG_CONFIG_HOME", (config() + QLatin1Char('/')).toLocal8Bit());

        QCOMPARE(ConfigDir::path(), newDir());
        QCOMPARE(readJson(newDir() + QStringLiteral("/userconfig.json")).value(QStringLiteral("avatarPath")).toString(),
                 newDir() + QStringLiteral("/me.png"));
    }

    void configsWithoutKeysKeepTideIslandsDefaults_data()
    {
        QTest::addColumn<QByteArray>("contents");
        QTest::addColumn<bool>("exists");
        QTest::newRow("{}") << QByteArray("{}") << true;
        QTest::newRow("empty file") << QByteArray() << true;
        QTest::newRow("no file") << QByteArray() << false;
    }

    void configsWithoutKeysKeepTideIslandsDefaults()
    {
        QFETCH(QByteArray, contents);
        QFETCH(bool, exists);
        QVERIFY(writeFile(oldDir() + QStringLiteral("/colors.json"), "{}"));
        if (exists)
            QVERIFY(writeFile(oldDir() + QStringLiteral("/userconfig.json"), contents));

        ConfigDir::path();

        QCOMPARE(readJson(newDir() + QStringLiteral("/userconfig.json")),
                 (QJsonObject{{QStringLiteral("lyricsEnabled"), true}, {QStringLiteral("weatherEnabled"), true},
                              {QStringLiteral("islandAutoHideEnabled"), true}}));
        QCOMPARE(readJson(newDir() + QStringLiteral("/updated.json")), record(false, QStringLiteral("none")));
    }

    void invalidConfigIsCopiedAsItIs()
    {
        const QByteArray broken = R"json({ "tlpSudoPassword": "hunter2", "islandWidth": )json";
        QVERIFY(writeFile(oldDir() + QStringLiteral("/userconfig.json"), broken));

        ConfigDir::path();

        QCOMPARE(readFile(newDir() + QStringLiteral("/userconfig.json")), broken);
        QCOMPARE(readFile(oldDir() + QStringLiteral("/userconfig.json")), broken);
        QCOMPARE(readJson(newDir() + QStringLiteral("/updated.json")), record(false, QStringLiteral("remains")));
    }

    void onlyRegularFilesAreCopied()
    {
        QVERIFY(writeFile(oldDir() + QStringLiteral("/notes/calendar-notes.json"), "{}"));
        QCOMPARE(::chmod(QFile::encodeName(oldDir() + QStringLiteral("/notes/calendar-notes.json")).constData(), 0600), 0);
        QVERIFY(writeFile(oldDir() + QStringLiteral("/colors.json~"), "{}"));
        QVERIFY(writeFile(oldDir() + QStringLiteral("/.hidden"), "x"));
        QVERIFY(writeFile(oldDir() + QStringLiteral("/.git/HEAD"), "x"));
        QCOMPARE(::mkfifo(QFile::encodeName(oldDir() + QStringLiteral("/pipe")).constData(), 0600), 0);
        QVERIFY(QFile::link(oldDir() + QStringLiteral("/pipe"), oldDir() + QStringLiteral("/pipe-link")));

        ConfigDir::path();

        QCOMPARE(entries(newDir()), (QStringList{QStringLiteral("notes"), QStringLiteral("updated.json"), QStringLiteral("userconfig.json")}));
        QCOMPARE(readFile(newDir() + QStringLiteral("/notes/calendar-notes.json")), QByteArray("{}"));
        QCOMPARE(mode(newDir() + QStringLiteral("/notes/calendar-notes.json")), 0600);
    }

    void pathsIntoTheOldFolderMoveAlong()
    {
        QVERIFY(writeFile(oldDir() + QStringLiteral("/me.png"), "png"));
        QVERIFY(writeFile(oldDir() + QStringLiteral("/userconfig.json"), QJsonDocument(QJsonObject{
            {QStringLiteral("avatarPath"), oldDir() + QStringLiteral("/me.png")},
            {QStringLiteral("colorsFilePath"), QStringLiteral("~/.config/tide-island/colors.json")},
            {QStringLiteral("lockCommand"), QStringLiteral("~/.config/tide-island-scripts/lock")},
            {QStringLiteral("idleInhibitCommand"), QStringLiteral("bash ~/.config/tide-island/idle.sh --now")},
            {QStringLiteral("customCommand"), QStringLiteral("sh -c '") + oldDir() + QStringLiteral("/run.sh'")},
            {QStringLiteral("unlockCommand"), QStringLiteral("$HOME/.config/tide-island/unlock.sh")},
            {QStringLiteral("suspendCommand"), QStringLiteral("sh \"${HOME}/.config/tide-island/suspend.sh\"")},
            {QStringLiteral("wallpaper"), QStringLiteral("file://") + oldDir() + QStringLiteral("/wall.png")},
        }).toJson()));

        ConfigDir::path();

        const QJsonObject moved = readJson(newDir() + QStringLiteral("/userconfig.json"));
        QCOMPARE(moved.value(QStringLiteral("avatarPath")).toString(), newDir() + QStringLiteral("/me.png"));
        QVERIFY(QFile::exists(moved.value(QStringLiteral("avatarPath")).toString()));
        QCOMPARE(moved.value(QStringLiteral("colorsFilePath")).toString(), QStringLiteral("~/.config/flotsam/colors.json"));
        QCOMPARE(moved.value(QStringLiteral("lockCommand")).toString(), QStringLiteral("~/.config/tide-island-scripts/lock"));
        QCOMPARE(moved.value(QStringLiteral("idleInhibitCommand")).toString(), QStringLiteral("bash ~/.config/flotsam/idle.sh --now"));
        QCOMPARE(moved.value(QStringLiteral("customCommand")).toString(), QStringLiteral("sh -c '") + newDir() + QStringLiteral("/run.sh'"));
        QCOMPARE(moved.value(QStringLiteral("unlockCommand")).toString(), QStringLiteral("$HOME/.config/flotsam/unlock.sh"));
        QCOMPARE(moved.value(QStringLiteral("suspendCommand")).toString(), QStringLiteral("sh \"${HOME}/.config/flotsam/suspend.sh\""));
        QCOMPARE(moved.value(QStringLiteral("wallpaper")).toString(), QStringLiteral("file://") + newDir() + QStringLiteral("/wall.png"));
    }

    void aFailedCopyLeavesNothingAndKeepsTheOldFolderInUse()
    {
        // A folder where the settings file belongs: the copy cannot write that file, also as root.
        QVERIFY(writeFile(oldDir() + QStringLiteral("/userconfig.json/notes.json"), "{}"));
        QTest::ignoreMessage(QtWarningMsg, QRegularExpression(QStringLiteral("Could not copy .*trying again at the next start")));

        QCOMPARE(ConfigDir::path(), oldDir());

        QCOMPARE(entries(config()), QStringList{QStringLiteral("tide-island")});

        // Tried again at the next start, not at the next call (no second warning: init fails the test
        // on one), and the old folder stays in use also once another program has made the copy.
        QCOMPARE(ConfigDir::path(), oldDir());
        QVERIFY(QDir().mkpath(newDir()));
        QCOMPARE(ConfigDir::path(), oldDir());
    }

    void anExistingNewFolderIsNeverTouched()
    {
        QVERIFY(writeFile(oldDir() + QStringLiteral("/userconfig.json"), kWithPassword));
        QVERIFY(writeFile(newDir() + QStringLiteral("/userconfig.json"), "{}"));

        ConfigDir::path();

        QCOMPARE(entries(newDir()), QStringList{QStringLiteral("userconfig.json")});
        QCOMPARE(readFile(newDir() + QStringLiteral("/userconfig.json")), QByteArray("{}"));
        QCOMPARE(readFile(oldDir() + QStringLiteral("/userconfig.json")), kWithPassword);
    }

    void withoutAnOldFolderNothingIsCreated()
    {
        QCOMPARE(ConfigDir::path(), newDir());
        QCOMPARE(entries(config()), QStringList());
        QCOMPARE(ConfigDir::readUpdateRecord(), QVariantMap());
    }

    void programsStartingAtOnceMakeOneCopy()
    {
        for (int round = 0; round < 20; ++round) {
            const QString configHome = m_home->path() + QStringLiteral("/round-%1").arg(round);
            QVERIFY(writeFile(configHome + QStringLiteral("/tide-island/userconfig.json"), kWithPassword));
            QVERIFY(writeFile(configHome + QStringLiteral("/tide-island/notes/a.json"), "{}"));
            qputenv("XDG_CONFIG_HOME", configHome.toLocal8Bit());

            std::atomic<bool> go{false};
            std::vector<std::thread> programs;
            for (int index = 0; index < 4; ++index)
                programs.emplace_back([&go] {
                    while (!go) {
                    }
                    ConfigDir::path();
                });
            go = true;
            for (std::thread &program : programs)
                program.join();

            QCOMPARE(entries(configHome), (QStringList{QStringLiteral("flotsam"), QStringLiteral("tide-island")}));
            QCOMPARE(readJson(configHome + QStringLiteral("/flotsam/userconfig.json")), kMovedPasswordConfig);
            QCOMPARE(readFile(configHome + QStringLiteral("/flotsam/notes/a.json")), QByteArray("{}"));
            QCOMPARE(readJson(configHome + QStringLiteral("/tide-island/userconfig.json")),
                     (QJsonObject{{QStringLiteral("islandWidth"), 300}}));
            QCOMPARE(readJson(configHome + QStringLiteral("/flotsam/updated.json")), record(false, QStringLiteral("deleted")));
        }
    }
};

QTEST_GUILESS_MAIN(ConfigDirTests)
#include "config_dir_tests.moc"
