import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material

// A dialog drawn in the window's own dark colours, with corners that follow
// Hyprland's rounding.
Dialog {
    id: dialog
    parent: Overlay.overlay
    anchors.centerIn: parent
    modal: true
    padding: 24
    Material.theme: theme.light ? Material.Light : Material.Dark
    Material.accent: theme.accent
    Material.roundedScale: theme.radius

    background: Rectangle {
        color: Colors.panel
        radius: theme.radius
        border.color: Colors.line
    }
    header: Label {
        text: dialog.title
        visible: dialog.title !== ""
        padding: 24
        bottomPadding: 0
        font.pixelSize: 19
        font.weight: Font.DemiBold
        color: Colors.text
    }
    footer: DialogButtonBox {
        visible: count > 0
        padding: 16
        topPadding: 0
        background: null
    }
    Overlay.modal: Rectangle { color: Colors.scrim }
}
