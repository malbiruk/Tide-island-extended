import QtQuick
import FlotsamSettings 1.0

// A headline over a card with the rows of its settings.
Column {
    id: section

    property string title: ""
    default property alias rows: rowColumn.data

    width: parent ? parent.width : 0
    spacing: 15

    Text {
        x: 2
        text: section.title
        textFormat: Text.PlainText
        color: Theme.textColor
        font.family: Theme.titleFontFamily
        font.pixelSize: 23
    }

    Rectangle {
        width: parent.width
        height: rowColumn.height + 36
        radius: 16
        color: Theme.cardBgColor
        border.width: 1
        border.color: Theme.splitLineColor

        Column {
            id: rowColumn

            x: 18
            y: 18
            width: parent.width - 36
            spacing: 33 // The rows draw a line in the middle.
        }
    }
}
