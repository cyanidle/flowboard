import QtQuick
import QtQuick.Controls
import Flowboard 1.0

Item {
    id: root

    property string activeZoneId: ""
    property string topZoneId: ""
    property string hoverZoneId: ""
    property alias stage: stageItem
    property real contentRight: 0
    property real contentBottom: 0
    property real dragRight: 0
    property real dragBottom: 0

    readonly property bool swipeEnabled: Qt.platform.os === "android" || Qt.platform.os === "ios"

    signal activeZoneChosen(string zoneId)
    signal cardActivated(string cardId)
    signal cardAddRequested(string zoneId)
    signal zoneEditRequested(string zoneId)
    signal zoneAddRequested(real boardX, real boardY)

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
        dragRight = right
        dragBottom = bottom
    }

    function openFieldMenu(stageX, stageY) {
        if (zoneAt(stageX, stageY))
            return
        const point = root.mapFromItem(stageItem, stageX, stageY)
        boardMenu.boardX = stageX
        boardMenu.boardY = stageY
        boardMenu.x = point.x
        boardMenu.y = point.y
        boardMenu.open()
        if (boardMenu.x + boardMenu.width > root.width)
            boardMenu.x = Math.max(0, root.width - boardMenu.width - 8)
        if (boardMenu.y + boardMenu.height > root.height)
            boardMenu.y = Math.max(0, root.height - boardMenu.height - 8)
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
        interactive: root.swipeEnabled
        boundsBehavior: Flickable.StopAtBounds
        contentWidth: Math.max(width, Math.max(root.contentRight, root.dragRight) + board.gridStep * 2)
        contentHeight: Math.max(height, Math.max(root.contentBottom, root.dragBottom) + board.gridStep * 2)

        ScrollBar.vertical: ScrollBar {
            id: vbar
            policy: view.contentHeight > view.height ? ScrollBar.AlwaysOn : ScrollBar.AlwaysOff
            width: 10
            padding: 2
            contentItem: Rectangle {
                implicitWidth: 6
                implicitHeight: 6
                radius: 3
                color: vbar.pressed ? Theme.accent : "#4a525f"
            }
            background: Rectangle { color: "transparent" }
        }

        ScrollBar.horizontal: ScrollBar {
            id: hbar
            policy: view.contentWidth > view.width ? ScrollBar.AlwaysOn : ScrollBar.AlwaysOff
            height: 10
            padding: 2
            contentItem: Rectangle {
                implicitWidth: 6
                implicitHeight: 6
                radius: 3
                color: hbar.pressed ? Theme.accent : "#4a525f"
            }
            background: Rectangle { color: "transparent" }
        }

        WheelHandler {
            blocking: true

            onWheel: (event) => {
                const angle = event.angleDelta
                const shift = (event.modifiers & Qt.ShiftModifier) !== 0
                const horizontal = shift || (Math.abs(angle.x) > Math.abs(angle.y))
                const delta = horizontal ? (angle.y !== 0 ? angle.y : angle.x) : angle.y
                const step = 60

                if (horizontal && view.contentWidth > view.width) {
                    view.contentX = Math.max(0, Math.min(view.contentWidth - view.width,
                                                          view.contentX - delta / 120 * step))
                } else if (!horizontal && view.contentHeight > view.height) {
                    view.contentY = Math.max(0, Math.min(view.contentHeight - view.height,
                                                         view.contentY - delta / 120 * step))
                } else if (view.contentWidth > view.width) {
                    view.contentX = Math.max(0, Math.min(view.contentWidth - view.width,
                                                          view.contentX - delta / 120 * step))
                }
                event.accepted = true
            }
        }

        Item {
            id: stageItem
            width: view.contentWidth
            height: view.contentHeight

            TapHandler {
                acceptedButtons: Qt.RightButton
                onTapped: (eventPoint, button) => root.openFieldMenu(eventPoint.position.x, eventPoint.position.y)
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
                    onZoneBoundsChanged: (right, bottom) => {
                        root.dragRight = Math.max(root.dragRight, right)
                        root.dragBottom = Math.max(root.dragBottom, bottom)
                    }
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

    Popup {
        id: boardMenu
        parent: root
        padding: 8
        closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside

        property real boardX: 0
        property real boardY: 0

        background: Rectangle {
            color: Theme.panel
            radius: 10
            border.width: 1
            border.color: Theme.panelBorder
        }

        contentItem: FlatButton {
            text: "Новая зона"
            onClicked: {
                boardMenu.close()
                root.zoneAddRequested(boardMenu.boardX, boardMenu.boardY)
            }
        }
    }
}
