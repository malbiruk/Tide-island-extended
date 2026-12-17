import QtQuick
import FlotsamSettings 1.0

SettingRow {
    id: row

    ToggleSwitch {
        Accessible.name: row.title
        checked: UserConfig[row.keyName] === true
        onToggled: checked => ConfigStore.write(row.keyName, checked)
    }
}
