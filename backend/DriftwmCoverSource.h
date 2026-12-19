#pragma once

#include "CoverWatch.h"

#include <QByteArray>
#include <QHash>
#include <QJsonObject>
#include <QList>
#include <QRectF>
#include <QTimer>

class QLocalSocket;

// driftwm's windows, from a subscription to its IPC socket (docs/ipc.md in driftwm).
class DriftwmCoverSource final : public CoverSource {
    Q_OBJECT

public:
    // Per output: whether a window is fullscreen on it, and the other windows' frames in its
    // logical pixels.
    struct Screen {
        bool fullscreen = false;
        QList<QRectF> windows;
        bool operator==(const Screen &other) const { return fullscreen == other.fullscreen && windows == other.windows; }
    };
    using Screens = QHash<QString, Screen>;

    static Screens screens(const QJsonObject &state);
    static bool covered(const Screens &screens, const QString &output, const QRectF &area);

    // Subscribed and settled before it returns, so that the island starts where it belongs;
    // nullptr when driftwm doesn't answer within 150 ms.
    static DriftwmCoverSource *start();
    std::optional<bool> covered(const QString &output, const QRectF &area) const override;
    bool fullscreen(const QString &output) const override;

private:
    DriftwmCoverSource(QLocalSocket *socket, const Screens &screens);
    void read();
    void parseNewest();

    QLocalSocket *m_socket;
    QByteArray m_buffer;
    QByteArray m_newest;
    QTimer m_throttle;
    Screens m_screens;
};
