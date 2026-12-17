import QtQuick
import FlotsamSettings 1.0

// Around the control that the keyboard works on.
Rectangle {
    property bool shown: false

    anchors.fill: parent
    anchors.margins: -3
    radius: parent.radius + 3
    color: "transparent"
    border.width: 3
    border.color: Theme.focusRingColor
    opacity: shown ? 1 : 0

    Behavior on opacity { NumberAnimation { duration: Theme.animationDuration } }
}
