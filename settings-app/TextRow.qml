import QtQuick
import FlotsamSettings 1.0

SettingRow {
    id: row

    property string stored: UserConfig[keyName]
    property alias placeholder: field.placeholderText
    property alias field: field

    ConfigTextField {
        id: field

        width: 230
        savedText: row.stored
        onCommitted: text => ConfigStore.writeText(row.keyName, text)
    }
}
