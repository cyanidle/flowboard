import QtQuick
import QtQuick.Controls
import Flowboard 1.0

Item {
    id: root

    property string activeZoneId: ""
    property string topZoneId: ""
    property string hoverZoneId: ""
    property real uiScale: 1
    property alias stage: stageItem
    property real contentRight: 0
    property real contentBottom: 0

    signal activeZoneChosen(string zoneId)
    signal cardActivated(string cardId)
    signal cardAddRequested(string zoneId)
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
        let best = null
        for (let i = 0; i < zonesRepeater.count; ++i) {
            const zone = zonesRepeater.itemAt(i)
            if (!zone || !zone.containsBoardPoint(boardX, boardY))
                continue
            if (!best || zone.z >= best.z)
                best = zone
        }
        return best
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

    function cancelCardDrag() {
        ghost.visible = false
        hoverZoneId = ""
    }

    Component.onCompleted: {
        refreshBounds()
        if (board.zones.count > 0)
            topZoneId = board.zones.get(board.zones.count - 1).zoneId
    }

    onActiveZoneIdChanged: {
        if (activeZoneId)
            topZoneId = activeZoneId
    }

    Flickable {
        id: view
        anchors.fill: parent
        clip: true
        interactive: true
        boundsBehavior: Flickable.StopAtBounds
        contentWidth: Math.max(width, root.contentRight + board.gridStep * 2)
        contentHeight: Math.max(height, root.contentBottom + board.gridStep * 2)

        ScrollBar.vertical: ScrollBar {
            policy: ScrollBar.AsNeeded
            width: 10
        }

        ScrollBar.horizontal: ScrollBar {
            policy: ScrollBar.AsNeeded
            height: 10
        }

        Item {
            id: stageItem
            width: view.contentWidth
            height: view.contentHeight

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
                    uiScale: root.uiScale
                    topZoneId: root.topZoneId
                    active: root.activeZoneId === model.zoneId
                    dropTarget: root.hoverZoneId === model.zoneId

                    onActivated: (zoneId) => {
                        root.topZoneId = zoneId
                        root.activeZoneChosen(zoneId)
                    }
                    onEditRequested: (zoneId) => {
                        root.topZoneId = zoneId
                        root.zoneEditRequested(zoneId)
                    }
                    onCardActivated: (cardId) => {
                        root.topZoneId = model.zoneId
                        root.cardActivated(cardId)
                    }
                    onCardAddRequested: (zoneId) => {
                        root.topZoneId = zoneId
                        root.cardAddRequested(zoneId)
                    }
                    onCardDragStarted: (cardId, boardX, boardY, itemW, itemH) => {
                        root.topZoneId = model.zoneId
                        root.beginCardDrag(cardId, boardX, boardY, itemW, itemH)
                    }
                    onCardDragMoved: (boardX, boardY) => root.moveCardGhost(boardX, boardY)
                    onCardDragFinished: (cardId, boardX, boardY) => root.endCardDrag(cardId, boardX, boardY)
                    onCardDragCanceled: root.cancelCardDrag()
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
                    anchors.margins: 10 * root.uiScale
                    verticalAlignment: Text.AlignVCenter
                    color: Theme.text
                    font.pixelSize: Math.round(14 * root.uiScale)
                    wrapMode: Text.Wrap
                    maximumLineCount: 2
                    elide: Text.ElideRight
                }
            }
        }
    }
}
