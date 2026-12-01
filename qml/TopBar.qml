import QtQuick
import QtQuick.Controls
import Flowboard 1.0

Rectangle {
    id: root

    property string syncStatus: ""
    property bool syncBusy: false
    property bool syncEnabled: false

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

    Text {
        anchors.left: parent.left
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
            visible: root.syncEnabled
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
            visible: root.syncEnabled
            text: root.syncBusy ? "синхронизация…" : root.syncStatus
            color: Theme.textDim
            font.pixelSize: 12
            width: Math.min(implicitWidth, 260)
            elide: Text.ElideRight
        }

        FlatButton {
            anchors.verticalCenter: parent.verticalCenter
            text: "⚙"
            onClicked: root.settingsRequested()
        }
    }
}
