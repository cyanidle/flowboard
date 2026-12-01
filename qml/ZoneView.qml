import QtQuick
import Flowboard 1.0

Item {
    id: root

    property string zoneId: ""
    property string zoneTitle: ""
    property real zoneX: 32
    property real zoneY: 32
    property real zoneW: 300
    property real zoneH: 460
    property string accent: "#4c8dff"
    readonly property color accentColor: accent
    property int zOrder: 0
    property int cardCount: 0
    property var cardModel: null
    property Item stage: null
    property bool active: false
    property bool dropTarget: false

    property real dragDX: 0
    property real dragDY: 0
    property real dragDW: 0
    property real dragDH: 0
    property bool dragging: false
    property bool resizing: false

    signal cardActivated(string cardId)
    signal cardDragStarted(string cardId, real boardX, real boardY, real itemW, real itemH)
    signal cardDragMoved(real boardX, real boardY)
    signal cardDragFinished(string cardId, real boardX, real boardY)
    signal editRequested(string zoneId)
    signal activated(string zoneId)

    x: Math.max(0, zoneX + dragDX)
    y: Math.max(0, zoneY + dragDY)
    width: Math.max(240, zoneW + dragDW)
    height: Math.max(180, zoneH + dragDH)
    z: zOrder + (dragging ? 2000 : 0)

    function containsBoardPoint(boardX, boardY) {
        return boardX >= x && boardX <= x + width && boardY >= y && boardY <= y + height
    }

    function dropIndexAt(boardY) {
        const localY = boardY - y - cardsFlick.y + cardsFlick.contentY
        const items = cardsColumn.children
        for (let i = 0; i < items.length; ++i) {
            const child = items[i]
            if (child.height === undefined)
                continue
            if (localY < child.y + child.height / 2)
                return i
        }
        return items.length
    }

    function commitGeometry() {
        if (!dragging && !resizing)
            return
        dragging = false
        resizing = false
        const geometry = { id: zoneId, x: root.x, y: root.y, w: root.width, h: root.height }
        Qt.callLater(function() {
            board.setZoneGeometry(geometry.id, geometry.x, geometry.y, geometry.w, geometry.h)
        })
    }

    Rectangle {
        id: frame
        anchors.fill: parent
        radius: 14
        color: Theme.panel
        border.width: dropTarget || active ? 2 : 1
        border.color: dropTarget ? Theme.accent : active ? Qt.rgba(accentColor.r, accentColor.g, accentColor.b, 0.75) : Theme.panelBorder
    }

    Item {
        id: header
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        height: 46

        Rectangle {
            id: accentDot
            anchors.left: parent.left
            anchors.leftMargin: 14
            anchors.verticalCenter: parent.verticalCenter
            width: 8
            height: 8
            radius: 4
            color: root.accent
        }

        Text {
            anchors.left: accentDot.right
            anchors.leftMargin: 10
            anchors.right: countLabel.left
            anchors.rightMargin: 8
            anchors.verticalCenter: parent.verticalCenter
            text: root.zoneTitle
            color: Theme.text
            font.pixelSize: 14
            font.bold: true
            elide: Text.ElideRight
        }

        Text {
            id: countLabel
            anchors.right: parent.right
            anchors.rightMargin: 14
            anchors.verticalCenter: parent.verticalCenter
            text: root.cardCount
            color: Theme.textFaint
            font.pixelSize: 12
        }

        MouseArea {
            id: headerArea
            anchors.fill: parent
            cursorShape: Qt.OpenHandCursor

            property real lastX: 0
            property real lastY: 0

            onPressed: (mouse) => {
                root.activated(root.zoneId)
                const point = mapToItem(root.stage, mouse.x, mouse.y)
                lastX = point.x
                lastY = point.y
            }

            onPositionChanged: (mouse) => {
                if (!pressed)
                    return
                const point = mapToItem(root.stage, mouse.x, mouse.y)
                if (!root.dragging && Math.abs(point.x - lastX) + Math.abs(point.y - lastY) < 4)
                    return
                root.dragging = true
                root.dragDX += point.x - lastX
                root.dragDY += point.y - lastY
                lastX = point.x
                lastY = point.y
            }

            onReleased: root.commitGeometry()
            onCanceled: root.dragging = false
            onDoubleClicked: (mouse) => root.editRequested(root.zoneId)
        }
    }

    Flickable {
        id: cardsFlick
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: header.bottom
        anchors.bottom: parent.bottom
        anchors.margins: 10
        clip: true
        interactive: true
        boundsBehavior: Flickable.StopAtBounds
        contentWidth: width
        contentHeight: cardsColumn.height

        Column {
            id: cardsColumn
            width: parent.width
            spacing: 8

            Repeater {
                id: cardsRepeater
                model: cardsProxy

                delegate: CardView {
                    width: cardsColumn.width
                    stage: root.stage
                    cardId: model.cardId
                    title: model.title
                    notes: model.notes

                    onActivated: (cardId) => root.cardActivated(cardId)
                    onDragStarted: (cardId, boardX, boardY, itemW, itemH) => root.cardDragStarted(cardId, boardX, boardY, itemW, itemH)
                    onDragMoved: (boardX, boardY) => root.cardDragMoved(boardX, boardY)
                    onDragFinished: (cardId, boardX, boardY) => root.cardDragFinished(cardId, boardX, boardY)
                }
            }
        }

        Text {
            anchors.top: parent.top
            anchors.topMargin: 10
            anchors.horizontalCenter: parent.horizontalCenter
            visible: cardsRepeater.count === 0
            text: "пусто"
            color: Theme.textFaint
            font.pixelSize: 12
        }
    }

    Rectangle {
        id: resizeHandle
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        anchors.margins: 3
        width: 18
        height: 18
        radius: 6
        color: resizeArea.containsMouse ? Qt.rgba(accentColor.r, accentColor.g, accentColor.b, 0.5) : "transparent"

        MouseArea {
            id: resizeArea
            anchors.fill: parent
            hoverEnabled: true
            cursorShape: Qt.SizeFDiagCursor

            property real lastX: 0
            property real lastY: 0

            onPressed: (mouse) => {
                root.activated(root.zoneId)
                const point = mapToItem(root.stage, mouse.x, mouse.y)
                lastX = point.x
                lastY = point.y
            }

            onPositionChanged: (mouse) => {
                if (!pressed)
                    return
                const point = mapToItem(root.stage, mouse.x, mouse.y)
                root.resizing = true
                root.dragDW += point.x - lastX
                root.dragDH += point.y - lastY
                lastX = point.x
                lastY = point.y
            }

            onReleased: root.commitGeometry()
            onCanceled: root.resizing = false
        }
    }

    CardFilterModel {
        id: cardsProxy
        cardModel: root.cardModel
        zoneId: root.zoneId
    }
}
