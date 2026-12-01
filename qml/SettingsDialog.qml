import QtQuick
import QtQuick.Controls
import Flowboard 1.0

Dialog {
    id: root

    property bool autoSync: false
    property real appliedScale: appSettings.scale
    property real scaleDraft: 1

    readonly property bool scaleDirty: Math.abs(scaleDraft - appliedScale) > 0.001

    modal: true
    anchors.centerIn: parent
    width: Math.min(520, (parent ? parent.width : 800) - 80)
    height: body.implicitHeight + 40
    padding: 0
    closePolicy: Popup.CloseOnEscape

    background: Rectangle {
        color: Theme.panel
        radius: 14
        border.width: 1
        border.color: Theme.panelBorder
    }

    function changeScale(value) {
        scaleDraft = Math.max(appSettings.minScale,
                              Math.min(appSettings.maxScale, Math.round(value * 10) / 10))
    }

    function save(restart) {
        sync.serverUrl = urlField.text
        sync.token = tokenField.text
        sync.enabled = root.autoSync && urlField.text.trim().length > 0
        if (root.scaleDirty)
            appSettings.scale = root.scaleDraft
        root.close()
        if (restart)
            appSettings.restartApplication()
        else
            sync.syncNow()
    }

    onOpened: {
        urlField.text = sync.serverUrl
        tokenField.text = sync.token
        autoSync = sync.enabled
        scaleDraft = appSettings.scale
    }

    Column {
        id: body
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.margins: 20
        spacing: 12

        Text {
            height: 20
            text: "Интерфейс"
            color: Theme.text
            font.pixelSize: 15
            font.bold: true
        }

        Item {
            width: parent.width
            height: 36

            Text {
                anchors.left: parent.left
                anchors.verticalCenter: parent.verticalCenter
                text: "Масштаб интерфейса"
                color: Theme.textDim
                font.pixelSize: 13
            }

            Row {
                anchors.right: parent.right
                anchors.verticalCenter: parent.verticalCenter
                spacing: 8

                FlatButton {
                    anchors.verticalCenter: parent.verticalCenter
                    text: "−"
                    width: 36
                    enabled: root.scaleDraft > appSettings.minScale
                    onClicked: root.changeScale(root.scaleDraft - 0.1)
                }

                Text {
                    anchors.verticalCenter: parent.verticalCenter
                    width: 52
                    horizontalAlignment: Text.AlignHCenter
                    text: Math.round(root.scaleDraft * 100) + "%"
                    color: Theme.text
                    font.pixelSize: 13
                }

                FlatButton {
                    anchors.verticalCenter: parent.verticalCenter
                    text: "+"
                    width: 36
                    enabled: root.scaleDraft < appSettings.maxScale
                    onClicked: root.changeScale(root.scaleDraft + 0.1)
                }
            }
        }

        Text {
            width: parent.width
            visible: root.scaleDirty
            text: "Масштаб применится после перезапуска приложения (сейчас " +
                  Math.round(root.appliedScale * 100) + "%)."
            color: Theme.textFaint
            font.pixelSize: 12
            wrapMode: Text.Wrap
        }

        Rectangle {
            width: parent.width
            height: 1
            color: Theme.panelBorder
        }

        Text {
            height: 20
            text: "Синхронизация"
            color: Theme.text
            font.pixelSize: 15
            font.bold: true
        }

        Text {
            width: parent.width
            text: "Адрес личного сервера flowboard --serve. Пусто — работаем только локально."
            color: Theme.textFaint
            font.pixelSize: 12
            wrapMode: Text.Wrap
            height: implicitHeight
        }

        TextField {
            id: urlField
            width: parent.width
            height: 40
            implicitHeight: 40
            leftPadding: 12
            rightPadding: 12
            topPadding: 0
            bottomPadding: 0
            verticalAlignment: TextInput.AlignVCenter
            placeholderText: "http://127.0.0.1:8770"
            color: Theme.text
            placeholderTextColor: Theme.textFaint
            font.pixelSize: 14
            selectByMouse: true
            background: Rectangle {
                color: Theme.surface
                radius: 8
                border.width: 1
                border.color: urlField.activeFocus ? Theme.accent : Theme.panelBorder
            }
        }

        TextField {
            id: tokenField
            width: parent.width
            height: 40
            implicitHeight: 40
            leftPadding: 12
            rightPadding: 12
            topPadding: 0
            bottomPadding: 0
            verticalAlignment: TextInput.AlignVCenter
            placeholderText: "токен (X-Flow-Token), если задан на сервере"
            color: Theme.text
            placeholderTextColor: Theme.textFaint
            font.pixelSize: 14
            selectByMouse: true
            echoMode: TextInput.Password
            background: Rectangle {
                color: Theme.surface
                radius: 8
                border.width: 1
                border.color: tokenField.activeFocus ? Theme.accent : Theme.panelBorder
            }
        }

        Item {
            width: parent.width
            height: 36

            FlatButton {
                anchors.left: parent.left
                anchors.verticalCenter: parent.verticalCenter
                text: root.autoSync ? "Автосинк включён" : "Автосинк выключен"
                primary: root.autoSync
                onClicked: root.autoSync = !root.autoSync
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
                    text: root.scaleDirty ? "Сохранить и перезапустить" : "Сохранить"
                    primary: true
                    onClicked: root.save(root.scaleDirty)
                }
            }
        }
    }
}
