import QtQuick
import QtQuick.Controls
import Flowboard 1.0

ApplicationWindow {
    id: window

    width: 1280
    height: 820
    visible: true
    title: "flowboard"
    color: Theme.bg

    readonly property real uiScale: appSettings.scale

    property string activeZoneId: ""

    function createCardInZone(zoneId) {
        if (!zoneId)
            zoneId = board.defaultZoneId()
        if (!zoneId) {
            zoneId = board.addZone("Входящие")
            if (!zoneId)
                return
        }
        const cardId = board.addCard(zoneId, "")
        if (!cardId)
            return
        activeZoneId = zoneId
        boardView.ensureVisible(zoneId)
        cardDialog.openForCard(cardId, true)
    }

    function createCard() {
        createCardInZone(activeZoneId)
    }

    function createZoneAt(x, y) {
        const zoneId = board.addZoneAt("Новая зона", x, y)
        if (!zoneId)
            return
        activeZoneId = zoneId
        boardView.refreshBounds()
        boardView.ensureVisible(zoneId)
        zoneDialog.openForZone(zoneId, true)
    }

    Component.onCompleted: {
        if (!activeZoneId)
            activeZoneId = board.defaultZoneId()
    }

    Shortcut {
        sequence: "Ctrl+N"
        onActivated: window.createCard()
    }

    Item {
        id: scaledRoot
        width: window.width / window.uiScale
        height: window.height / window.uiScale
        scale: window.uiScale
        transformOrigin: Item.TopLeft

        Column {
            anchors.fill: parent

            TopBar {
                id: topBar
                width: parent.width
                syncStatus: sync.status
                syncBusy: sync.busy
                syncEnabled: sync.enabled

                onSettingsRequested: settingsDialog.open()
            }

            BoardView {
                id: boardView
                width: parent.width
                height: parent.height - topBar.height
                activeZoneId: window.activeZoneId

                onActiveZoneChosen: (zoneId) => window.activeZoneId = zoneId
                onCardActivated: (cardId) => cardDialog.openForCard(cardId, false)
                onCardAddRequested: (zoneId) => window.createCardInZone(zoneId)
                onZoneEditRequested: (zoneId) => zoneDialog.openForZone(zoneId, false)
                onZoneAddRequested: (x, y) => window.createZoneAt(x, y)
            }
        }

        CardDialog {
            id: cardDialog
        }

        ZoneDialog {
            id: zoneDialog
        }

        SettingsDialog {
            id: settingsDialog
            scaleValue: window.uiScale

            onScaleRequested: (value) => appSettings.scale = value
        }

        Rectangle {
            id: toast

            function show(message) {
                toastText.text = message
                toast.visible = true
                hideTimer.restart()
            }

            anchors.horizontalCenter: parent.horizontalCenter
            anchors.bottom: parent.bottom
            anchors.bottomMargin: 24
            width: Math.min(toastText.implicitWidth + 40, scaledRoot.width - 80)
            height: 44
            radius: 10
            color: "#3b2028"
            border.width: 1
            border.color: Theme.danger
            visible: false
            z: 10000

            Text {
                id: toastText
                anchors.centerIn: parent
                width: parent.width - 32
                horizontalAlignment: Text.AlignHCenter
                color: Theme.danger
                font.pixelSize: 13
                elide: Text.ElideRight
            }

            Timer {
                id: hideTimer
                interval: 4000
                onTriggered: toast.visible = false
            }
        }
    }

    Connections {
        target: board

        function onChanged() {
            boardView.refreshBounds()
        }

        function onErrorOccurred(message) {
            toast.show(message)
        }
    }
}
