import QtQuick
import QtQuick.Controls
import FlotsamSettings 1.0

ApplicationWindow {
    id: window
    visible: true
    width: 1000
    height: 600
    minimumWidth: 800
    minimumHeight: 500
    title: "flotsam Settings"
    color: Theme.totalBgColor
    palette.window: Theme.totalBgColor
    palette.windowText: Theme.textColor
    palette.base: Theme.inputBgColor
    palette.alternateBase: Theme.componentBgColor
    palette.text: Theme.textColor
    palette.button: Theme.mutedButtonColor
    palette.buttonText: Theme.mutedButtonTextColor
    palette.highlight: Theme.selectedColor
    palette.highlightedText: Theme.buttonTextColor
    palette.placeholderText: Theme.subtleTextColor

    property int currentPage: 0

    // Takes the keyboard from the control that is no longer seen.
    onCurrentPageChanged: contentItem.forceActiveFocus()

    onActiveChanged: {
        if (active)
            backend.reload()
    }

    Behavior on color {
        ColorAnimation { duration: Theme.animationDuration }
    }

    Rectangle{// main split line
        id:mainSplitLine
        height: parent.height - 60
        width:2
        color: Theme.splitLineColor
        x: 180
        y: 30

        DragHandler {
            target: parent
            xAxis.enabled: true
            yAxis.enabled: false
            xAxis.minimum: 50
            xAxis.maximum: 250
        }

        MouseArea{
            anchors.fill:parent
            acceptedButtons: Qt.NoButton
            cursorShape: Qt.SizeHorCursor
        }
    }

    Item{
        id: outline
        width: mainSplitLine.x
        height:window.height
        
        Item {
            id: titleBlock
            anchors.horizontalCenter: parent.horizontalCenter
            y: 70
            width: mainSplitLine.x
            height: 60

            Column {
                id: titleCol
                anchors.centerIn: parent
                spacing: 2

                Text {
                    id: title
                    anchors.horizontalCenter: parent.horizontalCenter
                    color: titleMouse.containsMouse ? Theme.selectedColor : Theme.textColor
                    text: mainSplitLine.x < 110 ? "F" : "flotsam"
                    font.pixelSize: 22
                    font.family: Theme.titleFontFamily

                    Behavior on color { ColorAnimation { duration: Theme.animationDuration } }
                }

                Text {
                    id: subTitle
                    anchors.horizontalCenter: parent.horizontalCenter
                    visible: mainSplitLine.x >= 110
                    color: Theme.selectedColor
                    text: "Settings"
                    font.pixelSize: 13
                    font.family: Theme.titleFontFamily
                    font.weight: Font.DemiBold
                    font.letterSpacing: 1.5
                }
            }

            MouseArea {
                id: titleMouse
                anchors.fill: parent
                hoverEnabled: true
                cursorShape: Qt.PointingHandCursor
                onClicked: Qt.openUrlExternally("https://github.com/malbiruk/flotsam")
            }
        }

        Repeater {
            model: pages.children

            Text {
                id: pageButton

                required property int index
                required property Item modelData

                anchors.horizontalCenter: parent.horizontalCenter
                y: 210 + 55 * index
                color: window.currentPage === index ? Theme.selectedColor : Theme.textColor
                text: pageTitle.width > mainSplitLine.x ? pageTitle.text.charAt(0) : pageTitle.text
                textFormat: Text.PlainText
                font.family: Theme.titleFontFamily
                font.pixelSize: 23

                TextMetrics {
                    id: pageTitle
                    font: pageButton.font
                    text: pageButton.modelData.title
                }

                Behavior on color { ColorAnimation { duration: Theme.animationDuration } }

                MouseArea {
                    anchors.fill: parent
                    onClicked: window.currentPage = pageButton.index
                }
            }
        }

        Text {
            id: appearanceButton

            anchors.horizontalCenter: parent.horizontalCenter
            anchors.bottom: parent.bottom
            anchors.bottomMargin: 42
            text: Theme.darkMode ? "Dark" : "Light"
            color: Theme.textColor
            font.family: Theme.titleFontFamily
            font.pixelSize: 23

            Behavior on color {
                ColorAnimation { duration: Theme.animationDuration }
            }

            MouseArea {
                anchors.fill: parent
                anchors.margins: -10
                hoverEnabled: true
                cursorShape: Qt.PointingHandCursor
                onEntered: appearanceButton.color = Theme.selectedColor
                onExited: appearanceButton.color = Theme.textColor
                onClicked: backend.setColorScheme(Theme.darkMode ? "light" : "dark")
            }
        }

    }



    Item{
        id: pages
        anchors.left: mainSplitLine.right
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.bottom: parent.bottom

        LookPage {
            shown: window.currentPage === 0
        }

        BehaviorPage {
            shown: window.currentPage === 1
        }

        WhatItShowsPage {
            shown: window.currentPage === 2
        }

        SystemPage {
            shown: window.currentPage === 3
        }
    }

    Rectangle {
        id: configErrorBanner

        readonly property bool hasError: ConfigStore.errorString.length > 0

        z: 20
        visible: hasError
        opacity: hasError ? 1 : 0
        anchors.left: mainSplitLine.right
        anchors.leftMargin: 24
        anchors.right: parent.right
        anchors.rightMargin: 24
        anchors.bottom: parent.bottom
        anchors.bottomMargin: 18
        height: Math.max(48, errorText.implicitHeight + 20)
        radius: 8
        color: Theme.errorBgColor
        border.width: 1
        border.color: Theme.errorBorderColor

        Behavior on opacity { NumberAnimation { duration: Theme.animationDuration } }

        Text {
            id: errorText

            anchors.left: parent.left
            anchors.leftMargin: 16
            anchors.right: retryButton.left
            anchors.rightMargin: 16
            anchors.verticalCenter: parent.verticalCenter
            text: "Config file error: " + ConfigStore.errorString
            textFormat: Text.PlainText
            color: Theme.errorTextColor
            wrapMode: Text.Wrap
            maximumLineCount: 2
            elide: Text.ElideRight
            font.family: Theme.textFontFamily
            font.pixelSize: 13
        }

        Rectangle {
            id: retryButton

            width: 112
            height: 32
            anchors.right: parent.right
            anchors.rightMargin: 10
            anchors.verticalCenter: parent.verticalCenter
            radius: 6
            color: retryMouse.pressed ? Theme.buttonPressedColor
                                      : retryMouse.containsMouse ? Theme.buttonHoverColor
                                                                 : Theme.buttonColor

            Behavior on color { ColorAnimation { duration: Theme.animationDuration } }

            Text {
                anchors.centerIn: parent
                text: "Retry"
                color: Theme.buttonTextColor
                font.family: Theme.textFontFamily
                font.pixelSize: 13
            }

            MouseArea {
                id: retryMouse

                anchors.fill: parent
                hoverEnabled: true
                cursorShape: Qt.PointingHandCursor
                onClicked: ConfigStore.save()
            }
        }
    }
}
