import QtQuick
import Flowboard 1.0

Item {
    id: root

    property string activeZoneId: ""
    property string hoverZoneId: ""
    property alias stage: stageItem
    property real contentRight: 0
    property real contentBottom: 0

    signal activeZoneChosen(string zoneId)
    signal cardActivated(string cardId)
    signal zoneEditRequested(string zoneId)

    function refreshBounds() {
        let right = 0
        let bottom = 0
        for (let i = 0; i < board.zones.count; ++i) {
            const zone = board.zones.get(i)
            right = Math.max(right, zone.zoneX + zone.zoneW)
            bottom = Math.max(bottom, zone.zoneY + zone.zoneH)
        }
        contentRight = right
        contentBottom = bottom
    }

    function zoneAt(boardX, boardY) {
        for (let i = zonesRepeater.count - 1; i >= 0; --i) {
            const zone = zonesRepeater.itemAt(i)
            if (zone && zone.containsBoardPoint(boardX, boardY))
                return zone
        }
        return null
    }

    function ensureVisible(zoneId) {
        for (let i = 0; i < zonesRepeater.count; ++i) {
            const zone = zonesRepeater.itemAt(i)
            if (!zone || zone.zoneId !== zoneId)
                continue
            const margin = 24
            if (zone.x + zone.width > view.contentX + view.width)
                view.contentX = zone.x + zone.width - view.width + margin
            if (zone.x < view.contentX)
                view.contentX = Math.max(0, zone.x - margin)
            if (zone.y + zone.height > view.contentY + view.height)
                view.contentY = zone.y + zone.height - view.height + margin
            if (zone.y < view.contentY)
                view.contentY = Math.max(0, zone.y - margin)
            return
        }
    }

    function beginCardDrag(cardId, boardX, boardY, itemW, itemH) {
        const data = board.cardData(cardId)
        ghost.width = Math.max(180, itemW)
        ghost.height = Math.max(44, itemH)
        ghostTitle.text = data.title && data.title.length > 0 ? data.title : "без названия"
        ghost.visible = true
        ghost.moveTo(boardX, boardY)
        hoverZoneId = ""
    }

    function moveCardGhost(boardX, boardY) {
        if (!ghost.visible)
            return
        ghost.moveTo(boardX, boardY)
        const zone = zoneAt(boardX, boardY)
        hoverZoneId = zone ? zone.zoneId : ""
    }

    function endCardDrag(cardId, boardX, boardY) {
        ghost.visible = false
        hoverZoneId = ""
        const zone = zoneAt(boardX, boardY)
        if (!zone)
            return
        const targetZoneId = zone.zoneId
        const index = zone.dropIndexAt(boardY)
        Qt.callLater(function() {
            board.moveCard(cardId, targetZoneId, index)
        })
    }

    Component.onCompleted: refreshBounds()

    Flickable {
        id: view
        anchors.fill: parent
        clip: true
        interactive: false
        boundsBehavior: Flickable.StopAtBounds
        contentWidth: Math.max(width, root.contentRight + 240)
        contentHeight: Math.max(height, root.contentBottom + 240)

        Item {
            id: stageItem
            width: view.contentWidth
            height: view.contentHeight

            MouseArea {
                id: panArea
                anchors.fill: parent
                acceptedButtons: Qt.LeftButton | Qt.MiddleButton

                property real lastX: 0
                property real lastY: 0
                property bool panning: false

                onPressed: (mouse) => {
                    const point = mapToItem(null, mouse.x, mouse.y)
                    lastX = point.x
                    lastY = point.y
                    panning = true
                }

                onPositionChanged: (mouse) => {
                    if (!panning)
                        return
                    const point = mapToItem(null, mouse.x, mouse.y)
                    view.contentX -= point.x - lastX
                    view.contentY -= point.y - lastY
                    lastX = point.x
                    lastY = point.y
                }

                onReleased: panning = false
                onCanceled: panning = false
            }

            Repeater {
                id: zonesRepeater
                model: board.zones

                delegate: ZoneView {
                    stage: stageItem
                    zoneId: model.zoneId
                    zoneTitle: model.title
                    zoneX: model.zoneX
                    zoneY: model.zoneY
                    zoneW: model.zoneW
                    zoneH: model.zoneH
                    accent: model.color
                    zOrder: model.sort
                    cardCount: model.cardCount
                    cardModel: board.cards
                    active: root.activeZoneId === model.zoneId
                    dropTarget: root.hoverZoneId === model.zoneId

                    onActivated: (zoneId) => root.activeZoneChosen(zoneId)
                    onEditRequested: (zoneId) => root.zoneEditRequested(zoneId)
                    onCardActivated: (cardId) => root.cardActivated(cardId)
                    onCardDragStarted: (cardId, boardX, boardY, itemW, itemH) => root.beginCardDrag(cardId, boardX, boardY, itemW, itemH)
                    onCardDragMoved: (boardX, boardY) => root.moveCardGhost(boardX, boardY)
                    onCardDragFinished: (cardId, boardX, boardY) => root.endCardDrag(cardId, boardX, boardY)
                }
            }

            Rectangle {
                id: ghost
                visible: false
                z: 100000
                radius: 10
                color: Theme.cardHover
                border.width: 1
                border.color: Theme.accent
                opacity: 0.92
                rotation: -2

                function moveTo(boardX, boardY) {
                    x = boardX - width / 2
                    y = boardY - height / 2
                }

                Text {
                    id: ghostTitle
                    anchors.fill: parent
                    anchors.margins: 10
                    verticalAlignment: Text.AlignVCenter
                    color: Theme.text
                    font.pixelSize: 14
                    wrapMode: Text.Wrap
                    maximumLineCount: 2
                    elide: Text.ElideRight
                }
            }
        }
    }
}
