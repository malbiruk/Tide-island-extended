import QtQuick
import IslandBackend

// The compositor blurs what is behind the window. This layer gives that
// material its tint and a quiet edge without blurring foreground content.
Rectangle {
    id: root

    // Follows the island's own opacity, so popups beside it match its material.
    property real materialOpacity: UserConfig.islandBackgroundOpacity / 100
    property color tint: StyleTokens.panel

    radius: 10
    color: Qt.rgba(tint.r, tint.g, tint.b, materialOpacity)
    border.width: 2
    border.color: StyleTokens.surfaceBorder
    antialiasing: true

    Rectangle {
        anchors.fill: parent
        anchors.margins: 2
        radius: Math.max(0, root.radius - 2)
        gradient: Gradient {
            GradientStop { position: 0; color: "#0cffffff" }
            GradientStop { position: 0.45; color: "#02ffffff" }
            GradientStop { position: 1; color: "#04000000" }
        }
    }
}
