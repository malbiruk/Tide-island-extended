import QtQuick
import FlotsamSettings 1.0

PagePanel {
    title: "Font"

    SectionCard {
        title: "Font settings"
        padding: 15
        gap: 15

        TextRow {
            title: "Icon Font Family"
            help: "Font used for island icon glyphs"
            keyName: "iconFontFamily"
            placeholder: "JetBrainsMono Nerd Font"
        }

        SplitLine {}

        TextRow {
            title: "Text Font Family"
            help: "Body and paragraph text font"
            keyName: "textFontFamily"
            placeholder: "Sans Serif"
        }

        SplitLine {}

        TextRow {
            title: "Hero Font Family"
            help: "Heading and hero text font"
            keyName: "heroFontFamily"
            placeholder: "Sans Serif"
        }

        SplitLine {}

        TextRow {
            title: "Time Font Family"
            help: "Clock and time display font"
            keyName: "timeFontFamily"
            placeholder: "Sans Serif"
        }

        SplitLine {}

        NumberRow {
            title: "Body Font Size"
            help: "Base pixel size for body text"
            keyName: "bodyFontSize"
            maximum: 200
        }

        SplitLine {}

        NumberRow {
            title: "Title Font Size"
            help: "Base pixel size for headings and hero text"
            keyName: "titleFontSize"
            maximum: 200
        }

        SplitLine {}

        NumberRow {
            title: "Icon Font Size"
            help: "Base pixel size for icon glyphs"
            keyName: "iconFontSize"
            maximum: 200
        }
    }

    component SplitLine: Rectangle {
        width: parent.width
        height: 1
        color: Theme.splitLineColor
    }
}
