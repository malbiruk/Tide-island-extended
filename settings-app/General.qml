import QtQuick
import QtQuick.Effects
import FlotsamSettings 1.0

PagePanel {
    id: root

    title: "General"
    titleGap: 34

    SectionCard {
        title: "Island apperance"

        ChoiceRow {
            title: "Island Edge"
            help: "Screen edge the island is attached to"
            keyName: "islandEdge"
            buttonWidth: 82
            options: [
                { label: "Top", value: "top" },
                { label: "Bottom", value: "bottom" }
            ]
        }

        SplitLine {}

        SwitchRow {
            title: "Above Fullscreen"
            help: "Show the island above fullscreen windows (uses the overlay layer)"
            keyName: "islandAboveFullscreen"
        }

        SplitLine {}

        NumberRow {
            title: "Island Width"
            help: "Width of island in clock mode"
            keyName: "islandWidth"
        }

        SplitLine {}

        NumberRow {
            title: "Island Height"
            help: "Height of island in clock mode"
            keyName: "islandHeight"
        }

        SplitLine {}

        NumberRow {
            title: "Background Transparency"
            help: "Opacity of the island background (0 = fully transparent, 100 = solid)"
            keyName: "islandBackgroundOpacity"
            minimum: 0
            maximum: 100
        }

        SplitLine {}

        SwitchRow {
            title: "Background Blur"
            help: "Blur behind the island and all detail panels"
            keyName: "islandBlurEnabled"
        }

        SplitLine {}

        ChoiceRow {
            title: "Clock Format"
            help: "Choose 12-hour or 24-hour time"
            keyName: "clockFormat"
            buttonWidth: 82
            options: [
                { label: "12 hour", value: "12" },
                { label: "24 hour", value: "24" }
            ]
        }

        SplitLine {}

        ChoiceRow {
            title: "Island Battery"
            help: "When the island shows the battery (Low: below the threshold)"
            keyName: "islandBatteryMode"
            buttonWidth: 82
            options: [
                { label: "Low", value: "low" },
                { label: "Always", value: "always" },
                { label: "Never", value: "never" }
            ]
        }

        SplitLine { visible: batteryThreshold.visible }

        NumberRow {
            id: batteryThreshold

            title: "Battery Threshold"
            help: "Low shows the battery below this charge (%)"
            keyName: "islandBatteryThreshold"
            minimum: 5
            maximum: 100
            visible: UserConfig.islandBatteryMode === "low"
        }

        SplitLine {}

        NumberRow {
            title: "Reserved Space"
            help: "Screen space reserved for the island at its edge (exclusive zone)"
            keyName: "islandExclusiveZone"
            minimum: 0
        }

        SplitLine {}

        NumberRow {
            title: "Edge Margin"
            help: "Distance between the island and its screen edge"
            keyName: "islandTopMargin"
            minimum: 0
        }

        SplitLine {}

        NumberRow {
            title: "Island Position"
            help: "X position of island"
            keyName: "islandPositionX"
            minimum: 0
            maximum: 100
        }
    }

    SectionCard {
        title: "Profile & System Glance"

        AvatarRow {
            title: "Profile Avatar"
            description: "Avatar shown in the System Glance dashboard"
        }
    }

    SectionCard {
        title: "Notifications"

        SwitchRow {
            title: "Do Not Disturb"
            help: "Silence notification pop-ups; the bell in the notification center toggles this too"
            keyName: "doNotDisturb"
        }

        SplitLine {}

        NumberRow {
            title: "Pop-up Duration"
            help: "Seconds a notification stays up (critical ones stay until dismissed)"
            keyName: "notificationTimeout"
            maximum: 600
        }

        SplitLine {}

        NumberRow {
            title: "Low-Priority Duration"
            help: "Seconds a low-urgency notification stays up"
            keyName: "notificationTimeoutLow"
            maximum: 600
        }
    }

    SectionCard {
        title: "Control Center"

        CommandRow {
            title: "Caffeine Command"
            description: "Adds a caffeine button to the Display card. Runs as \"<command> toggle\" and \"<command> status\"; status must print on or off. Split like a shell: quote with ' or \", escape with \\, a leading ~/ is your home; no variables or pipes"
            keyName: "idleInhibitCommand"
            placeholderText: "Not set"
            width: parent.width
        }

        CommandRow {
            title: "Lock Command"
            description: "Screen locker for the power menu's Lock, e.g. gtklock -d. Empty tries gtklock, loginctl lock-session, then swaylock. Split like a shell: quote with ' or \", escape with \\, a leading ~/ is your home; no variables or pipes"
            keyName: "lockCommand"
            placeholderText: "Automatic"
            width: parent.width
        }
    }

    TlpSettings {}

    SectionCard {
        title: "Synced Lyrics"

        SwitchRow {
            title: "Enable Synced Lyrics"
            help: "Sends title, artist, album and length of each track to lrclib.net and lrc.cx. If they have no synced lyrics within 1.8 seconds, title and artist also go to NetEase, QQ Music and Kugou."
            keyName: "lyricsEnabled"
        }
    }

    WeatherSettings {}

    component SplitLine: Rectangle {
        width: parent.width
        height: 1
        color: Theme.splitLineColor
    }

    component CommandRow: Item {
        id: commandRow

        property string title: ""
        property string description: ""
        property string keyName: ""
        property string placeholderText: ""

        height: Math.max(49, commandLabels.implicitHeight)

        Column {
            id: commandLabels
            anchors.left: parent.left
            anchors.right: commandControls.left
            anchors.rightMargin: 18
            anchors.top: parent.top
            spacing: 5

            Text {
                text: commandRow.title
                textFormat: Text.PlainText
                font.family: Theme.textFontFamily
                font.pixelSize: 18
                color: Theme.textColor
            }

            Text {
                width: parent.width
                text: commandRow.description
                textFormat: Text.PlainText
                font.family: Theme.textFontFamily
                font.pixelSize: 14
                color: Theme.subtleTextColor
                wrapMode: Text.Wrap
            }
        }

        Row {
            id: commandControls
            anchors.right: parent.right
            anchors.verticalCenter: parent.verticalCenter
            spacing: 8

            ConfigTextField {
                id: commandField
                width: Math.max(160, Math.min(260, (commandRow.width - 320) / 2))
                height: 36
                placeholderText: commandRow.placeholderText
                textPixelSize: 13
                savedText: ConfigStore.text(commandRow.keyName)
                onCommitted: text => ConfigStore.writeText(commandRow.keyName, text)
            }

            PushButton {
                text: "Clear"
                enabled: commandField.text.length > 0
                onClicked: commandField.commit("")
            }
        }
    }

    component AvatarRow: Item {
        id: row

        property string title: ""
        property string description: ""
        readonly property string keyName: "avatarPath"

        width: parent.width
        height: 64

        HiddenPathDialog {
            id: fileDialog

            nameFilters: ["*.png", "*.jpg", "*.jpeg", "*.webp", "*.svg", "*.gif", "*.bmp"]
            onPathAccepted: path => field.commit(path)
        }

        DropArea {
            id: rowDropArea
            anchors.fill: parent
            onDropped: function(drop) {
                let p = "";
                if (drop.hasUrls && drop.urls && drop.urls.length > 0) {
                    let u = drop.urls[0];
                    p = (typeof u.toLocalFile === "function") ? u.toLocalFile() : String(u);
                } else if (drop.hasText) {
                    p = drop.text.trim();
                }
                if (p.length > 0) {
                    if (p.startsWith("file://")) {
                        p = decodeURIComponent(p.substring(7));
                    }
                    field.commit(p);
                }
            }
        }

        Item {
            id: avatarContainer
            width: 52
            height: 52
            anchors.left: parent.left
            anchors.verticalCenter: parent.verticalCenter

            Rectangle {
                id: avatarBg
                anchors.fill: parent
                radius: 26
                color: Theme.componentBgColor
                border.width: 1
                border.color: (rowDropArea.containsDrag || avatarMouseArea.containsMouse) ? Theme.accentColor : Theme.inputBorderColor
                Behavior on border.color { ColorAnimation { duration: 150 } }
            }

            Text {
                id: monogramText
                anchors.centerIn: parent
                visible: !avatarContainer.hasValidImage
                text: backend.homeDirectory.split("/").pop().charAt(0).toUpperCase()
                textFormat: Text.PlainText
                font.family: Theme.textFontFamily
                font.pixelSize: 20
                font.weight: Font.Bold
                color: Theme.accentColor
            }

            Image {
                id: rawImage
                anchors.fill: parent
                // The one the island uses, found or set.
                source: UserConfig.avatarPath ? "file://" + UserConfig.avatarPath : ""
                fillMode: Image.PreserveAspectCrop
                visible: false
                asynchronous: true
                cache: false
            }

            Rectangle {
                id: circleMask
                anchors.fill: parent
                radius: 26
                visible: false
            }

            MultiEffect {
                anchors.fill: parent
                source: rawImage
                maskEnabled: true
                maskSource: circleMask
                visible: avatarContainer.hasValidImage
            }

            readonly property bool hasValidImage: rawImage.status === Image.Ready && (rawImage.source != "")

            Rectangle {
                anchors.fill: parent
                radius: 26
                color: Qt.rgba(0, 0, 0, 0.45)
                opacity: (rowDropArea.containsDrag || avatarMouseArea.containsMouse) ? 1 : 0
                visible: opacity > 0
                Behavior on opacity { NumberAnimation { duration: 150 } }

                Text {
                    anchors.centerIn: parent
                    text: rowDropArea.containsDrag ? "Drop" : "Change"
                    font.family: Theme.textFontFamily
                    font.pixelSize: 10
                    font.weight: Font.Bold
                    color: "#ffffff"
                }
            }

            MouseArea {
                id: avatarMouseArea
                anchors.fill: parent
                hoverEnabled: true
                cursorShape: Qt.PointingHandCursor
                onClicked: fileDialog.openForPath(field.text)
            }
        }

        Column {
            anchors.left: avatarContainer.right
            anchors.leftMargin: 16
            anchors.right: controlsRow.left
            anchors.rightMargin: 12
            anchors.verticalCenter: parent.verticalCenter
            spacing: 4

            Text {
                text: row.title
                textFormat: Text.PlainText
                font.family: Theme.textFontFamily
                font.pixelSize: 18
                color: Theme.textColor
            }

            Text {
                text: row.description
                textFormat: Text.PlainText
                font.family: Theme.textFontFamily
                font.pixelSize: 13
                color: Theme.subtleTextColor
                elide: Text.ElideRight
                width: parent.width
            }
        }

        Row {
            id: controlsRow
            anchors.right: parent.right
            anchors.verticalCenter: parent.verticalCenter
            spacing: 8

            ConfigTextField {
                id: field
                width: Math.max(160, Math.min(260, (row.width - 320) / 2))
                height: 36
                placeholderText: "Auto-detect (~/.face, avatar.png)"
                textPixelSize: 13
                savedText: ConfigStore.text(row.keyName)
                onCommitted: text => ConfigStore.writeText(row.keyName, text)
            }

            PushButton {
                id: saveBtn
                text: "Save"
                primary: true
                visible: field.text.trim() !== field.savedText
                onClicked: field.commit(field.text)
            }

            PushButton {
                text: "Browse"
                primary: !saveBtn.visible
                onClicked: fileDialog.openForPath(field.text)
            }

            PushButton {
                text: "Clear"
                enabled: field.text.length > 0
                onClicked: field.commit("")
            }
        }
    }
}
