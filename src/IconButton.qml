import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material

// A flat button with one of the app's own SVG icons, tinted to the text
// colour, and its meaning as a tooltip. The icons are compiled in, so they
// look the same on every system, with or without Nerd Fonts.
ToolButton {
    id: control
    property string tip
    property color tint: Colors.muted

    implicitWidth: 34
    implicitHeight: 34
    focusPolicy: Qt.NoFocus
    display: AbstractButton.IconOnly
    icon.width: 17
    icon.height: 17
    icon.color: hovered ? Colors.text : tint
    background: Rectangle {
        radius: Math.min(4, theme.radius)
        color: control.hovered ? Colors.raised : "transparent"
    }
    ToolTip.visible: hovered && tip !== ""
    ToolTip.delay: 400
    ToolTip.text: tip
}
