import QtQuick
import QtQuick.Controls
import FlotsamSettings 1.0

Rectangle {
    id: root

    property int revision: 0
    readonly property var backendOptions: [
        { "label": "Auto", "value": "auto" },
        { "label": "PPD / tuned-ppd", "value": "powerprofilesctl" },
        { "label": "TLP", "value": "tlp" },
        { "label": "Disabled", "value": "disabled" }
    ]
    readonly property var permissionOptions: [
        { "label": "Disabled", "value": "skip" },
        { "label": "Ask", "value": "ask" }
    ]

    color: Theme.cardBgColor
    radius: 16
    border.width: 1
    border.color: Theme.splitLineColor
    implicitHeight: tlpColumn.implicitHeight + 36

    function textValue(key, fallback) {
        return String(ConfigStore.value(key, fallback))
    }

    function powerProfileDriver() {
        revision
        const d = textValue("powerProfileDriver", "auto").trim().toLowerCase()
        if (d === "powerprofilesctl" || d === "tlp" || d === "disabled")
            return d
        return "auto"
    }

    function savePowerProfileDriver(value) {
        ConfigStore.setValue("powerProfileDriver", value)
        ConfigStore.save()
        revision += 1
    }

    function isPowerProfilesCtlActive() {
        const d = powerProfileDriver()
        if (d === "powerprofilesctl") return true
        if (d === "auto" && backend.hasPowerProfiles) return true
        return false
    }

    function isTlpActive() {
        const d = powerProfileDriver()
        if (d === "tlp") return true
        if (d === "auto" && !backend.hasPowerProfiles) return true
        return false
    }

    function permissionMode() {
        revision
        return textValue("tlpPermissionMode", "skip").trim() === "skip" ? "skip" : "ask"
    }

    function savePermissionMode(mode) {
        ConfigStore.setValue("tlpPermissionMode", mode)
        ConfigStore.save()
        revision += 1
    }

    Column {
        id: tlpColumn

        anchors.top: parent.top
        anchors.topMargin: 18
        anchors.left: parent.left
        anchors.leftMargin: 18
        anchors.right: parent.right
        anchors.rightMargin: 18
        spacing: 16

        BackendModeRow {
            width: parent.width
        }

        Rectangle {
            width: parent.width
            height: 1
            visible: root.isTlpActive()
            color: Theme.splitLineColor
        }

        PermissionModeRow {
            visible: root.isTlpActive()
            width: parent.width
        }
    }

    component BackendModeRow: Item {
        id: row

        height: 49

        Row {
            id: headerRow
            anchors.left: parent.left
            anchors.top: parent.top
            spacing: 8
            height: rowTitle.implicitHeight

            Text {
                id: rowTitle
                text: "Backend"
                color: Theme.textColor
                font.family: Theme.textFontFamily
                font.pixelSize: 18
            }

            Rectangle {
                visible: root.isPowerProfilesCtlActive()
                anchors.verticalCenter: rowTitle.verticalCenter
                width: statusBadgeText.implicitWidth + 12
                height: 20
                radius: 5
                color: backend.hasPowerProfiles ? Theme.componentBgColor : Theme.cardBgColor
                border.width: 1
                border.color: backend.hasPowerProfiles ? Theme.selectedColor : Theme.inputBorderColor

                Text {
                    id: statusBadgeText
                    anchors.centerIn: parent
                    text: backend.hasPowerProfiles ? "Active" : "Not Found"
                    color: backend.hasPowerProfiles ? Theme.textColor : Theme.subtleTextColor
                    font.family: Theme.textFontFamily
                    font.pixelSize: 11
                    font.weight: Font.DemiBold
                }
            }
        }

        Text {
            text: {
                const mode = root.powerProfileDriver();
                if (mode === "powerprofilesctl")
                    return backend.hasPowerProfiles
                        ? "Using power-profiles-daemon or tuned-ppd (no password required)"
                        : "Neither power-profiles-daemon nor tuned-ppd was found";
                if (mode === "tlp")
                    return "Use TLP power management daemon (asks for your password)";
                if (mode === "disabled")
                    return "Hide power profile controls from the Control Center";
                return backend.hasPowerProfiles
                    ? "Automatic: using power-profiles-daemon or tuned-ppd (no root password needed)"
                    : backend.hasTlp()
                        ? "Automatic: using TLP (asks for your password)"
                        : "Automatic: no supported power service found";
            }
            textFormat: Text.PlainText
            anchors.left: headerRow.left
            anchors.top: headerRow.bottom
            anchors.topMargin: 5
            width: Math.max(80, parent.width - backendGroup.width - 28)
            color: Theme.subtleTextColor
            elide: Text.ElideRight
            font.family: Theme.textFontFamily
            font.pixelSize: 14
        }

        ButtonGroup {
            id: backendGroup

            anchors.right: parent.right
            anchors.verticalCenter: parent.verticalCenter
            options: root.backendOptions
            selectedValue: root.powerProfileDriver()

            onSelected: function(value) {
                root.savePowerProfileDriver(value)
            }
        }
    }

    component PermissionModeRow: Item {
        id: row

        height: 49

        Text {
            id: rowTitle

            text: "TLP Permission"
            anchors.left: parent.left
            anchors.top: parent.top
            color: Theme.textColor
            font.family: Theme.textFontFamily
            font.pixelSize: 18
        }

        Text {
            text: root.permissionMode() === "skip"
                ? "Hide TLP power profile controls"
                : "Ask through the system authentication dialog"
            anchors.left: rowTitle.left
            anchors.top: rowTitle.bottom
            anchors.topMargin: 5
            width: Math.max(80, parent.width - permissionGroup.width - 28)
            color: Theme.subtleTextColor
            elide: Text.ElideRight
            font.family: Theme.textFontFamily
            font.pixelSize: 14
        }

        ButtonGroup {
            id: permissionGroup

            anchors.right: parent.right
            anchors.verticalCenter: parent.verticalCenter
            options: root.permissionOptions
            selectedValue: root.permissionMode()

            onSelected: function(value) {
                root.savePermissionMode(value)
            }
        }
    }

    component ButtonGroup: Row {
        id: group

        signal selected(string value)

        property var options: []
        property string selectedValue: ""

        width: implicitWidth
        height: implicitHeight
        spacing: 6

        Repeater {
            model: group.options

            Rectangle {
                id: option

                property bool selectedState: group.selectedValue === modelData.value

                width: Math.max(74, optionText.implicitWidth + 24)
                height: 36
                radius: 7
                color: selectedState ? Theme.cardBgColor
                                     : optionMouse.pressed ? Theme.controlPressedColor
                                                           : Theme.componentBgColor
                border.width: 1
                border.color: Theme.inputBorderColor

                Behavior on color {
                    ColorAnimation { duration: Theme.animationDuration }
                }

                Behavior on border.color {
                    ColorAnimation { duration: Theme.animationDuration }
                }

                Text {
                    id: optionText

                    anchors.centerIn: parent
                    text: modelData.label
                    textFormat: Text.PlainText
                    color: option.selectedState ? Theme.textColor : Theme.secondaryTextColor
                    font.family: Theme.textFontFamily
                    font.pixelSize: 14
                    font.weight: option.selectedState ? Font.DemiBold : Font.Normal
                }

                MouseArea {
                    id: optionMouse

                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor

                    onClicked: group.selected(modelData.value)
                }
            }
        }
    }
}
