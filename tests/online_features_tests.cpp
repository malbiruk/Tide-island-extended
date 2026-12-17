#include "backend.hpp"

#include <QDir>
#include <QFile>
#include <QQmlComponent>
#include <QQmlContext>
#include <QQmlEngine>
#include <QTemporaryDir>
#include <QtTest>

#include <memory>
#include <signal.h>

namespace {
bool writeConfig(const QByteArray &contents, const QString &folder = QStringLiteral("flotsam"))
{
    const QString dir = qEnvironmentVariable("XDG_CONFIG_HOME") + QLatin1Char('/') + folder;
    QFile file(dir + QStringLiteral("/userconfig.json"));
    return QDir().mkpath(dir) && file.open(QIODevice::WriteOnly) && file.write(contents) == contents.size();
}

// Whether the first switch below the object is on.
bool switchOn(QObject *object)
{
    for (QObject *child : object->findChildren<QObject *>()) {
        const QVariant checked = child->property("checked");
        if (checked.isValid())
            return checked.toBool();
    }
    return false;
}

// The settings page's row for the key.
QObject *settingsRow(QObject *page, const QString &key)
{
    for (QObject *child : page->findChildren<QObject *>()) {
        if (child->property("keyName").toString() == key)
            return child;
    }
    return nullptr;
}

QStringList visibleTexts(QObject *object)
{
    QStringList texts;
    for (QObject *child : object->findChildren<QObject *>()) {
        if (child->property("visible").toBool() && !child->property("text").toString().isEmpty())
            texts << child->property("text").toString();
    }
    return texts;
}

bool running(qint64 pid)
{
    return pid > 0 && ::kill(pid_t(pid), 0) == 0;
}
}

// Synced lyrics and the weather go online, so both are off until switched on.
class OnlineFeaturesTests : public QObject {
    Q_OBJECT

    std::unique_ptr<QTemporaryDir> m_config;

    std::unique_ptr<QObject> create(QQmlEngine &engine, const QUrl &url)
    {
        QQmlComponent component(&engine, url);
        std::unique_ptr<QObject> object(component.create());
        if (!object)
            qWarning().noquote() << component.errorString();
        return object;
    }

private slots:
    void initTestCase()
    {
        // The settings app's singletons, as its module declares them.
        qmlRegisterSingletonType(QUrl::fromLocalFile(QStringLiteral(SOURCE_DIR "/settings-app/Theme.qml")), "FlotsamSettings", 1, 0, "Theme");
        qmlRegisterSingletonType(QUrl::fromLocalFile(QStringLiteral(SOURCE_DIR "/settings-app/ConfigStore.qml")), "FlotsamSettings", 1, 0,
                                 "ConfigStore");
    }

    void init()
    {
        m_config = std::make_unique<QTemporaryDir>();
        QVERIFY(m_config->isValid());
        qputenv("XDG_CONFIG_HOME", m_config->path().toUtf8());
    }

    void shellAndSettingsAppAgree_data()
    {
        QTest::addColumn<QString>("folder");
        QTest::addColumn<QByteArray>("config");
        QTest::addColumn<bool>("on");
        QTest::newRow("missing keys") << QStringLiteral("flotsam") << QByteArray("{}") << false;
        QTest::newRow("switched on") << QStringLiteral("flotsam") << QByteArray(R"({"lyricsEnabled": true, "weatherEnabled": true})") << true;
        // Tide Island had both always on.
        QTest::newRow("missing keys, from Tide Island") << QStringLiteral("tide-island") << QByteArray("{}") << true;
    }

