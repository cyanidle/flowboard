import QtQuick
import QtQuick.Controls
import Flowboard 1.0

Item {
    id: root

    readonly property int grid: board.gridStep

    property string zoneId: ""
    property string zoneTitle: ""
    property real zoneX: 20
    property real zoneY: 20
    property real zoneW: 280
    property real zoneH: 460
    property string accent: "#4c8dff"
    readonly property color accentColor: accent
    property int zOrder: 0
    property int cardCount: 0
    property var cardModel: null
    property Item stage: null
    property real uiScale: 1
    property string topZoneId: ""
    property bool active: false
    property bool dropTarget: false

    property real dragDX: 0
    property real dragDY: 0
    property real dragDW: 0
    property real dragDH: 0
    property bool dragging: false
    property bool resizing: false
    property real dragAnchorX: 0
    property real dragAnchorY: 0

    signal cardActivated(string cardId)
    signal cardAddRequested(string zoneId)
    signal cardDragStarted(string cardId, real boardX, real boardY, real itemW, real itemH)
    signal cardDragMoved(real boardX, real boardY)
    signal cardDragFinished(string cardId, real boardX, real boardY)
    signal cardDragCanceled()
    signal editRequested(string zoneId)
    signal activated(string zoneId)
    signal zoneBoundsChanged(real right, real bottom)

    x: Math.max(0, Math.round((zoneX + dragDX) / grid) * grid)
    y: Math.max(0, Math.round((zoneY + dragDY) / grid) * grid)
    width: Math.max(grid, Math.round((zoneW + dragDW) / grid) * grid)
    height: Math.max(grid, Math.round((zoneH + dragDH) / grid) * grid)
    z: (zoneId === topZoneId ? 1e6 : 0) + zOrder + (dragging ? 2e6 : 0)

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

    function beginDrag(area, mouse) {
        root.activated(root.zoneId)
        const point = area.mapToItem(root.stage, mouse.x, mouse.y)
        dragAnchorX = point.x
        dragAnchorY = point.y
    }

    function continueDrag(area, mouse) {
        if (!area.pressed)
            return
        const point = area.mapToItem(root.stage, mouse.x, mouse.y)
        if (!dragging && Math.abs(point.x - dragAnchorX) + Math.abs(point.y - dragAnchorY) < 4)
            return
        dragging = true
        dragDX += point.x - dragAnchorX
        dragDY += point.y - dragAnchorY
        dragAnchorX = point.x
        dragAnchorY = point.y
        zoneBoundsChanged(root.x + root.width, root.y + root.height)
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

    TapHandler {
        acceptedButtons: Qt.RightButton
        onTapped: (eventPoint, button) => root.editRequested(root.zoneId)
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
        height: Math.min(46, root.height)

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
            anchors.right: addCardButton.left
            anchors.rightMargin: 6
            anchors.verticalCenter: parent.verticalCenter
            text: root.cardCount
            color: Theme.textFaint
            font.pixelSize: 12
        }

        MouseArea {
            id: headerArea
            anchors.fill: parent
            cursorShape: root.dragging ? Qt.ClosedHandCursor : Qt.OpenHandCursor

            onPressed: (mouse) => root.beginDrag(headerArea, mouse)
            onPositionChanged: (mouse) => root.continueDrag(headerArea, mouse)
            onReleased: root.commitGeometry()
            onCanceled: root.dragging = false
            onDoubleClicked: (mouse) => root.editRequested(root.zoneId)
        }

        Rectangle {
            id: addCardButton
            anchors.right: parent.right
            anchors.rightMargin: 8
            anchors.verticalCenter: parent.verticalCenter
            width: 24
            height: 24
            radius: 6
            color: addCardArea.containsMouse ? Theme.cardHover : "transparent"

            Text {
                anchors.centerIn: parent
                text: "+"
                color: addCardArea.containsMouse ? Theme.text : Theme.textDim
                font.pixelSize: 17
                font.bold: true
            }

            MouseArea {
                id: addCardArea
                anchors.fill: parent
                hoverEnabled: true
                cursorShape: Qt.PointingHandCursor
                onClicked: root.cardAddRequested(root.zoneId)
            }

            ToolTip.visible: addCardArea.containsMouse
            ToolTip.text: "Новая карточка в зоне"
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
        contentHeight: Math.max(height, cardsColumn.height)

        MouseArea {
            id: bodyArea
            anchors.fill: parent
            cursorShape: root.dragging ? Qt.ClosedHandCursor : Qt.OpenHandCursor

            onPressed: (mouse) => root.beginDrag(bodyArea, mouse)
            onPositionChanged: (mouse) => root.continueDrag(bodyArea, mouse)
            onReleased: root.commitGeometry()
            onCanceled: root.dragging = false
            onDoubleClicked: (mouse) => root.cardAddRequested(root.zoneId)
        }

        Column {
            id: cardsColumn
            width: parent.width
            spacing: 8 * root.uiScale

            Repeater {
                id: cardsRepeater
                model: cardsProxy

                delegate: CardView {
                    width: cardsColumn.width
                    stage: root.stage
                    uiScale: root.uiScale
                    cardId: model.cardId
                    title: model.title
                    notes: model.notes

                    onActivated: (cardId) => root.cardActivated(cardId)
                    onDragStarted: (cardId, boardX, boardY, itemW, itemH) => root.cardDragStarted(cardId, boardX, boardY, itemW, itemH)
                    onDragMoved: (boardX, boardY) => root.cardDragMoved(boardX, boardY)
                    onDragFinished: (cardId, boardX, boardY) => root.cardDragFinished(cardId, boardX, boardY)
                    onDragCanceled: root.cardDragCanceled()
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
                root.zoneBoundsChanged(root.x + root.width, root.y + root.height)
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
