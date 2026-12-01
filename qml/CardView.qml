import QtQuick
import Flowboard 1.0

Rectangle {
    id: root

    property string cardId: ""
    property string title: ""
    property string notes: ""
    property Item stage: null
    property bool dragging: false
    property real uiScale: 1

    signal activated(string cardId)
    signal dragStarted(string cardId, real boardX, real boardY, real itemW, real itemH)
    signal dragMoved(real boardX, real boardY)
    signal dragFinished(string cardId, real boardX, real boardY)
    signal dragCanceled()

    implicitHeight: content.implicitHeight + 22 * uiScale
    height: implicitHeight
    radius: 10 * uiScale
    color: area.containsMouse ? Theme.cardHover : Theme.card
    border.width: 1
    border.color: area.containsMouse ? "#39424f" : "#2b323d"
    opacity: dragging ? 0.35 : 1.0

    Column {
        id: content
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.verticalCenter: parent.verticalCenter
        anchors.leftMargin: 12 * root.uiScale
        anchors.rightMargin: 12 * root.uiScale
        spacing: 3 * root.uiScale

        Text {
            width: parent.width
            text: root.title.length > 0 ? root.title : "без названия"
            color: root.title.length > 0 ? Theme.text : Theme.textFaint
            font.pixelSize: Math.round(14 * root.uiScale)
            wrapMode: Text.Wrap
            maximumLineCount: 4
            elide: Text.ElideRight
        }

        Text {
            width: parent.width
            visible: root.notes.length > 0
            text: root.notes.replace(/\n/g, " ")
            color: Theme.textFaint
            font.pixelSize: Math.round(11 * root.uiScale)
            elide: Text.ElideRight
            maximumLineCount: 1
        }
    }

    MouseArea {
        id: area
        anchors.fill: parent
        hoverEnabled: true
        acceptedButtons: Qt.LeftButton | Qt.RightButton
        cursorShape: root.dragging ? Qt.ClosedHandCursor : Qt.PointingHandCursor

        property real pressX: 0
        property real pressY: 0
        property bool moved: false

        onPressed: (mouse) => {
            if (mouse.button !== Qt.LeftButton)
                return
            pressX = mouse.x
            pressY = mouse.y
            moved = false
        }

        onPositionChanged: (mouse) => {
            if (!pressed || !(mouse.buttons & Qt.LeftButton))
                return
            if (!moved && Math.abs(mouse.x - pressX) + Math.abs(mouse.y - pressY) < 8)
                return
            if (!moved) {
                moved = true
                root.dragging = true
                const startPoint = mapToItem(root.stage, mouse.x, mouse.y)
                root.dragStarted(root.cardId, startPoint.x, startPoint.y, root.width, root.height)
            }
            const point = mapToItem(root.stage, mouse.x, mouse.y)
            root.dragMoved(point.x, point.y)
        }

        onReleased: (mouse) => {
            if (mouse.button !== Qt.LeftButton)
                return
            if (!root.dragging) {
                root.activated(root.cardId)
                return
            }
            const point = mapToItem(root.stage, mouse.x, mouse.y)
            root.dragging = false
            root.dragFinished(root.cardId, point.x, point.y)
        }

        onCanceled: {
            if (root.dragging) {
                root.dragging = false
                root.dragCanceled()
            }
        }
    }
}
