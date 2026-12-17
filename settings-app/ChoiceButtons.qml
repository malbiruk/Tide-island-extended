import QtQuick
import FlotsamSettings 1.0

Row {
    id: group

    // { label, value } each.
    property var options: []
    property var selected
    property int buttonWidth: 74

    signal chosen(var value)

    spacing: 6

    Repeater {
        model: group.options

        Rectangle {
            id: option

            required property var modelData
            readonly property bool selected: group.selected === modelData.value

            width: Math.max(group.buttonWidth, label.implicitWidth + 24)
            height: 36
            radius: 7
            color: selected ? Theme.cardBgColor
                            : mouse.pressed ? Theme.controlPressedColor
                                            : Theme.componentBgColor
            border.width: 1
            border.color: Theme.inputBorderColor

            Behavior on color { ColorAnimation { duration: Theme.animationDuration } }
            Behavior on border.color { ColorAnimation { duration: Theme.animationDuration } }

            Text {
                id: label

                anchors.centerIn: parent
                text: option.modelData.label
                textFormat: Text.PlainText
                color: option.selected ? Theme.textColor : Theme.secondaryTextColor
                font.family: Theme.textFontFamily
                font.pixelSize: 14
                font.weight: option.selected ? Font.DemiBold : Font.Normal
            }

            MouseArea {
                id: mouse

                anchors.fill: parent
                hoverEnabled: true
                cursorShape: Qt.PointingHandCursor
                onClicked: group.chosen(option.modelData.value)
            }
        }
    }
}
