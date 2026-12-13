import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material

// A flat button showing one Nerd Font glyph, with its meaning as a tooltip.
ToolButton {
    id: control
    property string glyph
    property string tip
    property color tint: Colors.muted

    implicitWidth: 34
    implicitHeight: 34
    focusPolicy: Qt.NoFocus
    contentItem: Text {
        text: control.glyph
        font.family: Colors.mono
        font.pixelSize: 15
        color: control.hovered ? Colors.text : control.tint
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
    }
    background: Rectangle {
        radius: Math.min(4, theme.radius)
        color: control.hovered ? Colors.raised : "transparent"
    }
    ToolTip.visible: hovered && tip !== ""
    ToolTip.delay: 400
    ToolTip.text: tip
}
