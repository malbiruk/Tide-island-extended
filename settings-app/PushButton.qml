import QtQuick
import FlotsamSettings 1.0

Rectangle {
    id: button

    property string text: ""
    property bool primary: false

    signal clicked

    width: 76
    height: 36
    radius: 6
    color: !enabled ? Theme.componentBgColor
                    : primary
                        ? mouse.pressed ? Theme.buttonPressedColor
                                        : mouse.containsMouse ? Theme.buttonHoverColor
                                                              : Theme.buttonColor
                        : mouse.pressed ? Theme.controlPressedColor
                                        : mouse.containsMouse ? Theme.mutedButtonHoverColor
                                                              : Theme.mutedButtonColor
    border.width: 1
    border.color: primary && enabled ? color : Theme.inputBorderColor

    Behavior on color { ColorAnimation { duration: Theme.animationDuration } }
    Behavior on border.color { ColorAnimation { duration: Theme.animationDuration } }

    Text {
        anchors.centerIn: parent
        text: button.text
        textFormat: Text.PlainText
        color: !button.enabled ? Theme.subtleTextColor
                               : button.primary ? Theme.buttonTextColor
                                                : Theme.mutedButtonTextColor
        font.family: Theme.textFontFamily
        font.pixelSize: 13
        font.weight: Font.DemiBold
    }

    MouseArea {
        id: mouse

        anchors.fill: parent
        hoverEnabled: true
        cursorShape: Qt.PointingHandCursor
        onClicked: button.clicked()
    }
}
