import QtQuick
import FlotsamSettings 1.0

Item {
    id: control

    // Stays bound to the setting: it follows once the change is saved.
    property bool checked: false

    signal toggled(bool checked)

    width: 48
    height: 26

    Rectangle {
        anchors.centerIn: parent
        width: 40
        height: 24
        radius: 12
        color: control.checked ? Theme.accentColor : Theme.componentBgColor
        border.width: 1
        border.color: control.checked ? Theme.accentColor : Theme.inputBorderColor

        Behavior on color {
            ColorAnimation { duration: 180; easing.type: Easing.InOutQuad }
        }
    }

    Rectangle {
        width: 18
        height: 18
        radius: 9
        x: control.checked ? 22 : 6
        y: 3
        color: Theme.cardBgColor

        Behavior on x {
            NumberAnimation { duration: 180; easing.type: Easing.InOutQuad }
        }
    }

    MouseArea {
        anchors.fill: parent
        hoverEnabled: true
        cursorShape: Qt.PointingHandCursor
        onClicked: control.toggled(!control.checked)
    }
}
