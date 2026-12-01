import QtQuick
import Flowboard 1.0

Rectangle {
    id: root

    property string text: ""
    property bool primary: false
    property bool danger: false

    signal clicked()

    implicitWidth: label.implicitWidth + 28
    implicitHeight: 34
    width: implicitWidth
    height: implicitHeight
    radius: 8
    color: {
        if (!enabled)
            return Theme.surface
        if (danger)
            return area.containsMouse ? "#3b2028" : "#26171c"
        if (primary)
            return area.containsMouse ? Qt.lighter(Theme.accent, 1.12) : Theme.accent
        return area.containsMouse ? Theme.cardHover : Theme.surface
    }
    border.width: 1
    border.color: danger ? "#57303a" : primary ? Qt.darker(Theme.accent, 1.2) : Theme.panelBorder

    Text {
        id: label
        anchors.centerIn: parent
        text: root.text
        color: !root.enabled ? Theme.textFaint : root.danger ? Theme.danger : root.primary ? "#ffffff" : Theme.text
        font.pixelSize: 13
    }

    MouseArea {
        id: area
        anchors.fill: parent
        hoverEnabled: true
        cursorShape: Qt.PointingHandCursor
        onClicked: root.clicked()
    }
}
