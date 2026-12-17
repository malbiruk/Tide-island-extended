import QtQuick
import FlotsamSettings 1.0

SettingRow {
    id: row

    property string placeholder: ""

    ConfigTextField {
        width: 230
        placeholderText: row.placeholder
        savedText: UserConfig[row.keyName]
        onCommitted: text => ConfigStore.writeText(row.keyName, text)
    }
}
