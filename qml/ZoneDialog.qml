import QtQuick
import QtQuick.Controls
import Flowboard 1.0

Dialog {
    id: root

    property string zoneId: ""
    property bool isNew: false
    property bool confirmingDelete: false
    property string selectedColor: "#4c8dff"

    readonly property real uiScale: appSettings.scale > 0 ? appSettings.scale : 1

    modal: true
    anchors.centerIn: parent
    width: Math.min(460 * uiScale, (parent ? parent.width : 800) - 80)
    height: (body.implicitHeight + 40) * uiScale
    padding: 0
    closePolicy: Popup.CloseOnEscape

    background: Rectangle {
        color: Theme.panel
        radius: 14 * root.uiScale
        border.width: 1
        border.color: Theme.panelBorder
    }

    function openForZone(id, created) {
        zoneId = id
        isNew = created
        confirmingDelete = false
        const data = board.zoneData(id)
        titleField.text = data.title || ""
        selectedColor = data.color || Theme.zonePalette[0]
        open()
        titleField.forceActiveFocus()
        titleField.selectAll()
    }

    function save() {
        if (!zoneId) {
            close()
            return
        }
        board.updateZone(zoneId, titleField.text.trim(), selectedColor)
        close()
    }

    onClosed: {
        zoneId = ""
        isNew = false
        confirmingDelete = false
    }

    Item {
        width: parent.width / root.uiScale
        height: parent.height / root.uiScale
        scale: root.uiScale
        transformOrigin: Item.TopLeft

        Column {
            id: body
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.margins: 20
        spacing: 12

        Text {
            height: 20
            text: root.isNew ? "Новая зона" : "Зона"
            color: Theme.text
            font.pixelSize: 15
            font.bold: true
        }

        TextField {
            id: titleField
            width: parent.width
            height: 40
            implicitHeight: 40
            leftPadding: 12
            rightPadding: 12
            topPadding: 0
            bottomPadding: 0
            verticalAlignment: TextInput.AlignVCenter
            placeholderText: "название зоны"
            color: Theme.text
            placeholderTextColor: Theme.textFaint
            font.pixelSize: 15
            selectByMouse: true
            background: Rectangle {
                color: Theme.surface
                radius: 8
                border.width: 1
                border.color: titleField.activeFocus ? Theme.accent : Theme.panelBorder
            }
            onAccepted: root.save()
        }

        Row {
            width: parent.width
            height: 30
            spacing: 8

            Repeater {
                model: Theme.zonePalette

                delegate: Rectangle {
                    width: 26
                    height: 26
                    radius: 13
                    color: modelData
                    border.width: root.selectedColor === modelData ? 3 : 0
                    border.color: "#ffffff"

                    MouseArea {
                        anchors.fill: parent
                        cursorShape: Qt.PointingHandCursor
                        onClicked: root.selectedColor = modelData
                    }
                }
            }
        }

        Text {
            width: parent.width
            visible: root.confirmingDelete
            text: "Удалить зону вместе со всеми карточками?"
            color: Theme.danger
            font.pixelSize: 13
            wrapMode: Text.Wrap
            height: visible ? implicitHeight : 0
        }

        Item {
            width: parent.width
            height: 36

            FlatButton {
                anchors.left: parent.left
                anchors.verticalCenter: parent.verticalCenter
                text: root.confirmingDelete ? "Да, удалить" : "Удалить зону"
                danger: true
                visible: !root.isNew
                onClicked: {
                    if (!root.confirmingDelete) {
                        root.confirmingDelete = true
                        return
                    }
                    board.deleteZone(root.zoneId)
                    root.zoneId = ""
                    root.close()
                }
            }

            Row {
                anchors.right: parent.right
                anchors.verticalCenter: parent.verticalCenter
                spacing: 10

                FlatButton {
                    anchors.verticalCenter: parent.verticalCenter
                    text: "Отмена"
                    onClicked: root.close()
                }

                FlatButton {
                    anchors.verticalCenter: parent.verticalCenter
                    text: "Сохранить"
                    primary: true
                    onClicked: root.save()
                }
            }
        }
    }
}
}