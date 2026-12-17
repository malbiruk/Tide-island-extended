import QtQuick
import FlotsamSettings 1.0

// A page: its title over the cards, scrolled by the wheel. Changing pages fades.
Flickable {
    id: page

    property string title: ""
    property bool shown: true
    property Item focused
    default property alias cards: column.data

    anchors.fill: parent
    visible: opacity > 0
    opacity: shown ? 1 : 0
    clip: true
    contentHeight: column.y + column.height + 40
    boundsBehavior: Flickable.StopAtBounds
    boundsMovement: Flickable.StopAtBounds
    interactive: false

    // Tab also goes to the controls that are scrolled out of view. The page stays where it is when the window is
    // focused again or the mouse gives the focus: a click could land on another control.
    Window.onActiveFocusItemChanged: {
        const item = Window.activeFocusItem
        if (!item || item === focused)
            return
        focused = item
        let ancestor = item
        while (ancestor && ancestor !== column)
            ancestor = ancestor.parent
        if (!ancestor || item.focusReason === Qt.MouseFocusReason)
            return
        const top = column.y + item.mapToItem(column, 0, 0).y - 40
        contentY = Math.max(0, Math.min(top, Math.max(contentY, top + item.height + 80 - height)))
    }

    Behavior on opacity {
        NumberAnimation { duration: Theme.animationDuration; easing.type: Easing.InOutQuad }
    }

    WheelHandler {
        target: null
        acceptedDevices: PointerDevice.Mouse | PointerDevice.TouchPad

        onWheel: function(event) {
            const rawDelta = event.pixelDelta.y !== 0 ? event.pixelDelta.y : event.angleDelta.y / 120 * 64
            const maxY = Math.max(0, page.contentHeight - page.height)
            page.contentY = Math.max(0, Math.min(maxY, page.contentY - rawDelta))
            event.accepted = true
        }
    }

    Text {
        id: heading

        x: 60
        y: 50
        text: page.title
        textFormat: Text.PlainText
        color: Theme.textColor
        font.family: Theme.titleFontFamily
        font.pixelSize: 30
    }

    Column {
        id: column

        x: 30
        y: heading.y + heading.height + 40
        width: page.width - 70
        spacing: 34
    }
}
