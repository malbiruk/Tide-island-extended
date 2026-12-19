#include "CoverWatch.h"
#include "DriftwmCoverSource.h"

namespace {
// The same for every compositor: a window passing over the island does not hide it, and the
// island comes back once its place stays free.
constexpr int kCoveredMs = 80;
constexpr int kFreeMs = 400;

CoverSource *s_source = nullptr;
int s_watches = 0;

// One line per compositor.
CoverSource *startSource()
{
    if (CoverSource *source = DriftwmCoverSource::start())
        return source;
    return nullptr;
}
}

CoverWatch::CoverWatch(QObject *parent)
    : QObject(parent)
{
    m_settle.setSingleShot(true);
    connect(&m_settle, &QTimer::timeout, this, [this] { commit(!m_covered); });
}

CoverWatch::~CoverWatch()
{
    if (m_attached && --s_watches == 0) {
        delete s_source;
        s_source = nullptr;
    }
}

QString CoverWatch::output() const
{
    return m_output;
}

void CoverWatch::setOutput(const QString &output)
{
    if (m_output == output)
        return;
    m_output = output;
    emit outputChanged();
    update();
}

QRectF CoverWatch::area() const
{
    return m_area;
}

void CoverWatch::setArea(const QRectF &area)
{
    if (m_area == area)
        return;
    m_area = area;
    emit areaChanged();
    update();
}

bool CoverWatch::active() const
{
    return m_active;
}

void CoverWatch::setActive(bool active)
{
    if (m_active == active)
        return;
    m_active = active;
    if (active)
        attach();
    else
        detach();
    emit activeChanged();
}

bool CoverWatch::available() const
{
    return m_attached && s_source;
}

bool CoverWatch::covered() const
{
    return m_covered;
}

bool CoverWatch::fullscreen() const
{
    return m_fullscreen;
}

// QML sets the properties in any order; the first answer waits for all of them.
void CoverWatch::classBegin()
{
    m_complete = false;
}

void CoverWatch::componentComplete()
{
    m_complete = true;
    update();
}

void CoverWatch::attach()
{
    if (s_watches++ == 0)
        s_source = startSource();
    m_attached = true;
    if (!s_source)
        return;
    connect(s_source, &CoverSource::changed, this, &CoverWatch::update);
    emit availableChanged();
    update();
}

void CoverWatch::detach()
{
    const bool wasAvailable = available();
    m_attached = false;
    m_answered = false;
    if (s_source)
        disconnect(s_source, nullptr, this, nullptr);
    if (--s_watches == 0) {
        delete s_source;
        s_source = nullptr;
    }
    commit(false);
    setFullscreen(false);
    if (wasAvailable)
        emit availableChanged();
}

void CoverWatch::update()
{
    if (!available() || !m_complete)
        return;
    setFullscreen(s_source->fullscreen(m_output));
    // A reaction in QML may have detached the watch.
    if (!available())
        return;
    const std::optional<bool> answer = s_source->covered(m_output, m_area);
    if (!answer && !m_answered)
        return;
    const bool covered = answer.value_or(false);
    if (!m_answered) {
        m_answered = true;
        commit(covered);
    } else if (covered == m_covered) {
        m_settle.stop();
    } else if (!m_settle.isActive()) {
        m_settle.start(covered ? kCoveredMs : kFreeMs);
    }
}

void CoverWatch::commit(bool covered)
{
    m_settle.stop();
    if (m_covered == covered)
        return;
    m_covered = covered;
    emit coveredChanged();
}

void CoverWatch::setFullscreen(bool fullscreen)
{
    if (m_fullscreen == fullscreen)
        return;
    m_fullscreen = fullscreen;
    emit fullscreenChanged();
}
