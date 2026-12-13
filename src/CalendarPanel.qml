import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

// The month: pick a day to see its tasks. A dot marks days with open tasks,
// a hollow one days where everything is done.
Rectangle {
    id: panel
    property date selected
    signal picked(date day)

    // The month on show follows the selected day.
    readonly property int viewYear: selected.getFullYear()
    readonly property int viewMonth: selected.getMonth()
    readonly property var summary: backend.monthSummary(viewYear, viewMonth + 1, backend.revision)

    color: Colors.panel
    radius: theme.radius
    implicitHeight: column.implicitHeight + 28

    ColumnLayout {
        id: column
        anchors.fill: parent
        anchors.margins: 14
        spacing: 6

        RowLayout {
            Layout.fillWidth: true
            IconButton { icon.source: "qrc:/icons/chevron-left.svg"; tip: qsTr("Previous month (PgUp)"); onClicked: panel.picked(Days.addMonths(panel.selected, -1)) }
            Label {
                Layout.fillWidth: true
                horizontalAlignment: Text.AlignHCenter
                font.pixelSize: 17
                font.weight: Font.DemiBold
                color: Colors.text
                text: translator.language, Days.capital(Qt.locale().standaloneMonthName(panel.viewMonth, Locale.LongFormat)) + " " + panel.viewYear
            }
            IconButton { icon.source: "qrc:/icons/chevron-right.svg"; tip: qsTr("Next month (PgDn)"); onClicked: panel.picked(Days.addMonths(panel.selected, 1)) }
        }

        DayOfWeekRow {
            Layout.fillWidth: true
            locale: (translator.language, Qt.locale())
            delegate: Label {
                required property string shortName
                text: shortName
                font.pixelSize: 12
                color: Colors.faint
                horizontalAlignment: Text.AlignHCenter
            }
        }

        MonthGrid {
            id: grid
            Layout.fillWidth: true
            Layout.preferredHeight: 6 * 44
            month: panel.viewMonth
            year: panel.viewYear
            locale: (translator.language, Qt.locale())
            spacing: 2

            delegate: Item {
                id: cell
                required property int day
                required property int month
                required property int year
                readonly property date date: new Date(year, month, day)
                readonly property string key: Days.iso(date)
                readonly property bool inMonth: month === panel.viewMonth
                readonly property bool isSelected: Days.same(date, panel.selected)
                readonly property bool isToday: Days.same(date, Days.today())
                readonly property var counts: panel.summary[key] || ({})
                implicitHeight: 42

                Rectangle {
                    anchors.centerIn: parent
                    width: Math.min(parent.width, 44)
                    height: 40
                    radius: Math.min(6, theme.radius)
                    color: cell.isSelected ? theme.accent : hover.hovered ? Colors.raised : "transparent"
                    border.width: cell.isToday && !cell.isSelected ? 1 : 0
                    border.color: theme.accent

                    Text {
                        anchors.horizontalCenter: parent.horizontalCenter
                        anchors.top: parent.top
                        anchors.topMargin: 7
                        text: cell.day
                        font.pixelSize: 14
                        font.weight: cell.isToday ? Font.Bold : Font.Normal
                        color: cell.isSelected ? theme.accentForeground : cell.inMonth ? Colors.text : Colors.faint
                    }
                    Rectangle {
                        visible: (cell.counts.open || 0) + (cell.counts.done || 0) > 0
                        anchors.horizontalCenter: parent.horizontalCenter
                        anchors.bottom: parent.bottom
                        anchors.bottomMargin: 5
                        width: 6; height: 6; radius: 3
                        readonly property bool open: (cell.counts.open || 0) > 0
                        color: open ? (cell.isSelected ? theme.accentForeground : theme.accent) : "transparent"
                        border.width: open ? 0 : 1
                        border.color: cell.isSelected ? theme.accentForeground : Colors.muted
                    }
                }
                HoverHandler { id: hover; cursorShape: Qt.PointingHandCursor }
                TapHandler { onTapped: panel.picked(cell.date) }
            }
        }
    }
}
