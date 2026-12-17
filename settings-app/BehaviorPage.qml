import QtQuick
import FlotsamSettings 1.0

PagePanel {
    id: page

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

    title: "Behavior"

    SectionCard {
        title: "Hiding"

        ChoiceRow {
            title: "Hide the Island"
            help: ({
                smart: "Hidden while a window covers it. Only on driftwm for now, elsewhere always visible.",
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

        SwitchRow {
            title: "Stay for Music and Battery"
            help: "Don't hide while the island shows music or the battery. Only with Always."
            keyName: "islandAutoHideKeepActivities"
            enabled: UserConfig.islandAutoHideMode === "always"
        }

        SettingRow {
            title: "Hide Delay"
            help: "Time until the island hides after the pointer leaves it"
            keyName: "islandAutoHideDelayMs"
            unit: "s"
            enabled: UserConfig.islandAutoHideMode !== "never"

            ConfigTextField {
                width: 72
                savedText: String(Math.round(UserConfig.islandAutoHideDelayMs / 100) / 10)
                inputMethodHints: Qt.ImhFormattedNumbersOnly
                validator: RegularExpressionValidator { regularExpression: /\d{1,2}([.,]\d)?/ }
                onCommitted: text => ConfigStore.write("islandAutoHideDelayMs",
                    Math.max(100, Math.min(10000, Math.round(Number(text.replace(",", ".")) * 1000))))
            }
        }

        NumberRow {
            title: "Reserved Space"
            help: "Space kept free at the edge so windows don't go under the island. Not used with When covered on driftwm."
            keyName: "islandExclusiveZone"
            minimum: 0
            unit: "px"
        }

        SwitchRow {
            title: "Show over Fullscreen"
            help: "Keep the island above fullscreen windows"
            keyName: "islandAboveFullscreen"
        }
    }

    SectionCard {
        title: "Mouse"

        ChoiceRow {
            title: "Hover"
            help: "What opens when the pointer is on the island"
            keyName: "hoverExpandAction"
            options: [
                { label: "None", value: 0 },
                { label: "Control Center", value: 2 }
            ]
        }

        ClickRow {
            title: "Left Click"
            help: "What a left click on the clock opens"
            keyName: "dynamicIslandPrimaryAction"
            button: 1
        }

        ClickRow {
            title: "Middle Click"
            help: "What a middle click on the island opens"
            keyName: "dynamicIslandMiddleAction"
            button: 2
        }

        ClickRow {
            title: "Right Click"
            help: "What a right click on the island opens"
            keyName: "dynamicIslandSecondaryAction"
            button: 3
        }
    }

    SectionCard {
        id: monitors

        readonly property list<string> connected: Array.from(Qt.application.screens, screen => screen.name)
        // As the shell has it: on all of them when none of the listed ones is connected.
        readonly property list<string> used: {
            const listed = connected.filter(name => UserConfig.islandOutputs.includes(name))
            return listed.length > 0 ? listed : connected
        }

        function use(name, on) {
            const names = connected.filter(other => other === name ? on : used.includes(other))
            if (names.length === connected.length)
                ConfigStore.remove("islandOutputs")
            else
                ConfigStore.setValue("islandOutputs", UserConfig.islandOutputs.filter(other => !connected.includes(other)).concat(names))
            ConfigStore.save()
        }

        title: "Monitors"
        // Elsewhere Qt doesn't have the names that the island knows.
        visible: Qt.platform.pluginName.startsWith("wayland")

        Repeater {
            model: Qt.application.screens

            SettingRow {
                id: monitor

                required property var modelData
                readonly property bool used: monitors.used.includes(modelData.name)

                title: [modelData.name, [modelData.manufacturer, modelData.model].join(" ").trim()].filter(Boolean).join(" · ")
                help: enabled ? "Show the island, its pop-ups and notifications on this monitor" : "The island needs at least one monitor"
                keyName: "islandOutputs"
                enabled: !used || monitors.used.length > 1

                ToggleSwitch {
                    checked: monitor.used
                    onToggled: checked => monitors.use(monitor.modelData.name, checked)
                }
            }
        }
    }

    component ClickRow: ChoiceRow {
        property int button

        selected: page.clickAction(button)
        store: action => page.setClickAction(button, action)
        options: [
            { label: "None", value: "none" },
            { label: "Control Center", value: "toggleControlCenter" },
            { label: "Clipboard", value: "toggleClipboard" }
        ]
    }
}
