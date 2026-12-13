import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

// Every shortcut, shown with ?.
Rectangle {
    id: overlay
    signal dismissed()
    color: "#d90e0e10"

    readonly property var keys: [
        ["N  /  Ctrl+N", qsTr("New task")],
        ["Enter", qsTr("Add the task (while typing)")],
        ["Esc", qsTr("Stop typing")],
        ["J  /  K", qsTr("Next / previous task")],
        ["X", qsTr("Done / not done")],
        ["E", qsTr("Rename")],
        ["M", qsTr("Move to the next day (late tasks: to today)")],
        ["D  /  Delete", qsTr("Delete")],
        ["F", qsTr("Work on this task with the timer")],
        ["Ctrl+Z  /  Ctrl+Shift+Z", qsTr("Undo / redo")],
        ["← → ↑ ↓", qsTr("Previous / next day, week")],
        ["PgUp  /  PgDn", qsTr("Previous / next month")],
        ["T", qsTr("Today")],
        ["Space", qsTr("Start / pause the timer")],
        ["R  /  S", qsTr("Reset / skip the timer")],
        [",", qsTr("Timer settings")],
        ["?", qsTr("This help")],
        ["Q", qsTr("Quit")],
    ]

    TapHandler { onTapped: overlay.dismissed() }

    Rectangle {
        anchors.centerIn: parent
        width: Math.min(parent.width - 60, 560)
        height: grid.implicitHeight + 64
        color: Colors.panel
        radius: theme.radius
        border.color: Colors.line

        GridLayout {
            id: grid
            anchors.fill: parent
            anchors.margins: 32
            columns: 2
            columnSpacing: 24
            rowSpacing: 7
            Repeater {
                model: overlay.keys.length * 2
                Label {
                    required property int index
                    readonly property var pair: overlay.keys[Math.floor(index / 2)]
                    text: (translator.language, pair[index % 2])
                    font.family: index % 2 === 0 ? Colors.mono : font.family
                    font.pixelSize: 14
                    color: index % 2 === 0 ? theme.accent : Colors.text
                    Layout.fillWidth: index % 2 === 1
                }
            }
        }
    }
}
