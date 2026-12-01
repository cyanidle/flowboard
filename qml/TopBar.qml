import QtQuick
import QtQuick.Controls
import Flowboard 1.0

Rectangle {
    id: root

    property string syncStatus: ""
    property bool syncBusy: false

    signal addCardRequested()
    signal addZoneRequested()
    signal syncRequested()
    signal settingsRequested()

    color: Theme.surface
    height: 56
    implicitHeight: 56

    Rectangle {
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        height: 1
        color: Theme.panelBorder
    }

    Rectangle {
        id: plusButton
        anchors.left: parent.left
        anchors.leftMargin: 16
        anchors.verticalCenter: parent.verticalCenter
        width: 36
        height: 36
        radius: 10
        color: plusArea.containsMouse ? Theme.accent : Theme.panel
        border.width: 1
        border.color: plusArea.containsMouse ? Theme.accent : Theme.panelBorder

        Text {
            anchors.centerIn: parent
            text: "+"
            color: plusArea.containsMouse ? "#ffffff" : Theme.text
            font.pixelSize: 22
            font.bold: true
        }

        MouseArea {
            id: plusArea
            anchors.fill: parent
            hoverEnabled: true
            cursorShape: Qt.PointingHandCursor
            onClicked: root.addCardRequested()
        }

        ToolTip.visible: plusArea.containsMouse
        ToolTip.text: "Новая карточка (Ctrl+N)"
    }

    FlatButton {
        id: addZoneButton
        anchors.left: plusButton.right
        anchors.leftMargin: 10
        anchors.verticalCenter: parent.verticalCenter
        text: "+ зона"
        onClicked: root.addZoneRequested()
    }

    Text {
        anchors.left: addZoneButton.right
        anchors.leftMargin: 18
        anchors.verticalCenter: parent.verticalCenter
        text: "flowboard"
        color: Theme.textFaint
        font.pixelSize: 13
        font.letterSpacing: 1.2
    }

    Row {
        anchors.right: parent.right
        anchors.rightMargin: 16
        anchors.verticalCenter: parent.verticalCenter
        spacing: 10

        Rectangle {
            anchors.verticalCenter: parent.verticalCenter
            width: 8
            height: 8
            radius: 4
            color: root.syncBusy ? Theme.accent
                 : root.syncStatus.indexOf("ошибка") === 0 ? Theme.danger
                 : root.syncStatus.indexOf("синхронизировано") === 0 ? Theme.ok
                 : Theme.textFaint
        }

        Text {
            anchors.verticalCenter: parent.verticalCenter
            text: root.syncBusy ? "синхронизация…" : root.syncStatus
            color: Theme.textDim
            font.pixelSize: 12
            width: Math.min(implicitWidth, 260)
            elide: Text.ElideRight
        }

        FlatButton {
            anchors.verticalCenter: parent.verticalCenter
            text: "Синхр."
            enabled: !root.syncBusy
            onClicked: root.syncRequested()
        }

        FlatButton {
            anchors.verticalCenter: parent.verticalCenter
            text: "⚙"
            onClicked: root.settingsRequested()
        }
    }
}
