import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

// One task: tick it off, rename it in place, give it to the timer, push it
// to the next day, or delete it.
Rectangle {
    id: row
    required property var task
    property bool current: false
    property bool editing: false
    property bool late: false
    readonly property bool timed: timer.taskId === task.id
    readonly property bool showTools: hover.hovered || current

    signal selectRequested()
    signal editRequested()
    signal editFinished(string title)
    signal editCancelled()
    signal postponeRequested()

    implicitHeight: 48
    radius: Math.min(6, theme.radius)
    color: current ? Colors.raised : hover.hovered ? Qt.lighter(Colors.panel, 1.25) : "transparent"

    HoverHandler { id: hover }
    TapHandler { onTapped: row.selectRequested(); onDoubleTapped: row.editRequested() }

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 4
        anchors.rightMargin: 8
        spacing: 6

        CheckBox {
            checked: row.task.done
            focusPolicy: Qt.NoFocus
            onToggled: backend.toggle(row.task.id)
        }

        Label {
            visible: !row.editing
            Layout.fillWidth: true
            text: row.task.title
            elide: Text.ElideRight
            font.pixelSize: 15
            font.strikeout: row.task.done
            color: row.task.done ? Colors.faint : Colors.text
        }

        TextField {
            id: editor
            visible: row.editing
            Layout.fillWidth: true
            font.pixelSize: 15
            onVisibleChanged: if (visible) { text = row.task.title; forceActiveFocus(); selectAll() }
            onAccepted: row.editFinished(text)
            Keys.onEscapePressed: row.editCancelled()
            onActiveFocusChanged: if (!activeFocus && visible) row.editFinished(text)
        }

        Label {
            visible: row.late
            text: (translator.language, Qt.locale().toString(Days.fromIso(row.task.date), "ddd d.MM"))
            font.pixelSize: 12
            color: Colors.muted
        }

        Row {
            visible: row.task.pomodoros > 0 || (row.timed && !(row.showTools && !row.editing))
            spacing: 5
            readonly property color tone: row.timed ? theme.accent : Colors.muted
            Rectangle {
                anchors.verticalCenter: parent.verticalCenter
                width: 12; height: 12; radius: 6
                color: "transparent"
                border.width: 1.5
                border.color: parent.tone
                Rectangle { anchors.centerIn: parent; width: 4; height: 4; radius: 2; color: parent.border.color }
            }
            Label {
                visible: row.task.pomodoros > 0
                text: row.task.pomodoros
                font.pixelSize: 13
                color: parent.tone
            }
            ToolTip.visible: pomHover.hovered
            ToolTip.text: qsTr("%n pomodoro(s) done", "", row.task.pomodoros)
            HoverHandler { id: pomHover }
        }

        Row {
            visible: row.showTools && !row.editing
            spacing: 0
            IconButton {
                icon.source: "qrc:/icons/target.svg"
                tint: row.timed ? theme.accent : Colors.muted
                tip: qsTr("Work on this with the timer (F)")
                onClicked: { row.selectRequested(); timer.taskId = row.task.id; timer.taskTitle = row.task.title }
            }
            IconButton {
                icon.source: "qrc:/icons/later.svg"
                tip: row.late ? qsTr("Move to today (M)") : qsTr("Move to the next day (M)")
                onClicked: { row.selectRequested(); row.postponeRequested() }
            }
            IconButton {
                icon.source: "qrc:/icons/trash.svg"
                tip: qsTr("Delete (D)")
                onClicked: backend.remove(row.task.id)
            }
        }
    }
}
