import QtQuick
import Quickshell
import "auto_hide_states.js" as Registry

// Stands in for CoverWatch in auto_hide_states.qml, which drives it.
QtObject {
    property string output
    property rect area
    property bool active
    property bool available: active && Quickshell.env("COVER_SOURCE") === "1"
    // COVER_RECT: "x,y,w,h" of a window there from the start, x from the middle of the first screen.
    readonly property var coverRect: (Quickshell.env("COVER_RECT") || "").split(",").map(Number)
    readonly property real coverX: Quickshell.screens[0].width / 2 + coverRect[0]
    property bool windowCovered: available && coverRect.length === 4
        && area.x < coverX + coverRect[2] && coverX < area.x + area.width
        && area.y < coverRect[1] + coverRect[3] && coverRect[1] < area.y + area.height
    // A fullscreen window on the island's output, as the compositor reports it.
    property bool fullscreenWindow: false
    readonly property bool fullscreen: available && fullscreenWindow
    readonly property bool covered: windowCovered || fullscreen
    property bool pointerInside: false
    property var container

    Component.onCompleted: Registry.watches.push(this)
}
