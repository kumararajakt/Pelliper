import QtQuick
import QtQuick.Controls as Controls
import QtQuick.Dialogs
import QtQuick.Layouts
import Qt.labs.platform as Platform
import com.pelliper.calendar

Controls.ApplicationWindow {
    id: calWin
    width: 1060
    height: 680
    visible: true
    color: Theme.backgroundColor
    title: qsTr("Calendar")

    Platform.MenuBar {
        Platform.Menu {
            title: qsTr("&File")
            Platform.MenuItem {
                text: qsTr("&New Event…")
                shortcut: StandardKey.New
                onTriggered: newEventPopup.open()
            }
            Platform.MenuItem {
                text: qsTr("New &Calendar…")
                onTriggered: addCalPopup.open()
            }
            Platform.MenuSeparator {}
            Platform.MenuItem {
                text: qsTr("&Quit")
                role: Platform.MenuItem.QuitRole
                shortcut: StandardKey.Quit
                onTriggered: Qt.quit()
            }
        }

        Platform.Menu {
            title: qsTr("&View")
            Platform.MenuItemGroup {
                id: calViewModeGroup
            }
            Platform.MenuItem {
                text: qsTr("&Day")
                checkable: true
                checked: calWin.viewMode === "day"
                group: calViewModeGroup
                shortcut: "Ctrl+1"
                onTriggered: calWin.viewMode = "day"
            }
            Platform.MenuItem {
                text: qsTr("&Week")
                checkable: true
                checked: calWin.viewMode === "week"
                group: calViewModeGroup
                shortcut: "Ctrl+2"
                onTriggered: calWin.viewMode = "week"
            }
            Platform.MenuItem {
                text: qsTr("&Month")
                checkable: true
                checked: calWin.viewMode === "month"
                group: calViewModeGroup
                shortcut: "Ctrl+3"
                onTriggered: calWin.viewMode = "month"
            }
            Platform.MenuItem {
                text: qsTr("&Year")
                checkable: true
                checked: calWin.viewMode === "year"
                group: calViewModeGroup
                shortcut: "Ctrl+4"
                onTriggered: calWin.viewMode = "year"
            }
            Platform.MenuSeparator {}
            Platform.MenuItem {
                text: qsTr("Go to &Today")
                shortcut: "Ctrl+T"
                onTriggered: calWin.goToday()
            }
        }

        Platform.Menu {
            title: qsTr("&Help")
            Platform.MenuItem {
                text: qsTr("&About Calendar")
                role: Platform.MenuItem.AboutRole
                onTriggered: aboutCalDialog.open()
            }
        }
    }

    property int viewYear: new Date().getFullYear()
    property int viewMonth: new Date().getMonth() // 0-11
    property int selectedDay: new Date().getDate()
    property string viewMode: "month" // "day" | "week" | "month" | "year"
    property bool sidebarVisible: true
    property string searchQuery: ""
    property var hiddenCalendarIds: ({})

    readonly property int todayYear: new Date().getFullYear()
    readonly property int todayMonth: new Date().getMonth()
    readonly property int todayDay: new Date().getDate()

    readonly property var selectedDayEvents: eventsForDate(viewYear, viewMonth, selectedDay)

    function reloadMonth() {
        const start = Math.floor(new Date(viewYear, viewMonth, 1, 0, 0, 0).getTime() / 1000) - 7 * 86400
        const end = Math.floor(new Date(viewYear, viewMonth + 1, 1, 0, 0, 0).getTime() / 1000) + 14 * 86400
        calendarController.refreshCalendars()
        calendarController.loadEvents(start, end)
    }

    function toggleCalendarVisible(calId) {
        const next = Object.assign({}, hiddenCalendarIds)
        next[calId] = !next[calId]
        hiddenCalendarIds = next
    }

    function eventsForDate(year, month, day) {
        const dayStart = Math.floor(new Date(year, month, day, 0, 0, 0).getTime() / 1000)
        const dayEnd = dayStart + 86399
        const q = searchQuery.trim().toLowerCase()
        const out = []
        const list = calendarController.events
        for (let i = 0; i < list.length; ++i) {
            const ev = list[i]
            if (hiddenCalendarIds[ev.calendar_id]) continue
            if (ev.end_ts >= dayStart && ev.start_ts <= dayEnd) {
                if (q.length === 0
                    || (ev.title || "").toLowerCase().indexOf(q) >= 0
                    || (ev.location || "").toLowerCase().indexOf(q) >= 0) {
                    out.push(ev)
                }
            }
        }
        return out
    }

    function cellDateForIndex(year, month, idx) {
        const offset = new Date(year, month, 1).getDay()
        const d = new Date(year, month, 1 + (idx - offset))
        return {
            year: d.getFullYear(),
            month: d.getMonth(),
            day: d.getDate(),
            inMonth: d.getFullYear() === year && d.getMonth() === month
        }
    }

    function prevPeriod() {
        if (viewMode === "year") {
            viewYear -= 1
        } else {
            if (viewMonth === 0) {
                viewMonth = 11
                viewYear -= 1
            } else {
                viewMonth -= 1
            }
        }
        reloadMonth()
    }

    function nextPeriod() {
        if (viewMode === "year") {
            viewYear += 1
        } else {
            if (viewMonth === 11) {
                viewMonth = 0
                viewYear += 1
            } else {
                viewMonth += 1
            }
        }
        reloadMonth()
    }

    function goToday() {
        const now = new Date()
        viewYear = now.getFullYear()
        viewMonth = now.getMonth()
        selectedDay = now.getDate()
        reloadMonth()
    }

    Component.onCompleted: reloadMonth()

    RowLayout {
        anchors.fill: parent
        spacing: 0

        // Left Sidebar: Mini Month + Calendars
        Rectangle {
            visible: calWin.sidebarVisible
            Layout.preferredWidth: 248
            Layout.fillHeight: true
            color: Theme.alternateBackgroundColor

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 12
                spacing: 14

                // Sidebar header with toggle
                RowLayout {
                    Layout.fillWidth: true
                    Item { Layout.fillWidth: true }
                    Controls.ToolButton {
                        implicitWidth: 28
                        implicitHeight: 28
                        padding: 0
                        onClicked: calWin.sidebarVisible = false
                        Controls.ToolTip { y: parent.height + 6; delay: 450; visible: parent.hovered && !parent.down; text: qsTr("Hide Sidebar") }
                        background: Rectangle {
                            radius: 14
                            color: parent.hovered ? Theme.hoverColor : Qt.rgba(1, 1, 1, 0.06)
                            border.width: 1
                            border.color: Theme.separatorColor
                        }
                        contentItem: Controls.Label {
                            text: "◧"
                            color: Theme.textColor
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignVCenter
                        }
                    }
                }

                // Mini Month Card
                Rectangle {
                    Layout.fillWidth: true
                    implicitHeight: miniCalCol.implicitHeight + 20
                    radius: 10
                    color: Theme.baseColor
                    border.width: 1
                    border.color: Theme.separatorColor

                    ColumnLayout {
                        id: miniCalCol
                        anchors {
                            left: parent.left; right: parent.right; top: parent.top
                            margins: 10
                        }
                        spacing: 8

                        RowLayout {
                            Layout.fillWidth: true
                            Controls.Label {
                                Layout.fillWidth: true
                                text: new Date(calWin.viewYear, calWin.viewMonth, 1).toLocaleDateString(Qt.locale(), "MMMM yyyy")
                                font.bold: true
                                color: Theme.textColor
                            }
                            Controls.ToolButton {
                                implicitWidth: 22; implicitHeight: 22; padding: 0
                                text: "‹"
                                onClicked: calWin.prevPeriod()
                            }
                            Controls.ToolButton {
                                implicitWidth: 22; implicitHeight: 22; padding: 0
                                text: "›"
                                onClicked: calWin.nextPeriod()
                            }
                        }

                        GridLayout {
                            Layout.fillWidth: true
                            columns: 7
                            columnSpacing: 2
                            rowSpacing: 4

                            Repeater {
                                model: ["S", "M", "T", "W", "T", "F", "S"]
                                delegate: Controls.Label {
                                    Layout.fillWidth: true
                                    horizontalAlignment: Text.AlignHCenter
                                    text: modelData
                                    font.pointSize: Theme.smallFont.pointSize - 1
                                    color: Theme.disabledTextColor
                                }
                            }

                            Repeater {
                                model: 42
                                delegate: Item {
                                    readonly property var info: calWin.cellDateForIndex(calWin.viewYear, calWin.viewMonth, index)
                                    readonly property bool isToday: info.year === calWin.todayYear && info.month === calWin.todayMonth && info.day === calWin.todayDay
                                    readonly property bool isSel: info.inMonth && info.day === calWin.selectedDay
                                    Layout.fillWidth: true
                                    implicitHeight: 24

                                    Rectangle {
                                        anchors.centerIn: parent
                                        width: 22
                                        height: 22
                                        radius: 11
                                        color: isToday
                                            ? Theme.highlightColor
                                            : (isSel ? Qt.rgba(Theme.highlightColor.r, Theme.highlightColor.g, Theme.highlightColor.b, 0.25) : "transparent")
                                        Controls.Label {
                                            anchors.centerIn: parent
                                            text: String(info.day)
                                            font.pointSize: Theme.smallFont.pointSize
                                            font.bold: isToday || isSel
                                            color: isToday ? "#ffffff" : (info.inMonth ? Theme.textColor : Theme.disabledTextColor)
                                        }
                                    }

                                    MouseArea {
                                        anchors.fill: parent
                                        onClicked: {
                                            calWin.viewYear = info.year
                                            calWin.viewMonth = info.month
                                            calWin.selectedDay = info.day
                                            if (!info.inMonth) calWin.reloadMonth()
                                        }
                                    }
                                }
                            }
                        }
                    }
                }

                // Calendars Header
                RowLayout {
                    Layout.fillWidth: true
                    Controls.Label {
                        Layout.fillWidth: true
                        text: qsTr("Calendars")
                        color: Theme.disabledTextColor
                        font.bold: true
                        font.pointSize: Theme.smallFont.pointSize
                    }
                    Controls.ToolButton {
                        implicitWidth: 24; implicitHeight: 24; padding: 0
                        text: "↻"
                        onClicked: calendarController.syncAllCalendars()
                        Controls.ToolTip { y: parent.height + 6; delay: 450; visible: parent.hovered && !parent.down; text: qsTr("Sync All Calendars") }
                    }
                    Controls.ToolButton {
                        implicitWidth: 24; implicitHeight: 24; padding: 0
                        text: "+"
                        onClicked: addCalPopup.open()
                        Controls.ToolTip { y: parent.height + 6; delay: 450; visible: parent.hovered && !parent.down; text: qsTr("Add Calendar") }
                    }
                }

                // Calendars List
                ListView {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    clip: true
                    spacing: 6
                    model: calendarController.calendars
                    delegate: Rectangle {
                        width: ListView.view.width
                        implicitHeight: 38
                        radius: 8
                        color: Theme.baseColor
                        border.width: 1
                        border.color: Theme.separatorColor

                        RowLayout {
                            anchors.fill: parent
                            anchors.leftMargin: 10
                            anchors.rightMargin: 8
                            spacing: 8

                            Rectangle {
                                width: 16
                                height: 16
                                radius: 4
                                color: calWin.hiddenCalendarIds[modelData.id] ? "transparent" : (modelData.color || Theme.highlightColor)
                                border.width: 1.5
                                border.color: modelData.color || Theme.highlightColor
                                Controls.Label {
                                    anchors.centerIn: parent
                                    visible: !calWin.hiddenCalendarIds[modelData.id]
                                    text: "✓"
                                    color: "#ffffff"
                                    font.pixelSize: 11
                                    font.bold: true
                                }
                                MouseArea {
                                    anchors.fill: parent
                                    onClicked: calWin.toggleCalendarVisible(modelData.id)
                                }
                            }

                            Controls.Label {
                                Layout.fillWidth: true
                                text: modelData.name
                                color: Theme.textColor
                                elide: Text.ElideRight
                            }

                            Controls.ToolButton {
                                visible: !modelData.is_local
                                implicitWidth: 24; implicitHeight: 24; padding: 0
                                text: "↻"
                                onClicked: calendarController.syncCalendar(modelData.id)
                                Controls.ToolTip { y: parent.height + 6; delay: 450; visible: parent.hovered && !parent.down; text: qsTr("Sync CalDAV") }
                            }
                        }

                        Controls.Menu {
                            id: calContextMenu
                            Controls.MenuItem {
                                text: qsTr("Edit…")
                                onTriggered: {
                                    editCalPopup.targetCalendarId = modelData.id
                                    editCalName.text = modelData.name || ""
                                    editCalPopup.selectedColor = modelData.color || "#3b82f6"
                                    editCalPopup.open()
                                }
                            }
                            Controls.MenuItem {
                                text: qsTr("Export (.ics)…")
                                onTriggered: {
                                    exportCalDialog.targetCalendarId = modelData.id
                                    exportCalDialog.open()
                                }
                            }
                            Controls.MenuSeparator {}
                            Controls.MenuItem {
                                text: qsTr("Delete")
                                onTriggered: {
                                    deleteCalConfirmPopup.targetCalendarId = modelData.id
                                    deleteCalConfirmPopup.targetCalendarName = modelData.name || qsTr("this calendar")
                                    deleteCalConfirmPopup.open()
                                }
                            }
                        }

                        TapHandler {
                            acceptedButtons: Qt.RightButton
                            onTapped: calContextMenu.popup()
                        }
                    }
                }
            }
        }

        Rectangle { visible: calWin.sidebarVisible; Layout.fillHeight: true; width: 1; color: Theme.separatorColor }

        // Center: Top Toolbar + Subheader + Calendar Grid
        ColumnLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 0

            // Top Toolbar: Sidebar button (if hidden) + Segmented View Mode + Search + New Event
            Rectangle {
                Layout.fillWidth: true
                implicitHeight: 48
                color: Theme.baseColor

                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 14
                    anchors.rightMargin: 14
                    spacing: 10

                    Controls.ToolButton {
                        visible: !calWin.sidebarVisible
                        implicitWidth: 28; implicitHeight: 28; padding: 0
                        text: "◧"
                        onClicked: calWin.sidebarVisible = true
                        Controls.ToolTip { y: parent.height + 6; delay: 450; visible: parent.hovered && !parent.down; text: qsTr("Show Sidebar") }
                    }

                    Item { Layout.fillWidth: true }

                    // Segmented Pill: Day | Week | Month | Year
                    Rectangle {
                        radius: 8
                        color: Theme.isDark ? Qt.rgba(1, 1, 1, 0.06) : Qt.rgba(0, 0, 0, 0.05)
                        border.width: 1
                        border.color: Theme.separatorColor
                        implicitWidth: modeRow.implicitWidth + 6
                        implicitHeight: 30

                        RowLayout {
                            id: modeRow
                            anchors.centerIn: parent
                            spacing: 2
                            Repeater {
                                model: [
                                    { key: "day", label: qsTr("Day") },
                                    { key: "week", label: qsTr("Week") },
                                    { key: "month", label: qsTr("Month") },
                                    { key: "year", label: qsTr("Year") }
                                ]
                                delegate: Rectangle {
                                    readonly property bool active: calWin.viewMode === modelData.key
                                    radius: 6
                                    implicitWidth: modeLbl.implicitWidth + 22
                                    implicitHeight: 24
                                    color: active ? (Theme.isDark ? Qt.rgba(1, 1, 1, 0.16) : Theme.baseColor) : "transparent"
                                    Controls.Label {
                                        id: modeLbl
                                        anchors.centerIn: parent
                                        text: modelData.label
                                        font.bold: active
                                        color: active ? Theme.textColor : Theme.disabledTextColor
                                    }
                                    MouseArea {
                                        anchors.fill: parent
                                        cursorShape: Qt.PointingHandCursor
                                        onClicked: calWin.viewMode = modelData.key
                                    }
                                }
                            }
                        }
                    }

                    Item { Layout.fillWidth: true }

                    // Search Events Pill
                    Rectangle {
                        implicitWidth: 190
                        implicitHeight: 30
                        radius: 15
                        color: Theme.isDark ? Qt.rgba(1, 1, 1, 0.06) : Qt.rgba(0, 0, 0, 0.05)
                        border.width: 1
                        border.color: searchEvField.activeFocus ? Theme.highlightColor : Theme.separatorColor

                        RowLayout {
                            anchors.fill: parent
                            anchors.leftMargin: 10
                            anchors.rightMargin: 8
                            spacing: 6
                            Controls.Label { text: "⌕"; color: Theme.disabledTextColor; font.pixelSize: 13 }
                            Controls.TextField {
                                id: searchEvField
                                Layout.fillWidth: true
                                padding: 0
                                background: Item {}
                                placeholderText: qsTr("Search events")
                                color: Theme.textColor
                                placeholderTextColor: Theme.disabledTextColor
                                onTextChanged: calWin.searchQuery = text
                            }
                        }
                    }

                    Controls.Button {
                        text: qsTr("+ Event")
                        onClicked: newEventPopup.open()
                    }
                }
            }

            // Month & Year Title + < Today > Controls
            Rectangle {
                Layout.fillWidth: true
                implicitHeight: 46
                color: Theme.baseColor

                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 16
                    anchors.rightMargin: 16
                    spacing: 6

                    Controls.Label {
                        text: new Date(calWin.viewYear, calWin.viewMonth, 1).toLocaleDateString(Qt.locale(), "MMMM")
                        font.bold: true
                        font.pixelSize: 24
                        color: Theme.textColor
                    }
                    Controls.Label {
                        text: String(calWin.viewYear)
                        font.pixelSize: 24
                        color: Theme.disabledTextColor
                    }

                    Item { Layout.fillWidth: true }

                    Rectangle {
                        radius: 14
                        color: Theme.isDark ? Qt.rgba(1, 1, 1, 0.06) : Qt.rgba(0, 0, 0, 0.05)
                        border.width: 1
                        border.color: Theme.separatorColor
                        implicitWidth: navPillRow.implicitWidth + 8
                        implicitHeight: 28

                        RowLayout {
                            id: navPillRow
                            anchors.centerIn: parent
                            spacing: 4
                            Controls.ToolButton {
                                implicitWidth: 26; implicitHeight: 24; padding: 0
                                text: "‹"
                                onClicked: calWin.prevPeriod()
                            }
                            Controls.ToolButton {
                                implicitHeight: 24; leftPadding: 8; rightPadding: 8; topPadding: 0; bottomPadding: 0
                                text: qsTr("Today")
                                onClicked: calWin.goToday()
                            }
                            Controls.ToolButton {
                                implicitWidth: 26; implicitHeight: 24; padding: 0
                                text: "›"
                                onClicked: calWin.nextPeriod()
                            }
                        }
                    }
                }
            }

            // Weekday Header Row (Month / Week view)
            RowLayout {
                visible: calWin.viewMode === "month" || calWin.viewMode === "week"
                Layout.fillWidth: true
                spacing: 0
                Repeater {
                    model: [qsTr("Sun"), qsTr("Mon"), qsTr("Tue"), qsTr("Wed"), qsTr("Thu"), qsTr("Fri"), qsTr("Sat")]
                    delegate: Controls.Label {
                        Layout.fillWidth: true
                        horizontalAlignment: Text.AlignRight
                        rightPadding: 8
                        bottomPadding: 4
                        text: modelData
                        color: Theme.disabledTextColor
                        font.pointSize: Theme.smallFont.pointSize
                    }
                }
            }

            Rectangle { Layout.fillWidth: true; height: 1; color: Theme.separatorColor }

            // Month 6x7 Grid
            GridLayout {
                visible: calWin.viewMode === "month"
                Layout.fillWidth: true
                Layout.fillHeight: true
                columns: 7
                columnSpacing: 0
                rowSpacing: 0

                Repeater {
                    model: 42
                    delegate: Rectangle {
                        readonly property var info: calWin.cellDateForIndex(calWin.viewYear, calWin.viewMonth, index)
                        readonly property var dayEvents: calWin.eventsForDate(info.year, info.month, info.day)
                        readonly property bool isToday: info.year === calWin.todayYear && info.month === calWin.todayMonth && info.day === calWin.todayDay
                        readonly property bool isSelected: info.inMonth && info.day === calWin.selectedDay
                        readonly property string dayLabel: info.day === 1
                            ? new Date(info.year, info.month, 1).toLocaleDateString(Qt.locale(), "MMM d")
                            : String(info.day)

                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        color: isSelected
                            ? Qt.rgba(Theme.highlightColor.r, Theme.highlightColor.g, Theme.highlightColor.b, 0.16)
                            : Theme.baseColor
                        border.width: 0.5
                        border.color: Theme.separatorColor

                        ColumnLayout {
                            anchors.fill: parent
                            anchors.margins: 5
                            spacing: 2

                            RowLayout {
                                Layout.fillWidth: true
                                Item { Layout.fillWidth: true }
                                Rectangle {
                                    width: isToday ? 22 : dayLbl.implicitWidth + 4
                                    height: 22
                                    radius: 11
                                    color: isToday ? Theme.highlightColor : "transparent"
                                    Controls.Label {
                                        id: dayLbl
                                        anchors.centerIn: parent
                                        text: dayLabel
                                        font.bold: isToday || info.day === 1
                                        color: isToday
                                            ? "#ffffff"
                                            : (info.inMonth ? Theme.textColor : Theme.disabledTextColor)
                                    }
                                }
                            }

                            Repeater {
                                model: dayEvents.slice(0, 3)
                                delegate: Rectangle {
                                    Layout.fillWidth: true
                                    implicitHeight: 16
                                    radius: 3
                                    color: modelData.calendar_color || Theme.highlightColor
                                    Controls.Label {
                                        anchors.fill: parent
                                        anchors.leftMargin: 4
                                        anchors.rightMargin: 4
                                        text: modelData.title
                                        color: "#ffffff"
                                        font.pointSize: Theme.smallFont.pointSize - 1
                                        elide: Text.ElideRight
                                        verticalAlignment: Text.AlignVCenter
                                    }
                                }
                            }

                            Controls.Label {
                                visible: dayEvents.length > 3
                                text: qsTr("+%1 more").arg(dayEvents.length - 3)
                                color: Theme.disabledTextColor
                                font.pointSize: Theme.smallFont.pointSize - 1
                            }

                            Item { Layout.fillHeight: true }
                        }

                        MouseArea {
                            anchors.fill: parent
                            onClicked: {
                                calWin.viewYear = info.year
                                calWin.viewMonth = info.month
                                calWin.selectedDay = info.day
                                if (!info.inMonth) calWin.reloadMonth()
                            }
                            onDoubleClicked: {
                                calWin.viewYear = info.year
                                calWin.viewMonth = info.month
                                calWin.selectedDay = info.day
                                newEventPopup.open()
                            }
                        }
                    }
                }
            }

            // Day / Week / Year fallback list view
            ListView {
                visible: calWin.viewMode !== "month"
                Layout.fillWidth: true
                Layout.fillHeight: true
                clip: true
                spacing: 6
                model: calWin.selectedDayEvents
                delegate: Controls.ItemDelegate {
                    width: ListView.view.width
                    text: modelData.title + (modelData.location ? (" — " + modelData.location) : "")
                }
            }
        }

        // Right Events Sidebar: ONLY shown when selected day has events
        Rectangle {
            visible: calWin.selectedDayEvents.length > 0
            Layout.fillHeight: true
            width: 1
            color: Theme.separatorColor
        }

        Rectangle {
            visible: calWin.selectedDayEvents.length > 0
            Layout.preferredWidth: 270
            Layout.fillHeight: true
            color: Theme.alternateBackgroundColor

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 12
                spacing: 8

                Controls.Label {
                    text: new Date(calWin.viewYear, calWin.viewMonth, calWin.selectedDay).toLocaleDateString(Qt.locale(), "ddd, MMM d")
                    font.bold: true
                    font.pixelSize: 15
                    color: Theme.textColor
                }

                ListView {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    clip: true
                    spacing: 8
                    model: calWin.selectedDayEvents
                    delegate: Rectangle {
                        width: ListView.view.width
                        implicitHeight: evCol.implicitHeight + 12
                        radius: 8
                        color: Theme.baseColor
                        border.width: 1
                        border.color: Theme.separatorColor

                        ColumnLayout {
                            id: evCol
                            anchors {
                                left: parent.left; right: parent.right; top: parent.top
                                margins: 8
                            }
                            spacing: 2
                            RowLayout {
                                Layout.fillWidth: true
                                Controls.Label {
                                    Layout.fillWidth: true
                                    text: modelData.title
                                    font.bold: true
                                    wrapMode: Text.WordWrap
                                    color: Theme.textColor
                                }
                                Controls.ToolButton {
                                    text: "×"
                                    onClicked: calendarController.deleteEvent(modelData.id)
                                }
                            }
                            Controls.Label {
                                text: modelData.all_day
                                    ? qsTr("All day")
                                    : (new Date(modelData.start_ts * 1000).toLocaleTimeString(Qt.locale(), "h:mm AP")
                                       + " – "
                                       + new Date(modelData.end_ts * 1000).toLocaleTimeString(Qt.locale(), "h:mm AP"))
                                color: Theme.disabledTextColor
                                font.pointSize: Theme.smallFont.pointSize
                            }
                            Controls.Label {
                                visible: (modelData.location || "").length > 0
                                text: modelData.location || ""
                                color: Theme.disabledTextColor
                                font.pointSize: Theme.smallFont.pointSize
                                wrapMode: Text.WordWrap
                            }
                            Controls.Label {
                                visible: (modelData.rsvp_status || "").length > 0
                                text: qsTr("RSVP: %1").arg(modelData.rsvp_status)
                                color: Theme.highlightColor
                                font.pointSize: Theme.smallFont.pointSize
                            }
                        }
                    }
                }
            }
        }
    }

    Controls.Popup {
        id: newEventPopup
        modal: true
        anchors.centerIn: Controls.Overlay.overlay
        width: 440
        padding: 20

        background: Rectangle {
            radius: 12
            color: Theme.baseColor
            border.width: 1
            border.color: Theme.separatorColor
        }

        contentItem: ColumnLayout {
            spacing: 12

            RowLayout {
                Layout.fillWidth: true
                Controls.Label {
                    Layout.fillWidth: true
                    text: qsTr("New Event — %1").arg(new Date(calWin.viewYear, calWin.viewMonth, calWin.selectedDay).toLocaleDateString(Qt.locale(), "ddd, MMM d"))
                    font.bold: true
                    font.pixelSize: 16
                    color: Theme.textColor
                }
            }

            Controls.TextField {
                id: evTitle
                Layout.fillWidth: true
                placeholderText: qsTr("Event title")
            }

            Controls.TextField {
                id: evLocation
                Layout.fillWidth: true
                placeholderText: qsTr("Location or video call link (optional)")
            }

            GridLayout {
                Layout.fillWidth: true
                columns: 2
                columnSpacing: 12
                rowSpacing: 8

                Controls.Label { text: qsTr("All-day:"); color: Theme.disabledTextColor }
                Controls.Switch {
                    id: evAllDay
                    checked: false
                }

                Controls.Label { visible: !evAllDay.checked; text: qsTr("Start time:"); color: Theme.disabledTextColor }
                RowLayout {
                    visible: !evAllDay.checked
                    spacing: 6
                    Controls.SpinBox { id: evHour; from: 0; to: 23; value: 9 }
                    Controls.Label { text: ":" }
                    Controls.SpinBox { id: evMin; from: 0; to: 55; stepSize: 15; value: 0 }
                }

                Controls.Label { visible: !evAllDay.checked; text: qsTr("Duration (min):"); color: Theme.disabledTextColor }
                Controls.ComboBox {
                    visible: !evAllDay.checked
                    id: evDurationCombo
                    Layout.fillWidth: true
                    readonly property var mins: [30, 60, 90, 120]
                    model: [qsTr("30 minutes"), qsTr("1 hour"), qsTr("1.5 hours"), qsTr("2 hours")]
                    currentIndex: 1
                }

                Controls.Label { text: qsTr("Reminder:"); color: Theme.disabledTextColor }
                Controls.ComboBox {
                    id: evReminderCombo
                    Layout.fillWidth: true
                    readonly property var mins: [-1, 0, 5, 15, 30, 60]
                    model: [qsTr("None"), qsTr("At time of event"), qsTr("5 minutes before"), qsTr("15 minutes before"), qsTr("30 minutes before"), qsTr("1 hour before")]
                    currentIndex: 3
                }
            }

            Controls.TextArea {
                id: evDesc
                Layout.fillWidth: true
                implicitHeight: 64
                placeholderText: qsTr("Notes (optional)")
                wrapMode: TextEdit.Wrap
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: 8
                Item { Layout.fillWidth: true }
                Controls.Button {
                    text: qsTr("Cancel")
                    onClicked: newEventPopup.close()
                }
                Controls.Button {
                    text: qsTr("Add Event")
                    highlighted: true
                    palette.buttonText: Theme.highlightedTextColor
                    palette.brightText: Theme.highlightedTextColor
                    enabled: evTitle.text.trim().length > 0
                    contentItem: Controls.Label {
                        text: parent.text
                        font: parent.font
                        color: Theme.highlightedTextColor
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                        elide: Text.ElideRight
                    }
                    onClicked: {
                        const startTs = evAllDay.checked
                            ? Math.floor(new Date(calWin.viewYear, calWin.viewMonth, calWin.selectedDay, 0, 0, 0).getTime() / 1000)
                            : Math.floor(new Date(calWin.viewYear, calWin.viewMonth, calWin.selectedDay, evHour.value, evMin.value, 0).getTime() / 1000)
                        const endTs = evAllDay.checked
                            ? (startTs + 86400)
                            : (startTs + evDurationCombo.mins[evDurationCombo.currentIndex] * 60)
                        const remMins = evReminderCombo.mins[evReminderCombo.currentIndex]
                        const calId = calendarController.calendars.length > 0 ? calendarController.calendars[0].id : 0
                        calendarController.createEvent(calId, evTitle.text, evDesc.text, evLocation.text, startTs, endTs, evAllDay.checked, remMins)
                        evTitle.text = ""
                        evLocation.text = ""
                        evDesc.text = ""
                        newEventPopup.close()
                    }
                }
            }
        }
    }

    Controls.Popup {
        id: addCalPopup
        modal: true
        anchors.centerIn: Controls.Overlay.overlay
        width: 440
        padding: 20

        background: Rectangle {
            radius: 12
            color: Theme.baseColor
            border.width: 1
            border.color: Theme.separatorColor
        }

        Connections {
            target: calendarController
            function onGoogleCalendarConnected(cals, evs) {
                addCalPopup.close()
            }
        }

        contentItem: ColumnLayout {
            spacing: 12
            Controls.Label {
                text: qsTr("Add Calendar Account")
                font.bold: true
                font.pixelSize: 16
                color: Theme.textColor
            }
            Controls.ComboBox {
                id: calProviderCombo
                Layout.fillWidth: true
                readonly property var keys: ["local", "google", "fastmail", "icloud", "nextcloud", "caldav"]
                model: [
                    qsTr("Local Calendar"),
                    qsTr("Google Calendar (OAuth2)"),
                    qsTr("Fastmail (CalDAV)"),
                    qsTr("iCloud (CalDAV)"),
                    qsTr("Nextcloud / OwnCloud (CalDAV)"),
                    qsTr("Custom CalDAV")
                ]
                onActivated: (idx) => {
                    const k = keys[idx]
                    if (k === "fastmail") {
                        calName.text = "Fastmail"
                        calUrl.text = "https://caldav.fastmail.com/dav/calendars/user/"
                    } else if (k === "icloud") {
                        calName.text = "iCloud"
                        calUrl.text = "https://caldav.icloud.com/"
                    } else if (k === "nextcloud") {
                        calName.text = "Nextcloud"
                        calUrl.text = "https://cloud.example.com/remote.php/dav/calendars/"
                    } else if (k === "caldav") {
                        calName.text = ""
                        calUrl.text = "https://"
                    } else {
                        calUrl.text = ""
                    }
                }
            }

            // Google Calendar OAuth2 UI
            Controls.TextField {
                id: gcalEmail
                visible: calProviderCombo.keys[calProviderCombo.currentIndex] === "google"
                Layout.fillWidth: true
                placeholderText: qsTr("Google email (e.g. you@gmail.com)")
            }
            Controls.Label {
                visible: calProviderCombo.keys[calProviderCombo.currentIndex] === "google"
                Layout.fillWidth: true
                text: qsTr("Clicking 'Sign in with Google' opens your browser to grant calendar access.")
                color: Theme.disabledTextColor
                wrapMode: Text.WordWrap
                font.pointSize: Theme.smallFont.pointSize
            }

            // Local & CalDAV UI
            Controls.TextField {
                id: calName
                visible: calProviderCombo.keys[calProviderCombo.currentIndex] !== "google"
                Layout.fillWidth: true
                placeholderText: qsTr("Calendar name")
            }
            Controls.TextField {
                id: calUrl
                visible: calProviderCombo.keys[calProviderCombo.currentIndex] !== "local" && calProviderCombo.keys[calProviderCombo.currentIndex] !== "google"
                Layout.fillWidth: true
                placeholderText: qsTr("CalDAV URL")
            }
            Controls.TextField {
                id: calUser
                visible: calProviderCombo.keys[calProviderCombo.currentIndex] !== "local" && calProviderCombo.keys[calProviderCombo.currentIndex] !== "google"
                Layout.fillWidth: true
                placeholderText: qsTr("Username / Email")
            }
            Controls.TextField {
                id: calPass
                visible: calProviderCombo.keys[calProviderCombo.currentIndex] !== "local" && calProviderCombo.keys[calProviderCombo.currentIndex] !== "google"
                Layout.fillWidth: true
                echoMode: TextInput.Password
                placeholderText: qsTr("Password / App-Specific Password")
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: 8
                Item { Layout.fillWidth: true }
                Controls.Button { text: qsTr("Cancel"); onClicked: addCalPopup.close() }
                Controls.Button {
                    visible: calProviderCombo.keys[calProviderCombo.currentIndex] === "google"
                    text: qsTr("Sign in with Google")
                    highlighted: true
                    palette.buttonText: Theme.highlightedTextColor
                    palette.brightText: Theme.highlightedTextColor
                    enabled: gcalEmail.text.trim().length > 0
                    contentItem: Controls.Label {
                        text: parent.text
                        font: parent.font
                        color: Theme.highlightedTextColor
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                        elide: Text.ElideRight
                    }
                    onClicked: calendarController.startGoogleOAuth(gcalEmail.text.trim())
                }
                Controls.Button {
                    visible: calProviderCombo.keys[calProviderCombo.currentIndex] !== "google"
                    text: qsTr("Add")
                    highlighted: true
                    palette.buttonText: Theme.highlightedTextColor
                    palette.brightText: Theme.highlightedTextColor
                    enabled: calName.text.trim().length > 0
                    contentItem: Controls.Label {
                        text: parent.text
                        font: parent.font
                        color: Theme.highlightedTextColor
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                        elide: Text.ElideRight
                    }
                    onClicked: {
                        const url = calProviderCombo.keys[calProviderCombo.currentIndex] === "local" ? "" : calUrl.text
                        calendarController.createCalendar(calName.text, "#3b82f6", url, calUser.text, calPass.text)
                        calName.text = ""
                        calUrl.text = ""
                        calUser.text = ""
                        calPass.text = ""
                        addCalPopup.close()
                    }
                }
            }
        }
    }

    Controls.Dialog {
        id: aboutCalDialog
        modal: true
        anchors.centerIn: Controls.Overlay.overlay
        width: 310
        height: 330
        padding: 0
        header: null
        footer: null
        standardButtons: Controls.Dialog.NoButton

        background: Rectangle {
            radius: 14
            color: Theme.baseColor
            border.width: 1
            border.color: Theme.separatorColor
        }

        contentItem: Item {
            anchors.fill: parent

            Controls.ToolButton {
                id: aboutCloseBtn
                anchors {
                    top: parent.top
                    left: parent.left
                    topMargin: 12
                    leftMargin: 12
                }
                width: 24
                height: 24
                padding: 0
                onClicked: aboutCalDialog.close()

                background: Rectangle {
                    radius: 12
                    color: aboutCloseBtn.hovered
                        ? (Theme.isDark ? Qt.rgba(1, 1, 1, 0.18) : Qt.rgba(0, 0, 0, 0.14))
                        : (Theme.isDark ? Qt.rgba(1, 1, 1, 0.10) : Qt.rgba(0, 0, 0, 0.08))
                    border.width: 1
                    border.color: Theme.separatorColor
                }

                contentItem: Controls.Label {
                    text: "×"
                    color: Theme.textColor
                    font.pixelSize: 15
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }
            }

            ColumnLayout {
                anchors.centerIn: parent
                width: parent.width - 48
                spacing: 12

                Image {
                    Layout.alignment: Qt.AlignHCenter
                    Layout.preferredWidth: 92
                    Layout.preferredHeight: 92
                    sourceSize.width: 184
                    sourceSize.height: 184
                    source: "image://todayicon/calendar"
                    cache: false
                    fillMode: Image.PreserveAspectFit
                }

                Controls.Label {
                    Layout.alignment: Qt.AlignHCenter
                    Layout.topMargin: 4
                    text: qsTr("Calendar")
                    color: Theme.textColor
                    font.bold: true
                    font.pixelSize: 22
                }

                Controls.Label {
                    Layout.fillWidth: true
                    text: qsTr("Independent Qt calendar app backed by pelliper-daemon.")
                    color: Theme.disabledTextColor
                    horizontalAlignment: Text.AlignHCenter
                    wrapMode: Text.WordWrap
                    font.pixelSize: 13
                }

                Controls.Label {
                    Layout.alignment: Qt.AlignHCenter
                    Layout.topMargin: 6
                    text: "https://github.com/kumararajakt/Pelliper"
                    color: Theme.linkColor
                    font.underline: true
                    font.pixelSize: 14

                    MouseArea {
                        anchors.fill: parent
                        cursorShape: Qt.PointingHandCursor
                        onClicked: Qt.openUrlExternally("https://github.com/kumararajakt/Pelliper")
                    }
                }
            }
        }
    }

    Controls.Popup {
        id: editCalPopup
        modal: true
        anchors.centerIn: Controls.Overlay.overlay
        width: 380
        padding: 20

        property double targetCalendarId: 0
        property string selectedColor: "#3b82f6"

        background: Rectangle {
            radius: 12
            color: Theme.baseColor
            border.width: 1
            border.color: Theme.separatorColor
        }

        contentItem: ColumnLayout {
            spacing: 12
            Controls.Label {
                text: qsTr("Edit Calendar")
                font.bold: true
                font.pixelSize: 16
                color: Theme.textColor
            }
            Controls.TextField {
                id: editCalName
                Layout.fillWidth: true
                placeholderText: qsTr("Calendar name")
            }
            Controls.Label {
                text: qsTr("Color")
                color: Theme.disabledTextColor
                font.pointSize: Theme.smallFont.pointSize
            }
            RowLayout {
                Layout.fillWidth: true
                spacing: 8
                Repeater {
                    model: ["#3b82f6", "#10b981", "#f59e0b", "#ef4444", "#8b5cf6", "#ec4899", "#06b6d4", "#64748b"]
                    delegate: Rectangle {
                        width: 24
                        height: 24
                        radius: 12
                        color: modelData
                        border.width: editCalPopup.selectedColor.toLowerCase() === modelData ? 2.5 : 0
                        border.color: Theme.textColor
                        MouseArea {
                            anchors.fill: parent
                            cursorShape: Qt.PointingHandCursor
                            onClicked: editCalPopup.selectedColor = modelData
                        }
                    }
                }
            }
            RowLayout {
                Layout.fillWidth: true
                spacing: 8
                Item { Layout.fillWidth: true }
                Controls.Button {
                    text: qsTr("Cancel")
                    onClicked: editCalPopup.close()
                }
                Controls.Button {
                    text: qsTr("Save")
                    highlighted: true
                    palette.buttonText: Theme.highlightedTextColor
                    palette.brightText: Theme.highlightedTextColor
                    enabled: editCalName.text.trim().length > 0
                    contentItem: Controls.Label {
                        text: parent.text
                        font: parent.font
                        color: Theme.highlightedTextColor
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                        elide: Text.ElideRight
                    }
                    onClicked: {
                        calendarController.updateCalendar(editCalPopup.targetCalendarId, editCalName.text.trim(), editCalPopup.selectedColor)
                        editCalPopup.close()
                    }
                }
            }
        }
    }

    Controls.Popup {
        id: deleteCalConfirmPopup
        modal: true
        anchors.centerIn: Controls.Overlay.overlay
        width: 360
        padding: 20

        property double targetCalendarId: 0
        property string targetCalendarName: ""

        background: Rectangle {
            radius: 12
            color: Theme.baseColor
            border.width: 1
            border.color: Theme.separatorColor
        }

        contentItem: ColumnLayout {
            spacing: 12
            Controls.Label {
                text: qsTr("Delete Calendar?")
                font.bold: true
                font.pixelSize: 16
                color: Theme.textColor
            }
            Controls.Label {
                Layout.fillWidth: true
                text: qsTr("Delete \"%1\" and all of its local events?").arg(deleteCalConfirmPopup.targetCalendarName)
                color: Theme.disabledTextColor
                wrapMode: Text.WordWrap
            }
            RowLayout {
                Layout.fillWidth: true
                spacing: 8
                Item { Layout.fillWidth: true }
                Controls.Button {
                    text: qsTr("Cancel")
                    onClicked: deleteCalConfirmPopup.close()
                }
                Controls.Button {
                    text: qsTr("Delete")
                    highlighted: true
                    palette.buttonText: Theme.highlightedTextColor
                    palette.brightText: Theme.highlightedTextColor
                    contentItem: Controls.Label {
                        text: parent.text
                        font: parent.font
                        color: Theme.highlightedTextColor
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                        elide: Text.ElideRight
                    }
                    onClicked: {
                        calendarController.deleteCalendar(deleteCalConfirmPopup.targetCalendarId)
                        deleteCalConfirmPopup.close()
                    }
                }
            }
        }
    }

    FileDialog {
        id: exportCalDialog
        property double targetCalendarId: 0
        fileMode: FileDialog.SaveFile
        title: qsTr("Export Calendar")
        nameFilters: ["iCalendar (*.ics)"]
        onAccepted: calendarController.exportCalendar(targetCalendarId, selectedFile)
    }
}
