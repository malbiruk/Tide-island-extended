import QtQuick
import Quickshell
import "auto_hide_states.js" as Registry

// Stands in for CoverWatch in auto_hide_states.qml, which drives it.
QtObject {
    property string output
    property rect area
    property bool active
    property bool available: active && Quickshell.env("COVER_SOURCE") === "1"
    // COVER_RECT: "x,y,w,h" of a window there from the start.
    readonly property var coverRect: (Quickshell.env("COVER_RECT") || "").split(",").map(Number)
    property bool covered: available && coverRect.length === 4
        && area.x < coverRect[0] + coverRect[2] && coverRect[0] < area.x + area.width
        && area.y < coverRect[1] + coverRect[3] && coverRect[1] < area.y + area.height
    property bool pointerInside: false
    property var container

    Component.onCompleted: Registry.watches.push(this)
}
