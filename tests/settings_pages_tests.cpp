#include "UserConfigBackend.h"
#include "backend.hpp"

#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QQmlComponent>
#include <QQmlContext>
#include <QQmlEngine>
#include <QQuickItem>
#include <QQuickWindow>
#include <QTemporaryDir>
#include <QtTest>

#include <memory>

namespace {
const QStringList pageFiles{QStringLiteral("LookPage"), QStringLiteral("BehaviorPage"), QStringLiteral("WhatItShowsPage"),
                            QStringLiteral("SystemPage")};
// The island turns these into something else; the app shows the text in the file.
const QStringList rawTexts{QStringLiteral("idleInhibitCommand"), QStringLiteral("lockCommand"), QStringLiteral("avatarPath")};

// The settings app's pages, one over the other in a window high enough for all their rows.
struct App {
    Backend backend;
    QQmlEngine engine;
    QQuickWindow window;
    QList<QQuickItem *> rows;
    QString error;

    App()
    {
        engine.rootContext()->setContextProperty(QStringLiteral("backend"), &backend);
        window.resize(1000, 3000);
        for (const QString &file : pageFiles) {
            QQmlComponent component(&engine, QUrl::fromLocalFile(QStringLiteral(SOURCE_DIR "/settings-app/%1.qml").arg(file)));
            auto *page = qobject_cast<QQuickItem *>(component.create());
            if (!page) {
                error = component.errorString();
                return;
            }
            page->setParent(&window);
            page->setParentItem(window.contentItem());
            for (QQuickItem *item : below(page)) {
                if (!item->property("keyName").toString().isEmpty())
                    rows << item;
            }
        }
        window.show();
        if (!QTest::qWaitForWindowExposed(&window))
            error = QStringLiteral("The window doesn't show");
    }

    static QList<QQuickItem *> below(QQuickItem *item)
    {
        QList<QQuickItem *> items = item->childItems();
        for (QQuickItem *child : item->childItems())
            items << below(child);
        return items;
    }

    UserConfigBackend *island() { return engine.singletonInstance<UserConfigBackend *>("FlotsamSettings", "UserConfig"); }

    QQuickItem *row(const QString &key) const
    {
        const auto found = std::find_if(rows.begin(), rows.end(), [&key](QQuickItem *row) { return row->property("keyName") == key; });
        return found == rows.end() ? nullptr : *found;
    }

    // The row's switch, field, or choice buttons.
    static QList<QQuickItem *> controls(QQuickItem *row)
    {
        QList<QQuickItem *> found;
        for (QQuickItem *item : below(row)) {
            if (item->property("checked").isValid() || item->property("savedText").isValid()
                || item->property("modelData").toMap().contains(QStringLiteral("value")))
                found << item;
        }
        return found;
    }

    static QVariant shown(QQuickItem *row)
    {
        for (QQuickItem *control : controls(row)) {
            if (control->property("checked").isValid())
                return control->property("checked");
            if (control->property("savedText").isValid())
                return control->property("text");
            if (control->property("selected").toBool())
                return control->property("modelData").toMap().value(QStringLiteral("value"));
        }
        return QStringLiteral("nothing");
    }

    // As `shown` would give it.
    QVariant used(const QString &key)
    {
        if (key == QLatin1String("islandAutoHideEnabled")) {
            return QVariantMap{{QStringLiteral("always"), true}, {QStringLiteral("never"), false}}
                .value(island()->islandAutoHideMode(), QStringLiteral("smart"));
        }
        if (key == QLatin1String("islandAutoHideDelayMs"))
            return island()->islandAutoHideDelayMs() / 1000.0;
        if (rawTexts.contains(key))
            return backend.userConfig().value(key);
        return island()->property(key.toUtf8());
    }

    void click(QQuickItem *item)
    {
        window.grabWindow(); // Lays out what has just appeared.
        QTest::mouseClick(&window, Qt::LeftButton, {}, item->mapToScene(QPointF(item->width() / 2, item->height() / 2)).toPoint());
    }
};
} // namespace

// The settings app reads userconfig.json with the island's own reader, and writes what that reads.
class SettingsPagesTests : public QObject {
    Q_OBJECT

    std::unique_ptr<QTemporaryDir> m_config;

    bool writeConfig(const QByteArray &contents)
    {
        QFile file(m_config->path() + QStringLiteral("/flotsam/userconfig.json"));
        return QDir().mkpath(QFileInfo(file).path()) && file.open(QIODevice::WriteOnly) && file.write(contents) == contents.size();
    }

private slots:
    void initTestCase()
    {
        // What the app's module declares.
        for (const char *name : {"Theme", "ConfigStore"}) {
            qmlRegisterSingletonType(QUrl::fromLocalFile(QStringLiteral(SOURCE_DIR "/settings-app/%1.qml").arg(QLatin1String(name))),
                                     "FlotsamSettings", 1, 0, name);
        }
        qmlRegisterSingletonType<UserConfigBackend>("FlotsamSettings", 1, 0, "UserConfig",
                                                    [](QQmlEngine *, QJSEngine *) { return new UserConfigBackend; });
    }

