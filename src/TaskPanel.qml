import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

// The chosen day's tasks. On today it also lists unfinished tasks from
// earlier days, so nothing slips away unnoticed.
Rectangle {
    id: panel
    property date day
    property string currentId: ""
    property string editingId: ""
    signal done()
    signal todayRequested()

    readonly property string dayKey: Days.iso(day)
    readonly property int offset: Days.between(Days.today(), day)
    readonly property var dayTasks: backend.tasksFor(dayKey, backend.revision)
    readonly property var late: offset === 0 ? backend.overdue(dayKey, backend.revision) : []
    readonly property var rows: {
        const r = []
        if (late.length) {
            r.push({ kind: "header", title: qsTr("Overdue") })
            late.forEach(t => r.push(Object.assign({ kind: "task", late: true }, t)))
            r.push({ kind: "header", title: qsTr("Today") })
        }
        dayTasks.forEach(t => r.push(Object.assign({ kind: "task", late: false }, t)))
        return r
    }
    readonly property var ids: rows.filter(r => r.kind === "task").map(r => r.id)
    readonly property int openCount: dayTasks.filter(t => !t.done).length
    readonly property int doneCount: dayTasks.length - openCount

    onIdsChanged: if (ids.indexOf(currentId) < 0) currentId = ""

    function focusInput() { input.forceActiveFocus() }
    function step(n) {
        if (!ids.length) return
        const i = ids.indexOf(currentId)
        currentId = ids[i < 0 ? (n > 0 ? 0 : ids.length - 1) : Math.max(0, Math.min(ids.length - 1, i + n))]
        list.positionViewAtIndex(rows.findIndex(r => r.id === currentId), ListView.Contain)
    }
    function edit(id) { currentId = id; editingId = id }
    function removeCurrent() {
        const i = ids.indexOf(currentId)
        const next = ids[i + 1] || ids[i - 1] || ""
        backend.remove(currentId)
        currentId = next
    }
    // A late task comes to today; any other goes one day on.
    function postpone(id) {
        const t = backend.task(id)
        const today = Days.iso(Days.today())
        backend.move(id, t.date < today ? today : Days.iso(Days.add(Days.fromIso(t.date), 1)))
    }
    function focusOn(id) {
        const t = backend.task(id)
        timer.taskId = id
        timer.taskTitle = t.title
    }
    function relative() {
        if (offset === 0) return qsTr("Today")
        if (offset === 1) return qsTr("Tomorrow")
        if (offset === -1) return qsTr("Yesterday")
        return offset > 0 ? qsTr("in %n day(s)", "", offset) : qsTr("%n day(s) ago", "", -offset)
    }

    color: Colors.panel
    radius: theme.radius

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 22
        spacing: 14

        RowLayout {
            Layout.fillWidth: true
            spacing: 12
            Label {
                text: (translator.language, Days.capital(Qt.locale().toString(panel.day, "dddd, d MMMM")))
                font.pixelSize: 28
                font.weight: Font.DemiBold
                color: Colors.text
                elide: Text.ElideRight
                Layout.fillWidth: true
            }
            Rectangle {
                radius: Math.min(4, theme.radius)
                color: panel.offset === 0 ? theme.accent : Colors.raised
                implicitWidth: rel.implicitWidth + 18
                implicitHeight: 26
                Label {
                    id: rel
                    anchors.centerIn: parent
                    text: (translator.language, panel.relative())
                    font.pixelSize: 13
                    color: panel.offset === 0 ? theme.accentForeground : Colors.muted
                }
                TapHandler { onTapped: panel.todayRequested() }
            }
        }

        Label {
            text: panel.dayTasks.length === 0 ? qsTr("No tasks yet")
                  : qsTr("%n to do", "", panel.openCount) + "  ·  " + qsTr("%n done", "", panel.doneCount)
            color: Colors.muted
            font.pixelSize: 14
            Layout.topMargin: -8
        }

        TextField {
            id: input
            Layout.fillWidth: true
            placeholderText: qsTr("What do you need to do?")
            font.pixelSize: 16
            onAccepted: {
                if (backend.add(text, panel.dayKey) !== "") text = ""
            }
            Keys.onEscapePressed: { text = ""; panel.done() }
        }

        Rectangle {
            visible: backend.error !== ""
            Layout.fillWidth: true
            implicitHeight: errorText.implicitHeight + 20
            radius: Math.min(4, theme.radius)
            color: Colors.errorBack
            Label {
                id: errorText
                anchors.fill: parent
                anchors.margins: 10
                wrapMode: Text.Wrap
                text: backend.error
                color: Colors.errorText
            }
        }

        ListView {
            id: list
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            spacing: 2
            model: panel.rows
            boundsBehavior: Flickable.StopAtBounds
            ScrollBar.vertical: ScrollBar {}

            delegate: Loader {
                required property var modelData
                width: ListView.view.width
                sourceComponent: modelData.kind === "header" ? header : taskRow

                Component {
                    id: header
                    Label {
                        text: modelData.title
                        topPadding: 10
                        bottomPadding: 4
                        leftPadding: 8
                        font.pixelSize: 12
                        font.weight: Font.DemiBold
                        color: Colors.muted
                    }
                }
                Component {
                    id: taskRow
                    TaskRow {
                        task: modelData
                        late: modelData.late
                        current: panel.currentId === modelData.id
                        editing: panel.editingId === modelData.id
                        onSelectRequested: { panel.currentId = modelData.id; panel.done() }
                        onEditRequested: panel.edit(modelData.id)
                        onEditFinished: title => {
                            if (panel.editingId !== modelData.id) return
                            const id = modelData.id
                            panel.editingId = ""
                            backend.rename(id, title)
                            panel.done()
                        }
                        onEditCancelled: { panel.editingId = ""; panel.done() }
                        onPostponeRequested: panel.postpone(modelData.id)
                    }
                }
            }

            Label {
                anchors.centerIn: parent
                visible: panel.rows.length === 0
                horizontalAlignment: Text.AlignHCenter
                text: qsTr("Nothing planned for this day.\nType a task above and press Enter.")
                color: Colors.faint
                font.pixelSize: 15
            }
        }

        Label {
            Layout.fillWidth: true
            text: qsTr("N new task  ·  J/K choose  ·  X done  ·  F timer  ·  M later  ·  ? all shortcuts")
            color: Colors.faint
            font.pixelSize: 12
            elide: Text.ElideRight
        }
    }
}
