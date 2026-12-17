import QtQuick
import FlotsamSettings 1.0

PagePanel {
    id: root

    title: "Interaction"

    // The shell matches a click against the primary, secondary and middle slots
    // in that order, so the app always gives each slot its own mouse button;
    // a "none" slot sharing a button would swallow another slot's action.
    readonly property var clickSlots: [
        { prefix: "dynamicIslandPrimary", button: 1 },
        { prefix: "dynamicIslandSecondary", button: 3 },
        { prefix: "dynamicIslandMiddle", button: 2 }
    ]

    function clickAction(button) {
        const slot = clickSlots.find(slot => UserConfig[slot.prefix + "Button"] === button)
        return slot ? UserConfig[slot.prefix + "Action"] : "none"
    }

    function setClickAction(button, action) {
        const actions = clickSlots.map(slot => slot.button === button ? action : clickAction(slot.button))
        clickSlots.forEach((slot, index) => {
            ConfigStore.setValue(slot.prefix + "Button", slot.button)
            ConfigStore.setValue(slot.prefix + "Action", actions[index])
        })
        ConfigStore.save()
    }

    SectionCard {
        title: "Click"
        padding: 15
        gap: 15

        ClickRow {
            title: "Left Click"
            help: "Action for a left click on the island"
            keyName: "dynamicIslandPrimaryAction"
            button: 1
        }

        SplitLine {}

        ClickRow {
            title: "Middle Click"
            help: "Action for a middle click on the island"
            keyName: "dynamicIslandMiddleAction"
            button: 2
        }

        SplitLine {}

        ClickRow {
            title: "Right Click"
            help: "Action for a right click on the island"
            keyName: "dynamicIslandSecondaryAction"
            button: 3
        }
    }

    SectionCard {
        title: "Hover"
        padding: 15
        gap: 15

        ChoiceRow {
            title: "Hover Expand"
            help: "Choose what opens when the island is hovered"
            keyName: "hoverExpandAction"
            options: [
                { label: "Disabled", value: 0 },
                { label: "Control Center", value: 2 }
            ]
        }

        SplitLine {}

        ChoiceRow {
            title: "Auto Hide"
            help: ({
                smart: "Needs driftwm for now; elsewhere always visible",
                always: "Hidden until the pointer reaches the screen edge",
                never: "Always visible"
            })[UserConfig.islandAutoHideMode]
            keyName: "islandAutoHideEnabled"
            // Booleans, which older versions read too.
            selected: ({ smart: "smart", always: true, never: false })[UserConfig.islandAutoHideMode]
            options: [
                { label: "When covered", value: "smart" },
                { label: "Always", value: true },
                { label: "Never", value: false }
            ]
        }

        KeepActivitiesAutoHideRow {
            width: parent.width
        }

        SplitLine {}

        SettingRow {
            title: "Hide Delay"
            help: "Delay after the pointer leaves the island"
            keyName: "islandAutoHideDelayMs"
            enabled: UserConfig.islandAutoHideMode !== "never"

            ConfigTextField {
                width: 72
                textPixelSize: 14
                savedText: String(Math.round(UserConfig.islandAutoHideDelayMs / 100) / 10)
                inputMethodHints: Qt.ImhFormattedNumbersOnly
                validator: RegularExpressionValidator { regularExpression: /\d{1,2}([.,]\d)?/ }
                onCommitted: text => ConfigStore.write("islandAutoHideDelayMs",
                    Math.max(100, Math.min(10000, Math.round(Number(text.replace(",", ".")) * 1000))))
            }

            Text {
                anchors.verticalCenter: parent.verticalCenter
                text: "s"
                color: Theme.subtleTextColor
                font.family: Theme.textFontFamily
                font.pixelSize: 14
            }
        }
    }

    SectionCard {
        title: "Privacy Indicators"
        padding: 15
        gap: 15

        SwitchRow {
            title: "Camera Bubble"
            help: "Show camera indicator bubble on the island when in use"
            keyName: "privacyCameraBubbleEnabled"
        }

        SplitLine {}

        SwitchRow {
            title: "Microphone Bubble"
            help: "Show microphone indicator bubble on the island when in use"
            keyName: "privacyMicBubbleEnabled"
        }
    }

    component SplitLine: Rectangle {
        width: parent.width
        height: 1
        color: Theme.splitLineColor
    }

    component ClickRow: ChoiceRow {
        id: row

        property int button

        selected: root.clickAction(button)
        store: action => root.setClickAction(button, action)
        options: [
            { label: "None", value: "none" },
            { label: "Control Center", value: "toggleControlCenter" },
            { label: "Clipboard", value: "toggleClipboard" }
        ]
    }

    component KeepActivitiesAutoHideRow: Item {
        id: row
        height: 49

        enabled: UserConfig.islandAutoHideMode === "always"
        opacity: enabled ? 1.0 : 0.4

        Text {
            id: rowTitle
            text: "Keep Activities Visible"
            anchors.left: parent.left
            anchors.leftMargin: 24
            anchors.top: parent.top
            color: Theme.textColor
            font.family: Theme.textFontFamily
            font.pixelSize: 16
        }

        Text {
            text: "Stay revealed while music or the battery is showing"
            anchors.left: rowTitle.left
            anchors.top: rowTitle.bottom
            anchors.topMargin: 5
            width: Math.max(80, parent.width - keepActivitiesSwitch.width - 52)
            color: Theme.subtleTextColor
            elide: Text.ElideRight
            font.family: Theme.textFontFamily
            font.pixelSize: 13
        }

        ToggleSwitch {
            id: keepActivitiesSwitch
            anchors.right: parent.right
            anchors.verticalCenter: parent.verticalCenter
            checked: UserConfig.islandAutoHideKeepActivities

            onToggled: function(checked) {
                ConfigStore.write("islandAutoHideKeepActivities", checked)
            }
        }
    }
}
