import QtQuick
import FlotsamSettings 1.0

SettingRow {
    id: row

    property alias options: buttons.options
    property alias buttonWidth: buttons.buttonWidth
    property var selected: UserConfig[keyName]
    property var store: value => ConfigStore.write(keyName, value)

    ChoiceButtons {
        id: buttons

        selected: row.selected
        onChosen: value => row.store(value)
    }
}
