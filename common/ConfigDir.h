#pragma once

#include "JsonComments.h"

#include <QDebug>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMutex>
#include <QRegularExpression>
#include <QSaveFile>
#include <QSet>
#include <QTemporaryDir>
#include <QVariantMap>

// The settings folder, $XDG_CONFIG_HOME/flotsam or ~/.config/flotsam. While it is missing, the
// folder Tide Island used next to it is copied over before the path is returned; while that
// fails, the old folder is returned, so nothing creates the new one before a copy works.
namespace ConfigDir {

namespace Detail {

inline bool writeFile(const QString &path, const QByteArray &contents)
{
    QFile file(path);
    return file.open(QIODevice::WriteOnly) && file.write(contents) == contents.size() && file.flush();
}

// False for anything but a JSON object; nothing at all counts as an empty one.
inline bool readObject(const QByteArray &bytes, QJsonObject &object)
{
    if (bytes.trimmed().isEmpty())
        return true;
    QJsonParseError error;
    const QJsonDocument document = QJsonDocument::fromJson(JsonComments::strip(bytes), &error);
    object = document.object();
    return error.error == QJsonParseError::NoError && document.isObject();
}

inline QByteArray updateRecord(bool linked, const QString &password)
{
    return QJsonDocument(QJsonObject{{QStringLiteral("linked"), linked}, {QStringLiteral("password"), password}})
        .toJson(QJsonDocument::Compact);
}

// An empty one is none.
inline bool hasPassword(const QJsonObject &config)
{
    return !config.value(QStringLiteral("tlpSudoPassword")).toVariant().toString().isEmpty();
}

// Both online features were always on in Tide Island, and auto-hide was on unless switched off;
// paths into the old folder move along, also inside commands.
inline QJsonObject migratedUserConfig(QJsonObject config, const QString &oldDir, const QString &newDir)
{
    for (const QString &key : {QStringLiteral("lyricsEnabled"), QStringLiteral("weatherEnabled"),
                               QStringLiteral("islandAutoHideEnabled")}) {
        if (!config.contains(key))
            config.insert(key, true);
    }
    config.remove(QStringLiteral("tlpSudoPassword"));

    QList<QPair<QString, QString>> moves{{oldDir, newDir}};
    const QString home = QDir::homePath();
    if (oldDir.startsWith(home + QLatin1Char('/'))) {
        for (const QString &prefix : {QStringLiteral("~"), QStringLiteral("$HOME"), QStringLiteral("${HOME}")})
            moves.append({prefix + oldDir.mid(home.size()), prefix + newDir.mid(home.size())});
    }
    for (auto it = config.begin(); it != config.end(); ++it) {
        if (!it.value().isString())
            continue;
        QString value = it.value().toString();
        for (const auto &[from, to] : moves) {
            // Not a longer name such as tide-island-scripts, nor the end of another path; also in a file URL.
            value.replace(QRegularExpression(QStringLiteral("(^|[^\\w.~/-]|file://)") + QRegularExpression::escape(from)
                                             + QStringLiteral("(?=/|$|[^\\w.-])")),
                          QStringLiteral("\\1") + to);
        }
        it.value() = value;
    }
    return config;
}

// The old file keeps everything but the password (written through a link to the linked file).
inline bool removePassword(const QString &path)
{
    QFile file(path);
    QJsonObject config;
    if (!file.open(QIODevice::ReadOnly) || !readObject(file.readAll(), config))
        return false;
    config.remove(QStringLiteral("tlpSudoPassword"));
    QSaveFile saved(path);
    return saved.open(QIODevice::WriteOnly)
        && saved.write(QJsonDocument(config).toJson(QJsonDocument::Indented)) >= 0 && saved.commit();
}

// Regular files with their modes, also in sub-folders and behind links; hidden files and backups
// (name~) stay behind. Built in a temporary folder that is renamed into place, so nothing half
// made is left and two programs starting at once get one copy. updated.json tells the shell
// what to say about it, once.
inline void migrate(const QString &oldDir, const QString &newDir)
{
    QTemporaryDir staging(QFileInfo(newDir).path() + QStringLiteral("/.") + QFileInfo(newDir).fileName()
                          + QStringLiteral("-XXXXXX"));
    // Quiet when another program has made the copy meanwhile.
    const auto fail = [&](const QString &reason) {
        if (!QFileInfo::exists(newDir))
            qWarning().noquote() << QStringLiteral("[Settings] Could not copy %1 to %2 (%3); using %1 and trying again at the next start")
                .arg(oldDir, newDir, reason);
    };
    if (!staging.isValid())
        return fail(staging.errorString());

    const QString configName = QStringLiteral("userconfig.json");
    bool linked = QFileInfo(oldDir).isSymLink();
    QDirIterator entries(oldDir, QDir::Files | QDir::Dirs | QDir::NoDotAndDotDot,
                         QDirIterator::Subdirectories | QDirIterator::FollowSymlinks);
    while (entries.hasNext()) {
        const QFileInfo entry = entries.nextFileInfo();
        linked = linked || entry.isSymLink();
        const QString relative = QDir(oldDir).relativeFilePath(entry.filePath());
        if (!entry.isFile() || entry.fileName().endsWith(QLatin1Char('~')) || relative == configName)
            continue;
        const QString target = staging.filePath(relative);
        if (!QDir().mkpath(QFileInfo(target).absolutePath()) || !QFile::copy(entry.filePath(), target))
            return fail(entry.filePath());
    }

    const QString oldConfig = oldDir + QLatin1Char('/') + configName;
    QByteArray bytes;
    if (QFileInfo(oldConfig).isFile()) {
        QFile file(oldConfig);
        if (!file.open(QIODevice::ReadOnly))
            return fail(file.errorString());
        bytes = file.readAll();
    }
    QJsonObject config;
    const bool valid = readObject(bytes, config);
    const bool password = valid ? hasPassword(config) : bytes.contains("tlpSudoPassword");
    const QString newConfig = staging.filePath(configName);
    if (!writeFile(newConfig, valid ? QJsonDocument(migratedUserConfig(config, oldDir, newDir)).toJson(QJsonDocument::Indented) : bytes)
            || (QFileInfo(oldConfig).isFile() && !QFile::setPermissions(newConfig, QFile::permissions(oldConfig)))
            || !writeFile(staging.filePath(QStringLiteral("updated.json")),
                          updateRecord(linked, password ? QStringLiteral("remains") : QStringLiteral("none"))))
        return fail(newConfig);

    if (!QDir().rename(staging.path(), newDir))
        return fail(QStringLiteral("renaming %1").arg(staging.path()));
    staging.setAutoRemove(false);
    if (password && valid && removePassword(oldConfig))
        writeFile(newDir + QStringLiteral("/updated.json"), updateRecord(linked, QStringLiteral("deleted")));
}

}

inline QString path()
{
    const QString xdgConfigHome = qEnvironmentVariable("XDG_CONFIG_HOME");
    const QString configHome = xdgConfigHome.isEmpty() ? QDir::homePath() + QStringLiteral("/.config")
                                                       : QDir::cleanPath(xdgConfigHome);
    const QString dir = configHome + QStringLiteral("/flotsam");
    const QString oldDir = configHome + QStringLiteral("/tide-island");
    // A copy that failed waits for the next start, also when another program makes one meanwhile:
    // all parts of this one keep the folder they started with.
    static QMutex mutex;
    static QSet<QString> failed;
    if (const QMutexLocker locker(&mutex); failed.contains(oldDir))
        return oldDir;
    if (!QFileInfo::exists(dir) && QFileInfo(oldDir).isDir()) {
        Detail::migrate(oldDir, dir);
        if (!QFileInfo::exists(dir)) {
            const QMutexLocker locker(&mutex);
            failed.insert(oldDir);
            return oldDir;
        }
    }
    return dir;
}

// What the move from Tide Island did ({"linked": bool, "password": "none"|"deleted"|"remains"}),
// or nothing once removeUpdateRecord() was called.
inline QVariantMap readUpdateRecord()
{
    QFile file(path() + QStringLiteral("/updated.json"));
    if (!file.open(QIODevice::ReadOnly))
        return {};
    return QJsonDocument::fromJson(file.readAll()).object().toVariantMap();
}

// Once the password notice was shown, only the rest is left to show.
inline void markPasswordNoticeShown()
{
    const QVariantMap record = readUpdateRecord();
    if (!record.isEmpty())
        Detail::writeFile(path() + QStringLiteral("/updated.json"),
                          Detail::updateRecord(record.value(QStringLiteral("linked")).toBool(), QStringLiteral("none")));
}

inline void removeUpdateRecord()
{
    QFile::remove(path() + QStringLiteral("/updated.json"));
}

}
