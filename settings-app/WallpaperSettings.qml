import QtQuick
import FlotsamSettings 1.0

PagePanel {
    title: "Colors"

    SectionCard {
        title: "Color Palette"

        SwitchRow {
            title: "Dynamic Color Palette"
            help: "Sync island and controls with your colors.json palette"
            keyName: "colorPaletteEnabled"
        }

        Rectangle {
            width: parent.width
            height: 1
            color: Theme.splitLineColor
        }

        TextRow {
            title: "Colors File Path"
            help: "Custom colors.json path (empty for " + backend.configDir + "/colors.json)"
            keyName: "colorsFilePath"
            placeholder: backend.configDir + "/colors.json"
        }
    }
}
