import QtQuick
import QtQuick.Controls
import Flowboard 1.0

Dialog {
    id: root

    property string cardId: ""
    property bool isNew: false

    readonly property real uiScale: appSettings.scale > 0 ? appSettings.scale : 1

    modal: true
    anchors.centerIn: parent
    width: Math.min(560 * uiScale, (parent ? parent.width : 800) - 80)
    height: (body.implicitHeight + 40) * uiScale
    padding: 0
    closePolicy: Popup.CloseOnEscape

    background: Rectangle {
        color: Theme.panel
        radius: 14 * root.uiScale
        border.width: 1
        border.color: Theme.panelBorder
    }

    function openForCard(id, created) {
        cardId = id
        isNew = created
        const data = board.cardData(id)
        titleField.text = data.title || ""
        notesField.text = data.notes || ""
        open()
        titleField.forceActiveFocus()
        titleField.selectAll()
    }

    function save() {
        if (!cardId) {
            close()
            return
        }
        board.updateCard(cardId, titleField.text.trim(), notesField.text)
        close()
    }

    onClosed: {
        if (isNew && cardId && titleField.text.trim().length === 0 && notesField.text.trim().length === 0)
            board.deleteCard(cardId)
        cardId = ""
        isNew = false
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
            text: root.isNew ? "Новая карточка" : "Карточка"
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
            placeholderText: "что нужно сделать"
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

        TextArea {
            id: notesField
            width: parent.width
            height: 130
            implicitHeight: 130
            leftPadding: 12
            rightPadding: 12
            topPadding: 10
            bottomPadding: 10
            placeholderText: "детали (необязательно)"
            color: Theme.text
            placeholderTextColor: Theme.textFaint
            font.pixelSize: 13
            wrapMode: TextArea.Wrap
            selectByMouse: true
            background: Rectangle {
                color: Theme.surface
                radius: 8
                border.width: 1
                border.color: notesField.activeFocus ? Theme.accent : Theme.panelBorder
            }
        }

        Item {
            width: parent.width
            height: 36

            FlatButton {
                anchors.left: parent.left
                anchors.verticalCenter: parent.verticalCenter
                text: "Удалить"
                danger: true
                visible: !root.isNew
                onClicked: {
                    board.deleteCard(root.cardId)
                    root.cardId = ""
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