    void init()
    {
        QTest::failOnWarning(QRegularExpression(QStringLiteral("Binding loop")));
        m_config = std::make_unique<QTemporaryDir>();
        QVERIFY(m_config->isValid());
        qputenv("XDG_CONFIG_HOME", m_config->path().toUtf8());
    }

    void rowsShowWhatTheIslandUses_data()
    {
        QTest::addColumn<bool>("wrongTypes");
        QTest::newRow("no settings") << false;
        QTest::newRow("a wrong type in each") << true;
    }

    void rowsShowWhatTheIslandUses()
    {
        QFETCH(bool, wrongTypes);
        QVERIFY(writeConfig("{}"));
        if (wrongTypes) {
            const UserConfigBackend defaults;
            QJsonObject config;
            for (int i = 0; i < defaults.metaObject()->propertyCount(); ++i) {
                const QMetaProperty property = defaults.metaObject()->property(i);
                const QVariant value = property.read(&defaults);
                config.insert(QLatin1String(property.name()),
                              value.typeId() == QMetaType::Bool  ? QJsonValue(value.toBool() ? QStringLiteral("false") : QStringLiteral("true"))
                              : value.typeId() == QMetaType::Int ? QJsonValue(QStringLiteral("77"))
                                                                 : QJsonValue(77));
            }
            config.insert(QStringLiteral("islandAutoHideEnabled"), 1);
            QVERIFY(writeConfig(QJsonDocument(config).toJson()));
        }

        App app;
        QVERIFY2(app.error.isEmpty(), qPrintable(app.error));
        for (QQuickItem *row : std::as_const(app.rows)) {
            const QString key = row->property("keyName").toString();
            const QString used = rawTexts.contains(key) ? QString() : app.used(key).toString();
            QVERIFY2(App::shown(row).toString() == used, qPrintable(key + QStringLiteral(" shows ") + App::shown(row).toString()
                                                                    + QStringLiteral(", the island uses ") + used));
        }
    }

    void controlsWriteWhatTheIslandReads()
    {
        // Every row usable.
        const QByteArray config = R"({"islandAutoHideEnabled": true, "powerProfileDriver": "tlp", "avatarPath": "/a.png"})";
        QVERIFY(writeConfig(config));
        App app;
        QVERIFY2(app.error.isEmpty(), qPrintable(app.error));
        const auto agree = [&app](QQuickItem *row, const QString &expected) {
            const QString key = row->property("keyName").toString();
            if (App::shown(row).toString() == expected && app.used(key).toString() == expected)
                return true;
            qWarning().noquote() << key << "should be" << expected << "shows" << App::shown(row) << "the island uses" << app.used(key);
            return false;
        };
        for (QQuickItem *row : std::as_const(app.rows)) {
            for (QQuickItem *page : app.window.contentItem()->childItems())
                page->setVisible(page->isAncestorOf(row));
            const QList<QQuickItem *> controls = App::controls(row);
            QVERIFY2(!controls.isEmpty(), qPrintable(row->property("keyName").toString()));
            for (QQuickItem *control : controls) {
                QVERIFY2(control->isVisible() && control->isEnabled(), qPrintable(row->property("keyName").toString()));
                app.click(control);
                if (control->property("checked").isValid()) {
                    const bool on = control->property("checked").toBool();
                    QVERIFY(agree(row, QVariant(on).toString()));
                    app.click(control);
                    QVERIFY(agree(row, QVariant(!on).toString()));
                } else if (control->property("savedText").isValid()) {
                    QTest::keyClick(&app.window, Qt::Key_A, Qt::ControlModifier);
                    QTest::keyClick(&app.window, '7');
                    QTest::keyClick(&app.window, Qt::Key_Return);
                    QVERIFY(agree(row, QStringLiteral("7")));
                } else {
                    QVERIFY(agree(row, control->property("modelData").toMap().value(QStringLiteral("value")).toString()));
                }
            }
            QVERIFY(writeConfig(config));
            app.backend.reload();
            app.island()->reload();
        }
    }

    void autoHideModes_data()
    {
        QTest::addColumn<QByteArray>("value");
        QTest::addColumn<QString>("mode");
        QTest::newRow("smart") << QByteArray(R"("smart")") << QStringLiteral("smart");
        QTest::newRow("true") << QByteArray("true") << QStringLiteral("always");
        QTest::newRow("\"true\"") << QByteArray(R"("true")") << QStringLiteral("always");
        QTest::newRow("always") << QByteArray(R"("always")") << QStringLiteral("always");
        QTest::newRow("false") << QByteArray("false") << QStringLiteral("never");
        QTest::newRow("\"false\"") << QByteArray(R"("false")") << QStringLiteral("never");
        QTest::newRow("never") << QByteArray(R"("never")") << QStringLiteral("never");
        QTest::newRow("nonsense") << QByteArray(R"("Always")") << QStringLiteral("smart");
    }

    void autoHideModes()
    {
        QFETCH(QByteArray, value);
        QFETCH(QString, mode);
        QVERIFY(writeConfig(R"({"islandAutoHideEnabled": )" + value + '}'));
        QCOMPARE(UserConfigBackend().islandAutoHideMode(), mode);
    }
};

QTEST_MAIN(SettingsPagesTests)
#include "settings_pages_tests.moc"
