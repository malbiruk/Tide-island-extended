import QtQuick
import Quickshell
import "auto_hide_states.js" as Registry

// Stands in for CoverWatch in auto_hide_states.qml, which drives it.
QtObject {
    property string output
    property rect area
    property bool active
    property bool available: active && Quickshell.env("COVER_SOURCE") === "1"
    property bool covered: available && Quickshell.env("COVERED_AT_START") === "1"
    property bool pointerInside: false
    property var container

    Component.onCompleted: Registry.watches.push(this)
}
