import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

// Timer lengths and behaviour; every change is saved at once.
PlainDialog {
    id: dialog
    title: qsTr("Settings")
    standardButtons: Dialog.Close

    component Minutes: SpinBox {
        editable: true
        Layout.preferredWidth: 150
        focusPolicy: Qt.StrongFocus
    }

    GridLayout {
        columns: 2
        columnSpacing: 20
        rowSpacing: 4

        Label { text: qsTr("Language"); color: Colors.text }
        ComboBox {
            id: language
            Layout.preferredWidth: 150
            // Endonyms stay untranslated, so anyone can find their own.
            readonly property var codes: ["", "en", "pl"]
            model: [qsTr("Automatic"), "English", "Polski"]
            currentIndex: Math.max(0, codes.indexOf(translator.override))
            onActivated: index => translator.override = codes[index]
        }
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
