#include "UserConfigBackend.h"
#include "backend.hpp"

#include <QDir>
#include <QFile>
#include <QQmlComponent>
#include <QQmlContext>
#include <QQmlEngine>
#include <QTemporaryDir>
#include <QtTest>

#include <memory>

// The shell and the settings app's Interaction page read islandAutoHideEnabled the same way.
class AutoHideModeTests : public QObject {
    Q_OBJECT

    std::unique_ptr<QTemporaryDir> m_config;

    bool writeConfig(const QByteArray &contents)
    {
        QFile file(m_config->path() + QStringLiteral("/flotsam/userconfig.json"));
        return QDir().mkpath(QFileInfo(file).path()) && file.open(QIODevice::WriteOnly) && file.write(contents) == contents.size();
    }

    static QString pageMode(QObject *page)
    {
        QVariant mode;
        QMetaObject::invokeMethod(page, "islandAutoHideMode", Q_RETURN_ARG(QVariant, mode));
        return mode.toString();
    }

private slots:
    void initTestCase()
    {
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
        QTest::addColumn<QByteArray>("config");
        QTest::addColumn<QString>("mode");
        QTest::newRow("missing") << QByteArray("{}") << QStringLiteral("smart");
        QTest::newRow("smart") << QByteArray(R"({"islandAutoHideEnabled": "smart"})") << QStringLiteral("smart");
        QTest::newRow("true") << QByteArray(R"({"islandAutoHideEnabled": true})") << QStringLiteral("always");
        QTest::newRow("\"true\"") << QByteArray(R"({"islandAutoHideEnabled": "true"})") << QStringLiteral("always");
        QTest::newRow("always") << QByteArray(R"({"islandAutoHideEnabled": "always"})") << QStringLiteral("always");
        QTest::newRow("false") << QByteArray(R"({"islandAutoHideEnabled": false})") << QStringLiteral("never");
        QTest::newRow("\"false\"") << QByteArray(R"({"islandAutoHideEnabled": "false"})") << QStringLiteral("never");
        QTest::newRow("never") << QByteArray(R"({"islandAutoHideEnabled": "never"})") << QStringLiteral("never");
        QTest::newRow("nonsense") << QByteArray(R"({"islandAutoHideEnabled": "Always"})") << QStringLiteral("smart");
        QTest::newRow("number") << QByteArray(R"({"islandAutoHideEnabled": 1})") << QStringLiteral("smart");
    }

    void shellAndSettingsAppAgree()
    {
        QFETCH(QByteArray, config);
        QFETCH(QString, mode);
        QVERIFY(writeConfig(config));

        UserConfigBackend shell;
        QCOMPARE(shell.islandAutoHideMode(), mode);

        Backend settings;
        QQmlEngine engine;
        engine.rootContext()->setContextProperty(QStringLiteral("backend"), &settings);
        QQmlComponent component(&engine, QUrl::fromLocalFile(QStringLiteral(SOURCE_DIR "/settings-app/Interaction.qml")));
        std::unique_ptr<QObject> page(component.create());
        QVERIFY2(page, qPrintable(component.errorString()));
        QCOMPARE(pageMode(page.get()), mode);
    }

    // Booleans for "always" and "never", which older versions read too.
    void eachChoiceWritesWhatTheShellReads()
    {
        QVERIFY(writeConfig("{}"));
        UserConfigBackend shell;
        Backend settings;
        QQmlEngine engine;
        engine.rootContext()->setContextProperty(QStringLiteral("backend"), &settings);
        QQmlComponent component(&engine, QUrl::fromLocalFile(QStringLiteral(SOURCE_DIR "/settings-app/Interaction.qml")));
        std::unique_ptr<QObject> page(component.create());
        QVERIFY2(page, qPrintable(component.errorString()));

        const QList<std::pair<QString, QVariant>> choices{
            {QStringLiteral("always"), true}, {QStringLiteral("never"), false}, {QStringLiteral("smart"), QStringLiteral("smart")}};
        for (const auto &[mode, written] : choices) {
            QMetaObject::invokeMethod(page.get(), "setIslandAutoHideMode", Q_ARG(QVariant, mode));
            shell.reload();
            QCOMPARE(shell.islandAutoHideMode(), mode);
            QCOMPARE(pageMode(page.get()), mode);
            QCOMPARE(Backend().userConfig().value(QStringLiteral("islandAutoHideEnabled")), written);
        }
    }
};

QTEST_MAIN(AutoHideModeTests)
#include "auto_hide_mode_tests.moc"
