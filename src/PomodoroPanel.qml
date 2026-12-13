import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts
import QtQuick.Shapes

// The timer: a ring that empties as the session runs, the task it is for,
// and how many sessions are done today.
Rectangle {
    id: panel
    signal openSettings()

    readonly property real progress: timer.total > 0 ? timer.remaining / timer.total : 0
    readonly property string phaseName: (translator.language,
        timer.phase === "focus" ? qsTr("Focus") : timer.phase === "short" ? qsTr("Short break") : qsTr("Long break"))
    readonly property color ringColor: timer.phase === "focus" ? theme.accent : Colors.muted

    function clock(s) { return Days.pad(Math.floor(s / 60)) + ":" + Days.pad(s % 60) }

    color: Colors.panel
    radius: theme.radius

    IconButton {
        anchors.top: parent.top
        anchors.right: parent.right
        anchors.margins: 8
        icon.source: "qrc:/icons/settings.svg"
        tip: qsTr("Settings (,)")
        onClicked: panel.openSettings()
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 16
        spacing: 10

        Label {
            Layout.alignment: Qt.AlignHCenter
            text: panel.phaseName + (timer.started && !timer.running ? "  ·  " + qsTr("paused") : "")
            font.pixelSize: 15
            font.weight: Font.DemiBold
            color: timer.phase === "focus" ? Colors.text : Colors.muted
        }

        Item {
            id: dial
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.minimumHeight: 120
            readonly property real size: Math.min(width, height)

            Shape {
                anchors.centerIn: parent
                width: dial.size
                height: dial.size
                preferredRendererType: Shape.CurveRenderer
                ShapePath {
                    strokeColor: Colors.raised
                    strokeWidth: 8
                    fillColor: "transparent"
                    PathAngleArc {
                        centerX: dial.size / 2; centerY: dial.size / 2
                        radiusX: dial.size / 2 - 6; radiusY: radiusX
                        startAngle: 0; sweepAngle: 360
                    }
                }
                ShapePath {
                    strokeColor: panel.ringColor
                    strokeWidth: 8
                    fillColor: "transparent"
                    capStyle: ShapePath.RoundCap
                    PathAngleArc {
                        centerX: dial.size / 2; centerY: dial.size / 2
                        radiusX: dial.size / 2 - 6; radiusY: radiusX
                        startAngle: -90; sweepAngle: 360 * panel.progress
                    }
                }
            }

            Column {
                anchors.centerIn: parent
                spacing: 4
                Text {
                    anchors.horizontalCenter: parent.horizontalCenter
                    text: panel.clock(timer.remaining)
                    font.features: { "tnum": 1 }
                    font.weight: Font.Light
                    font.pixelSize: Math.max(28, Math.round(dial.size * 0.2))
                    color: timer.running ? Colors.text : Colors.muted
                }
                Row {
                    anchors.horizontalCenter: parent.horizontalCenter
                    spacing: 6
                    Repeater {
                        model: timer.longEvery
                        Rectangle {
                            required property int index
                            width: 7; height: 7; radius: 3.5
                            color: index < timer.cycle ? theme.accent : "transparent"
                            border.width: index < timer.cycle ? 0 : 1
                            border.color: Colors.faint
                        }
                    }
                }
            }
        }

        Label {
            Layout.fillWidth: true
            horizontalAlignment: Text.AlignHCenter
            elide: Text.ElideRight
            text: timer.taskTitle !== "" ? timer.taskTitle : qsTr("No task picked: select one and press F")
            color: timer.taskTitle !== "" ? Colors.text : Colors.faint
            font.pixelSize: 14
        }

        RowLayout {
            Layout.alignment: Qt.AlignHCenter
            spacing: 6
            Button {
                id: startButton
                text: timer.running ? qsTr("Pause") : timer.started ? qsTr("Resume") : qsTr("Start")
                focusPolicy: Qt.NoFocus
                implicitWidth: 130
                implicitHeight: 40
                contentItem: Text {
                    text: startButton.text
                    font.pixelSize: 15
                    font.weight: Font.DemiBold
                    color: timer.running ? Colors.text : theme.accentForeground
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }
                background: Rectangle {
                    radius: Math.min(6, theme.radius)
                    color: timer.running ? Colors.raised : startButton.hovered ? Qt.lighter(theme.accent, 1.1) : theme.accent
                }
                onClicked: timer.toggle()
            }
            IconButton { icon.source: "qrc:/icons/reset.svg"; tip: qsTr("Reset (R)"); onClicked: timer.reset() }
            IconButton { icon.source: "qrc:/icons/skip.svg"; tip: qsTr("Skip to next (S)"); onClicked: timer.skip() }
        }

        Label {
            Layout.alignment: Qt.AlignHCenter
            text: qsTr("Today: %n pomodoro(s)", "", timer.doneToday)
            color: Colors.muted
            font.pixelSize: 12
        }
    }
}
