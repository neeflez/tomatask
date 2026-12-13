import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

ApplicationWindow {
    id: win
    width: 1120
    height: 720
    minimumWidth: 860
    minimumHeight: 600
    visible: true
    title: "Tomatask"
    color: Colors.window

    Material.theme: theme.light ? Material.Light : Material.Dark
    Material.accent: theme.accent
    Material.roundedScale: theme.radius

    // The day the task list shows, always local midnight.
    property date selected: Days.today()
    // The task the keyboard points at in the list.
    readonly property string currentId: tasks.currentId
    property bool helpVisible: false
    property bool quitConfirmed: false
    readonly property bool typing: activeFocusItem !== null && activeFocusItem.hasOwnProperty("cursorPosition")
    // Single-key shortcuts stand down while typing or while a dialog is open.
    readonly property bool busy: typing || settings.opened || quitDialog.opened

    function select(d) { selected = Days.midnight(d) }
    function leaveInput() { keyRoot.forceActiveFocus() }
    function quit() {
        if (timer.running && !quitConfirmed) { quitDialog.open(); return }
        quitConfirmed = true
        Qt.quit()
    }

    onClosing: close => {
        if (timer.running && !quitConfirmed) { close.accepted = false; quitDialog.open() }
    }

    // Credit the finished focus session to the task it was for.
    Connections {
        target: timer
        function onFocusCompleted(taskId) { if (taskId) backend.addPomodoro(taskId) }
    }
    // A finished phase shows in the window too, and the window asks for
    // attention where no notification daemon did.
    Connections {
        target: timer
        function onAlert(title, body, desktopNotified) {
            banner.show(title, body)
            win.alert(0)
            if (!desktopNotified) { win.show(); win.raise(); win.requestActivate() }
        }
    }
    // Keep the bar's task title right when the task is renamed or removed.
    Connections {
        target: backend
        function onChanged() {
            if (!timer.taskId) return
            const t = backend.task(timer.taskId)
            if (t.id === undefined) { timer.taskId = ""; timer.taskTitle = "" }
            else timer.taskTitle = t.title
        }
    }

    Shortcut { sequence: "?"; context: Qt.ApplicationShortcut; enabled: !win.busy; onActivated: win.helpVisible = !win.helpVisible }
    Shortcut { sequence: "Q"; context: Qt.ApplicationShortcut; enabled: !win.busy; onActivated: win.quit() }
    Shortcut { sequence: "Space"; context: Qt.ApplicationShortcut; enabled: !win.busy; onActivated: timer.toggle() }
    Shortcut { sequence: "R"; context: Qt.ApplicationShortcut; enabled: !win.busy; onActivated: timer.reset() }
    Shortcut { sequence: "S"; context: Qt.ApplicationShortcut; enabled: !win.busy; onActivated: timer.skip() }
    Shortcut { sequences: [StandardKey.Undo]; context: Qt.ApplicationShortcut; enabled: !win.busy; onActivated: backend.undo() }
    Shortcut { sequences: [StandardKey.Redo, "Ctrl+Shift+Z"]; context: Qt.ApplicationShortcut; enabled: !win.busy; onActivated: backend.redo() }
    Shortcut { sequences: ["N", "/"]; context: Qt.ApplicationShortcut; enabled: !win.busy; onActivated: tasks.focusInput() }
    Shortcut { sequence: "Ctrl+N"; context: Qt.ApplicationShortcut; onActivated: tasks.focusInput() }
    Shortcut { sequence: "Left"; context: Qt.ApplicationShortcut; enabled: !win.busy; onActivated: win.select(Days.add(win.selected, -1)) }
    Shortcut { sequence: "Right"; context: Qt.ApplicationShortcut; enabled: !win.busy; onActivated: win.select(Days.add(win.selected, 1)) }
    Shortcut { sequence: "Up"; context: Qt.ApplicationShortcut; enabled: !win.busy; onActivated: win.select(Days.add(win.selected, -7)) }
    Shortcut { sequence: "Down"; context: Qt.ApplicationShortcut; enabled: !win.busy; onActivated: win.select(Days.add(win.selected, 7)) }
    Shortcut { sequence: "PgUp"; context: Qt.ApplicationShortcut; enabled: !win.busy; onActivated: win.select(Days.addMonths(win.selected, -1)) }
    Shortcut { sequence: "PgDown"; context: Qt.ApplicationShortcut; enabled: !win.busy; onActivated: win.select(Days.addMonths(win.selected, 1)) }
    Shortcut { sequences: ["T", "Home"]; context: Qt.ApplicationShortcut; enabled: !win.busy; onActivated: win.select(Days.today()) }
    Shortcut { sequence: "J"; context: Qt.ApplicationShortcut; enabled: !win.busy; onActivated: tasks.step(1) }
    Shortcut { sequence: "K"; context: Qt.ApplicationShortcut; enabled: !win.busy; onActivated: tasks.step(-1) }
    Shortcut { sequences: ["X", "Return", "Enter"]; context: Qt.ApplicationShortcut; enabled: !win.busy && win.currentId !== ""; onActivated: backend.toggle(win.currentId) }
    Shortcut { sequences: ["E", "F2"]; context: Qt.ApplicationShortcut; enabled: !win.busy && win.currentId !== ""; onActivated: tasks.edit(win.currentId) }
    Shortcut { sequences: ["Delete", "D"]; context: Qt.ApplicationShortcut; enabled: !win.busy && win.currentId !== ""; onActivated: tasks.removeCurrent() }
    Shortcut { sequence: "M"; context: Qt.ApplicationShortcut; enabled: !win.busy && win.currentId !== ""; onActivated: tasks.postpone(win.currentId) }
    Shortcut { sequence: "F"; context: Qt.ApplicationShortcut; enabled: !win.busy && win.currentId !== ""; onActivated: tasks.focusOn(win.currentId) }
    Shortcut { sequence: ","; context: Qt.ApplicationShortcut; enabled: !win.busy; onActivated: settings.open() }
    Shortcut {
        sequence: "Esc"; context: Qt.ApplicationShortcut
        enabled: !settings.opened && !quitDialog.opened
        onActivated: {
            if (win.helpVisible) win.helpVisible = false
            else win.leaveInput()
        }
    }

    // Right-to-left languages mirror the window; the Translator sets the
    // application's layout direction.
    Item {
        id: keyRoot
        anchors.fill: parent
        focus: true
        LayoutMirroring.enabled: Qt.application.layoutDirection === Qt.RightToLeft
        LayoutMirroring.childrenInherit: true

        TapHandler { onTapped: win.leaveInput() }

        RowLayout {
            anchors.fill: parent
            anchors.margins: 18
            spacing: 18

            ColumnLayout {
                Layout.preferredWidth: 380
                Layout.maximumWidth: 380
                Layout.fillHeight: true
                spacing: 18

                CalendarPanel {
                    Layout.fillWidth: true
                    selected: win.selected
                    onPicked: d => win.select(d)
                }
                PomodoroPanel {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    onOpenSettings: settings.open()
                }
            }

            TaskPanel {
                id: tasks
                Layout.fillWidth: true
                Layout.fillHeight: true
                day: win.selected
                onDone: win.leaveInput()
                onTodayRequested: win.select(Days.today())
            }
        }

        Rectangle {
            id: banner
            function show(title, body) { bannerTitle.text = title; bannerBody.text = body; visible = true; hide.restart() }
            visible: false
            z: 10
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.top: parent.top
            anchors.topMargin: 12
            width: bannerRow.implicitWidth + 36
            height: 52
            radius: Math.min(8, theme.radius)
            color: theme.accent
            Row {
                id: bannerRow
                anchors.centerIn: parent
                spacing: 10
                Label { id: bannerTitle; font.weight: Font.DemiBold; font.pixelSize: 15; color: theme.accentForeground }
                Label { id: bannerBody; font.pixelSize: 15; color: theme.accentForeground }
            }
            Timer { id: hide; interval: 10000; onTriggered: banner.visible = false }
            TapHandler { onTapped: banner.visible = false }
        }

        HelpOverlay {
            anchors.fill: parent
            visible: win.helpVisible
            onDismissed: win.helpVisible = false
        }
    }

    SettingsDialog { id: settings; onClosed: win.leaveInput() }

    PlainDialog {
        id: quitDialog
        title: qsTr("The timer is running")
        Label { text: qsTr("Close Tomatask and stop the timer?"); color: Colors.text }
        standardButtons: Dialog.Yes | Dialog.Cancel
        onAccepted: { win.quitConfirmed = true; Qt.quit() }
        onClosed: win.leaveInput()
    }
}
