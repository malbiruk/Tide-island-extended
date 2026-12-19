#pragma once

#include <QObject>
#include <QQmlParserStatus>
#include <QRectF>
#include <QTimer>
#include <QtQml/qqml.h>

#include <optional>

// What a compositor tells about its windows. area is in the output's logical pixels, origin top
// left, y down.
class CoverSource : public QObject {
    Q_OBJECT

public:
    // nullopt while the compositor doesn't know output.
    virtual std::optional<bool> covered(const QString &output, const QRectF &area) const = 0;
    // Whether a window is fullscreen on output; false for an output it doesn't know.
    virtual bool fullscreen(const QString &output) const = 0;

signals:
    void changed();
};

// Whether a window covers area on output, and whether a window is fullscreen there. Active
// watches share one source, which exists only while one is active; covered turns true after
// 80 ms and false after 400 ms of the same answer, fullscreen follows the source at once.
class CoverWatch : public QObject, public QQmlParserStatus {
    Q_OBJECT
    Q_INTERFACES(QQmlParserStatus)
    QML_ELEMENT

    Q_PROPERTY(QString output READ output WRITE setOutput NOTIFY outputChanged FINAL)
    Q_PROPERTY(QRectF area READ area WRITE setArea NOTIFY areaChanged FINAL)
    Q_PROPERTY(bool active READ active WRITE setActive NOTIFY activeChanged FINAL)
    Q_PROPERTY(bool available READ available NOTIFY availableChanged FINAL)
    Q_PROPERTY(bool covered READ covered NOTIFY coveredChanged FINAL)
    Q_PROPERTY(bool fullscreen READ fullscreen NOTIFY fullscreenChanged FINAL)

public:
    explicit CoverWatch(QObject *parent = nullptr);
    ~CoverWatch() override;

    QString output() const;
    void setOutput(const QString &output);
    QRectF area() const;
    void setArea(const QRectF &area);
    bool active() const;
    void setActive(bool active);
    bool available() const;
    bool covered() const;
    bool fullscreen() const;

    void classBegin() override;
    void componentComplete() override;

signals:
    void outputChanged();
    void areaChanged();
    void activeChanged();
    void availableChanged();
    void coveredChanged();
    void fullscreenChanged();

private:
    void attach();
    void detach();
    void update();
    void commit(bool covered);
    void setFullscreen(bool fullscreen);

    QString m_output;
    QRectF m_area;
    bool m_active = false;
    bool m_complete = true;
    bool m_attached = false;
    bool m_answered = false;
    bool m_covered = false;
    bool m_fullscreen = false;
    QTimer m_settle;
};
