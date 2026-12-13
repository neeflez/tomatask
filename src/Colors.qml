pragma Singleton
import QtQuick

// Greys for the window, dark or light; the accent comes from `theme`
// (Omarchy's, or the one picked in the settings).
QtObject {
    readonly property bool light: theme.light
    readonly property color window: light ? "#f3f3f5" : "#0e0e10"
    readonly property color panel: light ? "#ffffff" : "#151518"
    readonly property color raised: light ? "#ebebef" : "#1d1d22"
    readonly property color line: light ? "#dadae0" : "#28282f"
    readonly property color text: light ? "#16161a" : "#ececf1"
    readonly property color muted: light ? "#5e5e6a" : "#8e8e99"
    readonly property color faint: light ? "#9b9ba6" : "#55555f"
    readonly property color scrim: light ? "#b3f3f3f5" : "#d90e0e10"
    readonly property color errorBack: light ? "#fde8e8" : "#3a1d1d"
    readonly property color errorText: light ? "#9b1c1c" : "#ffb4b4"
}
