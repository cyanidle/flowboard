pragma Singleton
import QtQuick

QtObject {
    readonly property color bg: "#0e1014"
    readonly property color surface: "#151821"
    readonly property color panel: "#1b1f28"
    readonly property color panelBorder: "#262c38"
    readonly property color card: "#242a35"
    readonly property color cardHover: "#2e3542"
    readonly property color text: "#e7ebf3"
    readonly property color textDim: "#98a1b3"
    readonly property color textFaint: "#5d6577"
    readonly property color accent: "#4c8dff"
    readonly property color danger: "#ff6b81"
    readonly property color ok: "#3ecf8e"

    readonly property var zonePalette: [
        "#4c8dff", "#f2a03d", "#9b6cff", "#3ecf8e", "#ff6b81", "#4ec9d9"
    ]
}