    void shellAndSettingsAppAgree()
    {
        QFETCH(QString, folder);
        QFETCH(QByteArray, config);
        QFETCH(bool, on);
        QVERIFY(writeConfig(config, folder));

        Backend settings;
        QQmlEngine engine;
        engine.rootContext()->setContextProperty(QStringLiteral("backend"), &settings);
        engine.addImportPath(QStringLiteral(BUILD_DIR));
        QQmlComponent shellComponent(&engine);
        shellComponent.setData("import QtQml\nimport IslandBackend\nQtObject {\n"
                               "    readonly property bool lyrics: UserConfig.lyricsEnabled\n"
                               "    readonly property bool weather: UserConfig.weatherEnabled\n}",
                               QUrl());
        std::unique_ptr<QObject> shell(shellComponent.create());
        QVERIFY2(shell, qPrintable(shellComponent.errorString()));
        QCOMPARE(shell->property("lyrics").toBool(), on);
        QCOMPARE(shell->property("weather").toBool(), on);

        const auto weather = create(engine, QUrl::fromLocalFile(QStringLiteral(SOURCE_DIR "/settings-app/WeatherSettings.qml")));
        QVERIFY(weather);
        QCOMPARE(switchOn(weather.get()), on);
        const auto general = create(engine, QUrl::fromLocalFile(QStringLiteral(SOURCE_DIR "/settings-app/General.qml")));
        QVERIFY(general);
        QObject *lyrics = settingsRow(general.get(), QStringLiteral("lyricsEnabled"));
        QVERIFY(lyrics);
        QCOMPARE(switchOn(lyrics), on);
    }

    void weatherPanelSaysThatWeatherIsOff()
    {
        const QString off = QStringLiteral("Weather is off. Turn it on in Flotsam Settings.");
        const QString temperature = QStringLiteral("21°C");
        const QString refresh = QStringLiteral("\uf021");
        QVERIFY(writeConfig("{}"));

        QQmlEngine engine;
        engine.addImportPath(QStringLiteral(BUILD_DIR));
        // The service itself stays off, so it requests nothing; its data is from when weather was on.
        QQmlComponent component(&engine);
        component.setData("import QtQuick\nItem {\n"
                          "    WeatherService { id: service; weatherEnabled: false; hasData: true; temp: 21 }\n"
                          "    WeatherLayer { weatherService: service; showCondition: true }\n}",
                          QUrl::fromLocalFile(QStringLiteral(SOURCE_DIR "/qml/island/WeatherPanel.qml")));
        std::unique_ptr<QObject> panel(component.create());
        QVERIFY2(panel, qPrintable(component.errorString()));
        QStringList texts = visibleTexts(panel.get());
        QVERIFY(texts.contains(off));
        QVERIFY(!texts.contains(temperature));
        QVERIFY(!texts.contains(refresh));

        QVERIFY(writeConfig(R"({"weatherEnabled": true})"));
        QTRY_VERIFY(!visibleTexts(panel.get()).contains(off));
        texts = visibleTexts(panel.get());
        QVERIFY(texts.contains(temperature));
        QVERIFY(texts.contains(refresh));
    }

    void switchingLyricsOffStopsTheDaemon()
    {
        QTemporaryDir work;
        QVERIFY(work.isValid());
        const QString pidFile = work.filePath(QStringLiteral("pid"));
        QFile daemon(work.filePath(QStringLiteral("lyricsmpris")));
        QVERIFY(daemon.open(QIODevice::WriteOnly));
        daemon.write("#!/bin/sh\necho $$ > '" + QFile::encodeName(pidFile) + "'\nexec sleep 600\n");
        daemon.close();
        QVERIFY(daemon.setPermissions(QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner));
        qputenv("QUICKSHELL_LYRICS_BACKEND", QFile::encodeName(daemon.fileName()));
        const auto daemonPid = [&pidFile] {
            QFile file(pidFile);
            return file.open(QIODevice::ReadOnly) ? file.readAll().trimmed().toLongLong() : 0;
        };
        QVERIFY(writeConfig("{}"));

        QQmlEngine engine;
        engine.addImportPath(QStringLiteral(SOURCE_DIR "/tests/qml-stubs"));
        engine.addImportPath(QStringLiteral(BUILD_DIR));
        const auto controller = create(engine, QUrl::fromLocalFile(QStringLiteral(SOURCE_DIR "/qml/island/IslandMprisController.qml")));
        QVERIFY(controller);
        QTest::qWait(1000);
        QVERIFY(!QFile::exists(pidFile));

        QVERIFY(writeConfig(R"({"lyricsEnabled": true})"));
        QTRY_VERIFY(running(daemonPid()));
        const qint64 pid = daemonPid();

        QVERIFY(writeConfig(R"({"lyricsEnabled": false})"));
        QTRY_VERIFY(!running(pid));
    }
};

QTEST_MAIN(OnlineFeaturesTests)
#include "online_features_tests.moc"
