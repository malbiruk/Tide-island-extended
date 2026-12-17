import QtQuick
import FlotsamSettings 1.0

// A setting: its name and a line of help on the left, its control on the right.
Item {
    id: row

    property string title: ""
    property string help: ""
    // Its key in userconfig.json.
    property string keyName: ""
    default property alias control: controls.data

    width: parent ? parent.width : 0
    height: Math.max(49, labels.height)
    opacity: enabled ? 1 : 0.4

    Column {
        id: labels

        width: Math.max(80, row.width - controls.width - 28)
        spacing: 5

        Text {
            width: parent.width
            text: row.title
            textFormat: Text.PlainText
            color: Theme.textColor
            font.family: Theme.textFontFamily
            font.pixelSize: 18
        }

        Text {
            width: parent.width
            text: row.help
            textFormat: Text.PlainText
            color: Theme.subtleTextColor
            wrapMode: Text.Wrap
            font.family: Theme.textFontFamily
            font.pixelSize: 14
        }
    }

    Row {
        id: controls

        anchors.right: parent.right
        anchors.verticalCenter: parent.verticalCenter
        spacing: 8
    }
}
