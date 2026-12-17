import QtQuick
import QtQuick.Templates as T
import FlotsamSettings 1.0

// A number to drag. A typed one may lie outside the slider's range, which leaves the knob at its end.
NumberRow {
    id: row

    property alias from: slider.from
    property alias to: slider.to

    T.Slider {
        id: slider

        width: 180
        height: 24
        padding: 3
        stepSize: 1 // Makes the value a whole number.
        onMoved: {
            if (!writeTimer.running)
                writeTimer.start()
        }
        onPressedChanged: {
            if (!pressed && writeTimer.running) {
                writeTimer.triggered()
                writeTimer.stop()
            }
        }

        background: Rectangle {
            radius: 12
            color: Theme.componentBgColor
            border.width: 1
            border.color: slider.visualFocus ? Theme.focusBorderColor : Theme.inputBorderColor

            Rectangle {
                width: slider.handle.x + slider.handle.width + slider.padding
                height: parent.height
                radius: 12
                color: Theme.accentColor
            }

            Rectangle {
                anchors.fill: parent
                anchors.margins: -3
                radius: 15
                color: "transparent"
                border.width: 3
                border.color: Theme.focusRingColor
                visible: slider.visualFocus
            }
        }

        handle: Rectangle {
            x: slider.padding + slider.visualPosition * (slider.availableWidth - width)
            y: slider.padding
            width: 18
            height: 18
            radius: 9
            color: Theme.cardBgColor
        }

        HoverHandler { cursorShape: Qt.PointingHandCursor }

        // Follows the setting, except between a move and its writing.
        Binding on value {
            value: UserConfig[row.keyName]
            when: !slider.pressed && !writeTimer.running
            restoreMode: Binding.RestoreNone
        }

        // Started by a move, so that a drag writes at most ten times a second.
        Timer {
            id: writeTimer

            interval: 100
            onTriggered: ConfigStore.write(row.keyName, slider.value)
        }
    }
}
