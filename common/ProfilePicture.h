#pragma once

#include <QDir>
#include <QFileInfo>
#include <QString>

namespace ProfilePicture {

// The picture used while none is set, or an empty path.
inline QString find(const QString &configDir)
{
    const QString home = QDir::homePath();
    for (const QString &path : {
             configDir + QStringLiteral("/avatar.png"),
             configDir + QStringLiteral("/avatar.jpg"),
             configDir + QStringLiteral("/avatar.jpeg"),
             home + QStringLiteral("/.pfp.png"),
             home + QStringLiteral("/.pfp.jpg"),
             home + QStringLiteral("/.pfp.jpeg"),
             home + QStringLiteral("/.pfp"),
             home + QStringLiteral("/.face"),
             home + QStringLiteral("/.face.icon"),
             home + QStringLiteral("/.avatar.png"),
             home + QStringLiteral("/.avatar.jpg"),
         }) {
        if (QFileInfo::exists(path))
            return path;
    }
    return {};
}

}
