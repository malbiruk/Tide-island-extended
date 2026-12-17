import QtQuick
import FlotsamSettings 1.0

// A setting: its name and help on the left, its control on the right or, when there is no room, below.
Item {
    id: row

    property string title: ""
    property string help: ""
    property string unit: ""
    // Its key in userconfig.json.
    property string keyName: ""
    default property alias control: slot.data

    readonly property bool narrow: width < controls.width + 28 + 180

    width: parent ? parent.width : 0
    height: narrow ? labels.height + 10 + controls.height : Math.max(49, labels.height)

    // Between this row and the one above it.
    Rectangle {
        visible: row.y > 0
        y: -17
        width: parent.width
        height: 1
        color: Theme.splitLineColor
    }

    Column {
        id: labels

        width: row.narrow ? row.width : row.width - controls.width - 28
        opacity: row.enabled ? 1 : 0.4
        spacing: 5

        Text {
            width: parent.width
            text: row.title
            textFormat: Text.PlainText
            color: Theme.textColor
            wrapMode: Text.Wrap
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

        x: row.narrow ? 0 : row.width - width
        y: row.narrow ? labels.height + 10 : (row.height - height) / 2
        opacity: labels.opacity
        spacing: 8

        Row {
            id: slot

            spacing: 8
        }

        Text {
            visible: row.unit !== ""
            width: 18
            anchors.verticalCenter: parent.verticalCenter
            text: row.unit
            textFormat: Text.PlainText
            color: Theme.subtleTextColor
            font.family: Theme.textFontFamily
            font.pixelSize: 14
        }
    }
}
