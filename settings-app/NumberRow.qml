import QtQuick
import FlotsamSettings 1.0

SettingRow {
    id: row

    property int minimum: 1
    property int maximum: 1000
    // What stands before the field.
    default property alias before: before.data

    Row {
        id: before

        anchors.verticalCenter: parent.verticalCenter
    }

    ConfigTextField {
        width: 72
        savedText: String(UserConfig[row.keyName])
        inputMethodHints: Qt.ImhDigitsOnly
        validator: RegularExpressionValidator { regularExpression: /\d{1,4}/ }
        onCommitted: text => ConfigStore.write(row.keyName, Math.max(row.minimum, Math.min(row.maximum, Number(text))))
    }
}
