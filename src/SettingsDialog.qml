import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

// Language, look, the Omarchy bar and the timer; every change is saved at once.
PlainDialog {
    id: dialog
    title: qsTr("Settings")
    standardButtons: Dialog.Close

    readonly property bool omarchyLook: theme.omarchy && theme.followOmarchy
    readonly property var accents: ["#FFD60A", "#F76B15", "#E5484D", "#E93D82", "#8E4EC6", "#3E63DD", "#0090FF", "#12A594", "#46A758", "#8D8D8D"]

    component Heading: Label {
        font.pixelSize: 13
        font.weight: Font.DemiBold
        color: Colors.muted
        Layout.topMargin: 6
    }
    component Minutes: SpinBox {
        editable: true
        Layout.preferredWidth: 150
        focusPolicy: Qt.StrongFocus
    }

    RowLayout {
        spacing: 36

        // Look and language.
        ColumnLayout {
            Layout.alignment: Qt.AlignTop
            Layout.preferredWidth: 330
            spacing: 6

            Heading { text: qsTr("Look") }
            RowLayout {
                Label { text: qsTr("Language"); color: Colors.text; Layout.fillWidth: true }
                ComboBox {
                    Layout.preferredWidth: 160
                    // Endonyms stay untranslated, so anyone can find their own.
                    readonly property var codes: ["", "en", "pl"]
                    model: [qsTr("Automatic"), "English", "Polski"]
                    currentIndex: Math.max(0, codes.indexOf(translator.override))
                    onActivated: index => translator.override = codes[index]
                }
            }
            CheckBox {
                visible: theme.omarchy
                text: qsTr("Use the Omarchy theme")
                checked: theme.followOmarchy
                onToggled: theme.followOmarchy = checked
            }
            RowLayout {
                enabled: !dialog.omarchyLook
                opacity: enabled ? 1 : 0.45
                Label { text: qsTr("Mode"); color: Colors.text; Layout.fillWidth: true }
                ComboBox {
                    Layout.preferredWidth: 160
                    model: [qsTr("Dark"), qsTr("Light")]
                    currentIndex: theme.customLight ? 1 : 0
                    onActivated: index => theme.customLight = index === 1
                }
            }
            Label {
                enabled: !dialog.omarchyLook
                opacity: enabled ? 1 : 0.45
                text: qsTr("Accent")
                color: Colors.text
            }
            Flow {
                enabled: !dialog.omarchyLook
                opacity: enabled ? 1 : 0.45
                Layout.fillWidth: true
                spacing: 8
                Repeater {
                    model: dialog.accents
                    AbstractButton {
                        id: swatch
                        required property string modelData
                        readonly property bool chosen: theme.customAccent === modelData
                        width: 30; height: 30
                        focusPolicy: Qt.StrongFocus
                        onClicked: theme.customAccent = modelData
                        background: Rectangle {
                            radius: 15
                            color: swatch.modelData
                            border.width: swatch.chosen || swatch.activeFocus ? 3 : 0
                            border.color: Colors.text
                        }
                    }
                }
            }
            Label {
                visible: dialog.omarchyLook
                Layout.fillWidth: true
                wrapMode: Text.Wrap
                text: qsTr("Colours follow your Omarchy theme. Turn this off to pick your own.")
                color: Colors.muted
                font.pixelSize: 12
            }

            Heading { visible: theme.omarchy; text: qsTr("Omarchy bar") }
            CheckBox {
                visible: theme.omarchy
                text: qsTr("Show in the Omarchy bar")
                checked: timer.showInBar
                onToggled: timer.showInBar = checked
            }
            Label {
                visible: theme.omarchy && !timer.barWidgetInstalled
                Layout.fillWidth: true
                wrapMode: Text.Wrap
                text: qsTr("The widget is not on your bar yet: the README shows the one line to add to shell.json.")
                color: Colors.muted
                font.pixelSize: 12
            }
        }

        // The timer.
        GridLayout {
            Layout.alignment: Qt.AlignTop
            columns: 2
            columnSpacing: 20
            rowSpacing: 4

            Heading { text: qsTr("Timer"); Layout.columnSpan: 2 }
            Label { text: qsTr("Focus (minutes)"); color: Colors.text }
            Minutes { from: 1; to: 180; value: timer.focusMinutes; onValueModified: timer.focusMinutes = value }
            Label { text: qsTr("Short break (minutes)"); color: Colors.text }
            Minutes { from: 1; to: 60; value: timer.shortMinutes; onValueModified: timer.shortMinutes = value }
            Label { text: qsTr("Long break (minutes)"); color: Colors.text }
            Minutes { from: 1; to: 120; value: timer.longMinutes; onValueModified: timer.longMinutes = value }
            Label { text: qsTr("Sessions before a long break"); color: Colors.text }
            Minutes { from: 2; to: 12; value: timer.longEvery; onValueModified: timer.longEvery = value }
            CheckBox {
                Layout.columnSpan: 2
                text: qsTr("Start breaks on their own")
                checked: timer.autoStart
                onToggled: timer.autoStart = checked
            }
            CheckBox {
                Layout.columnSpan: 2
                visible: timer.soundAvailable
                text: qsTr("Play a sound when a session ends")
                checked: timer.sound
                onToggled: timer.sound = checked
            }
        }
    }
}
