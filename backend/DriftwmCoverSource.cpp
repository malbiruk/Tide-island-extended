#include "DriftwmCoverSource.h"

#include <QDeadlineTimer>
#include <QJsonArray>
#include <QJsonDocument>
#include <QLocalSocket>

#include <algorithm>
#include <utility>

namespace {
QPointF pair(const QJsonValue &value)
{
    const QJsonArray array = value.toArray();
    return {array.at(0).toDouble(), array.at(1).toDouble()};
}
}

// Positions are centers with y up. Each output shows the canvas around its own camera at its own
// zoom; pinned windows sit relative to the output's center, unzoomed.
DriftwmCoverSource::Screens DriftwmCoverSource::screens(const QJsonObject &state)
{
    Screens screens;
    for (const QJsonValue &outputValue : state.value(QLatin1String("outputs")).toArray()) {
        const QJsonObject output = outputValue.toObject();
        const QString name = output.value(QLatin1String("name")).toString();
        const QPointF half = pair(output.value(QLatin1String("size"))) / 2;
        const QPointF camera = pair(output.value(QLatin1String("camera")));
        const double zoom = output.value(QLatin1String("zoom")).toDouble(1);
        Screen &screen = screens[name];
        const auto add = [&screen](QPointF center, QPointF size) {
            screen.windows.append(QRectF(center - size / 2, QSizeF(size.x(), size.y())));
        };
        for (const QJsonValue &value : state.value(QLatin1String("windows")).toArray()) {
            const QJsonObject window = value.toObject();
            if (window.value(QLatin1String("is_widget")).toBool())
                continue;
            const QPointF position = pair(window.value(QLatin1String("position")));
            add(QPointF(half.x() + (position.x() - camera.x()) * zoom, half.y() - (position.y() - camera.y()) * zoom),
                pair(window.value(QLatin1String("size"))) * zoom);
        }
        for (const QJsonValue &value : state.value(QLatin1String("pinned")).toArray()) {
            const QJsonObject window = value.toObject();
            if (window.value(QLatin1String("output")).toString() != name)
                continue;
            const QPointF position = pair(window.value(QLatin1String("position")));
            add(QPointF(half.x() + position.x(), half.y() - position.y()), pair(window.value(QLatin1String("size"))));
        }
        for (const QJsonValue &value : state.value(QLatin1String("fullscreen")).toArray())
            screen.fullscreen = screen.fullscreen || value.toObject().value(QLatin1String("output")).toString() == name;
    }
    return screens;
}

bool DriftwmCoverSource::covered(const Screens &screens, const QString &output, const QRectF &area)
{
    const Screen screen = screens.value(output);
    return screen.fullscreen || std::any_of(screen.windows.cbegin(), screen.windows.cend(), [&area](const QRectF &window) {
        const QRectF overlap = window & area;
        return overlap.width() >= 1 && overlap.height() >= 1;
    });
}

// Settled before it returns, so that the island starts where it belongs.
DriftwmCoverSource::DriftwmCoverSource(QObject *parent)
    : CoverSource(parent)
    , m_socket(new QLocalSocket(this))
{
    QString path = qEnvironmentVariable("DRIFTWM_SOCKET");
    if (path.isEmpty())
        path = qEnvironmentVariable("XDG_RUNTIME_DIR") + QStringLiteral("/driftwm/ipc-") + qEnvironmentVariable("WAYLAND_DISPLAY")
            + QStringLiteral(".sock");
    const QDeadlineTimer deadline(150);
    m_socket->connectToServer(path);
    if (!m_socket->waitForConnected(int(deadline.remainingTime())))
        return;
    m_socket->write("\"Subscribe\"\n");
    m_socket->flush();
    const auto nextLine = [this, &deadline] {
        while (!m_socket->canReadLine() && m_socket->waitForReadyRead(int(deadline.remainingTime()))) {
        }
        return QJsonDocument::fromJson(m_socket->readLine()).object();
    };
    if (!nextLine().contains(QLatin1String("Ok")))
        return;
    const QJsonObject event = nextLine();
    if (!event.contains(QLatin1String("State")))
        return;
    m_screens = screens(event.value(QLatin1String("State")).toObject());
    m_available = true;

    m_throttle.setSingleShot(true);
    m_throttle.setInterval(33);
    connect(&m_throttle, &QTimer::timeout, this, &DriftwmCoverSource::parseNewest);
    connect(m_socket, &QLocalSocket::readyRead, this, &DriftwmCoverSource::read);
    // The socket lives as long as driftwm, and the island ends with it.
    connect(m_socket, &QLocalSocket::disconnected, this, [this] {
        m_throttle.stop();
        m_newest.clear();
        m_screens.clear();
        emit changed();
    });
    read();
}

bool DriftwmCoverSource::available() const
{
    return m_available;
}

bool DriftwmCoverSource::covered(const QString &output, const QRectF &area) const
{
    return covered(m_screens, output, area);
}

// Each event is the whole state, so only the newest complete one counts.
void DriftwmCoverSource::read()
{
    m_buffer += m_socket->readAll();
    const qsizetype end = m_buffer.lastIndexOf('\n');
    if (end < 0)
        return;
    m_newest = m_buffer.left(end);
    m_newest.remove(0, m_newest.lastIndexOf('\n') + 1);
    m_buffer.remove(0, end + 1);
    if (!m_throttle.isActive())
        parseNewest();
}

// At most about 30 times a second: driftwm sends one event per frame while anything moves.
void DriftwmCoverSource::parseNewest()
{
    if (m_newest.isEmpty())
        return;
    const QJsonObject event = QJsonDocument::fromJson(std::exchange(m_newest, {})).object();
    m_throttle.start();
    const Screens next = screens(event.value(QLatin1String("State")).toObject());
    if (next == m_screens)
        return;
    m_screens = next;
    emit changed();
}
