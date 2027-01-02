import QtQuick
import QtQuick.Controls as Controls
import QtQuick.Layouts
import com.pelliper.app

ColumnLayout {
    id: listPane
    spacing: 0

    property bool showDrawerButton: false
    property double activeFolderId: 0
    property string activeFolderRole: "inbox"
    property double selectedMessageId: 0
    property var selectedIds: []
    property bool selectionMode: selectedIds.length > 0
    property bool selectAllFolderActive: false
    property bool filterUnread: false
    property bool filterRead: false
    property bool filterHasAttachments: false
    property string sortOrder: "newest"
    property var collapsedDateGroups: ({})
    property int folderModelRev: 0
    readonly property bool isCompact: appSettings.rowDensity === "compact"
    readonly property int currentFolderTotal: {
        void(folderModelRev)
        return folderModel.totalCountFor(activeFolderId, activeFolderRole)
    }
    readonly property string currentFolderName: {
        void(folderModelRev)
        return folderModel.folderNameFor(activeFolderId, activeFolderRole)
    }

    function openRow(row) {
        const item = threadListModel.messageAt(row)
        if (!item || !item.messageId) {
            listPane.selectedMessageId = 0
            return
        }
        messageList.currentIndex = row
        listPane.selectedMessageId = item.messageId
        markReadTimer.stop()
        if (item.unread) {
            const delay = appSettings.markReadDelay
            if (delay === "immediately") {
                messageController.toggleRead(item.messageId, true)
                threadListModel.updateFlagsOptimistic(item.messageId, false, item.starred)
            } else if (delay === "2s" || delay === "5s") {
                markReadTimer.pendingMessageId = item.messageId
                markReadTimer.pendingStarred = item.starred
                markReadTimer.interval = (delay === "5s") ? 5000 : 2000
                markReadTimer.restart()
            }
        }
        listPane.messageSelected(item.accountId, item.messageId, item.senderName, item.subject, item.snippet)
    }

    Connections {
        target: folderModel
        function onModelReset() {
            listPane.folderModelRev += 1
        }
    }
    signal openDrawerRequested()
    signal messageSelected(var accountId, var messageId, string senderName, string subject, string snippet)

    function toggleDateGroup(grp) {
        const next = Object.assign({}, collapsedDateGroups)
        next[grp] = !next[grp]
        collapsedDateGroups = next
    }

    function openInNewWindow(accId, msgId) {
        let comp = Qt.createComponent("com.pelliper.app", "MessageWindow")
        if (comp.status !== Component.Ready) {
            comp = Qt.createComponent("../windows/MessageWindow.qml")
        }
        if (comp.status === Component.Ready) {
            comp.createObject(listPane, { "accountId": accId, "messageId": msgId })
        }
    }

    function accountColor(accId) {
        const palette = ["#3b82f6", "#10b981", "#f59e0b", "#ef4444", "#8b5cf6", "#ec4899"]
        return palette[Math.abs(Number(accId) || 0) % palette.length]
    }

    function toggleSelection(msgId) {
        selectAllFolderActive = false
        const next = selectedIds.slice()
        const idx = next.indexOf(msgId)
        if (idx >= 0) next.splice(idx, 1)
        else next.push(msgId)
        selectedIds = next
    }

    function clearSelection() {
        selectAllFolderActive = false
        selectedIds = []
    }

    function selectAll(filterMode) {
        selectAllFolderActive = false
        const next = []
        const mode = filterMode || "all"
        for (let i = 0; i < threadListModel.rowCount(); ++i) {
            const idx = threadListModel.index(i, 0)
            const mid = threadListModel.data(idx, 257) // MessageIdRole
            const unread = threadListModel.data(idx, 265) // UnreadRole
            const starred = threadListModel.data(idx, 266) // StarredRole
            if (mode === "all" || (mode === "unread" && unread) || (mode === "starred" && starred)) {
                next.push(mid)
            }
        }
        selectedIds = next
    }

    function listIconSvg(name, colorStr) {
        const c = encodeURIComponent(colorStr.toString())
        let path = ""
        if (name === "check") {
            path = "<path d='M3.5 8.5l3 3 6-6.5' fill='none' stroke='" + c + "' stroke-width='1.8' stroke-linecap='round' stroke-linejoin='round'/>"
        } else if (name === "read") {
            path = "<path d='M2.5 6.2L8 2.8l5.5 3.4V12A1.5 1.5 0 0 1 12 13.5H4A1.5 1.5 0 0 1 2.5 12V6.2zm0 .3L8 10l5.5-3.5' fill='none' stroke='" + c + "' stroke-width='1.3' stroke-linecap='round' stroke-linejoin='round'/>"
        } else if (name === "delete") {
            path = "<path d='M3.5 4.5h9M6 4.5V3h4v1.5M4.5 4.5l.7 8.5h5.6l.7-8.5M6.8 7v4M9.2 7v4' fill='none' stroke='" + c + "' stroke-width='1.3' stroke-linecap='round' stroke-linejoin='round'/>"
        } else if (name === "archive") {
            path = "<path d='M2.5 3.5h11v2.5h-11V3.5zm1 2.5v6.5h9V6M6.5 8.5h3' fill='none' stroke='" + c + "' stroke-width='1.3' stroke-linecap='round' stroke-linejoin='round'/>"
        } else if (name === "star") {
            path = "<path d='M8 2.2l1.7 3.5 3.8.5-2.7 2.7.6 3.8L8 10.9l-3.4 1.8.6-3.8-2.7-2.7 3.8-.5z' fill='none' stroke='" + c + "' stroke-width='1.3' stroke-linejoin='round'/>"
        } else if (name === "close") {
            path = "<path d='M4 4l8 8M12 4l-8 8' fill='none' stroke='" + c + "' stroke-width='1.4' stroke-linecap='round'/>"
        } else if (name === "filter") {
            path = "<path d='M2.5 4h11M4.5 8h7M6.5 12h3' fill='none' stroke='" + c + "' stroke-width='1.4' stroke-linecap='round'/>"
        } else if (name === "sort-desc") {
            path = "<path d='M3 4h5M3 7.5h4M3 11h3M11.5 3.5v9M9.5 10.5l2 2 2-2' fill='none' stroke='" + c + "' stroke-width='1.3' stroke-linecap='round' stroke-linejoin='round'/>"
        } else if (name === "sort-asc") {
            path = "<path d='M3 4h5M3 7.5h4M3 11h3M11.5 12.5v-9M9.5 5.5l2-2 2 2' fill='none' stroke='" + c + "' stroke-width='1.3' stroke-linecap='round' stroke-linejoin='round'/>"
        } else if (name === "attachment") {
            path = "<path d='M11.5 4.8l-5.2 5.2a1.8 1.8 0 0 1-2.5-2.5l5.8-5.8a2.8 2.8 0 0 1 4 4L7.4 11.9a3.8 3.8 0 0 1-5.4-5.4l4.8-4.8' fill='none' stroke='" + c + "' stroke-width='1.3' stroke-linecap='round' stroke-linejoin='round'/>"
        }
        return "data:image/svg+xml;utf8,<svg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 16 16'>" + path + "</svg>"
    }

    function effectiveQuery() {
        const parts = []
        const raw = searchField.text.trim()
        if (raw.length > 0) parts.push(raw)
        if (filterUnread) parts.push("is:unread")
        else if (filterRead) parts.push("is:read")
        if (filterHasAttachments) parts.push("has:attachment")
        return parts.join(" ")
    }

    function applyFilter() {
        messageList.resetScrollOnNextReset = true
        threadListModel.search(effectiveQuery(), listPane.activeFolderId, false, listPane.activeFolderRole)
    }

    function focusSearch() {
        searchField.forceActiveFocus()
    }

    function searchFor(query) {
        searchField.text = query
        searchDebounce.stop()
        serverSearchDebounce.stop()
        messageList.resetScrollOnNextReset = true
        threadListModel.search(query, listPane.activeFolderId, false, listPane.activeFolderRole)
    }

    function avatarInitials(name) {
        const cleaned = (name || "?").replace(/["<>]/g, "").trim()
        if (cleaned.length === 0) return "?"
        const parts = cleaned.split(/\s+/).filter(p => p.length > 0)
        if (parts.length >= 2) {
            return (parts[0][0] + parts[1][0]).toUpperCase()
        }
        return cleaned[0].toUpperCase()
    }

    function avatarColor(name) {
        const s = name || ""
        let hash = 0
        for (let i = 0; i < s.length; ++i) {
            hash = ((hash << 5) - hash) + s.charCodeAt(i)
            hash |= 0
        }
        const hue = (Math.abs(hash) % 360) / 360.0
        return Qt.hsla(hue, 0.55, 0.42, 1.0)
    }

    readonly property var searchOperators: [
        { op: "from:", hint: qsTr("an email address") },
        { op: "to:", hint: qsTr("an email address") },
        { op: "in:", hint: qsTr("folder or label") },
        { op: "before:", hint: qsTr("date received or range") },
        { op: "since:", hint: qsTr("date received or range") },
        { op: "is:", hint: qsTr("unread, starred") },
        { op: "has:", hint: qsTr("attachment") },
        { op: "subject:", hint: qsTr("an email subject") }
    ]

    Timer {
        id: markReadTimer
        property double pendingMessageId: 0
        property bool pendingStarred: false
        onTriggered: {
            if (pendingMessageId > 0 && listPane.selectedMessageId === pendingMessageId) {
                messageController.toggleRead(pendingMessageId, true)
                threadListModel.updateFlagsOptimistic(pendingMessageId, false, pendingStarred)
            }
            pendingMessageId = 0
        }
    }

    onActiveFolderIdChanged: {
        markReadTimer.stop()
        messageList.resetScrollOnNextReset = true
    }
    onActiveFolderRoleChanged: messageList.resetScrollOnNextReset = true

    Timer {
        id: searchDebounce
        interval: 150
        onTriggered: {
            messageList.resetScrollOnNextReset = true
            threadListModel.search(listPane.effectiveQuery(), listPane.activeFolderId, false, listPane.activeFolderRole)
        }
    }

    Timer {
        id: serverSearchDebounce
        interval: 450
        onTriggered: {
            if (searchField.text.trim().length > 0) {
                threadListModel.search(listPane.effectiveQuery(), listPane.activeFolderId, true, listPane.activeFolderRole)
            }
        }
    }

    Timer {
        id: prefetchDebounce
        interval: 200
        onTriggered: {
            if (messageList.count > 0) {
                const firstIdx = Math.max(0, messageList.indexAt(0, messageList.contentY))
                const lastIdx = Math.max(firstIdx, messageList.indexAt(0, messageList.contentY + messageList.height))
                threadListModel.prefetchRange(firstIdx, lastIdx)
            }
        }
    }

    Rectangle {
        id: searchHeader
        Layout.fillWidth: true
        implicitHeight: searchHeaderRow.implicitHeight + Theme.largeSpacing * 2
        color: Theme.baseColor

        RowLayout {
            id: searchHeaderRow
            anchors {
                left: parent.left
                right: parent.right
                verticalCenter: parent.verticalCenter
                leftMargin: Theme.largeSpacing
                rightMargin: Theme.largeSpacing
            }
            spacing: Theme.smallSpacing

            Controls.ToolButton {
                visible: listPane.showDrawerButton
                icon.name: "application-menu"
                onClicked: listPane.openDrawerRequested()
                ActionToolTip { text: qsTr("Folders") }
            }

            Controls.ToolButton {
                visible: !listPane.showDrawerButton
                implicitWidth: 28
                implicitHeight: 28
                padding: 0
                text: appSettings.sidebarCollapsed ? "▸" : "◂"
                onClicked: appSettings.sidebarCollapsed = !appSettings.sidebarCollapsed
                ActionToolTip { text: appSettings.sidebarCollapsed ? qsTr("Show Folders") : qsTr("Hide Folders") }
            }

            Rectangle {
                id: searchBox
                Layout.fillWidth: true
                implicitHeight: 34
                radius: 8
                color: Theme.isDark ? Qt.rgba(1, 1, 1, 0.06) : Qt.rgba(0, 0, 0, 0.05)
                border.width: 1
                border.color: searchField.activeFocus ? Theme.highlightColor : Theme.separatorColor

                RowLayout {
                    anchors {
                        fill: parent
                        leftMargin: 10
                        rightMargin: 6
                    }
                    spacing: 8

                    Image {
                        Layout.preferredWidth: 14
                        Layout.preferredHeight: 14
                        sourceSize.width: 28
                        sourceSize.height: 28
                        source: {
                            const c = encodeURIComponent(Theme.disabledTextColor.toString())
                            return "data:image/svg+xml;utf8,<svg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 16 16'>"
                                + "<circle cx='7' cy='7' r='4.5' fill='none' stroke='" + c + "' stroke-width='1.4'/>"
                                + "<path d='M10.5 10.5L13.8 13.8' stroke='" + c + "' stroke-width='1.4' stroke-linecap='round'/>"
                                + "</svg>"
                        }
                    }

                    Controls.TextField {
                        id: searchField
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        padding: 0
                        leftPadding: 0
                        rightPadding: 0
                        verticalAlignment: TextInput.AlignVCenter
                        color: Theme.textColor
                        placeholderTextColor: Theme.disabledTextColor
                        placeholderText: qsTr("Search messages")
                        background: Item {}
                        onTextChanged: {
                            searchDebounce.restart()
                            serverSearchDebounce.restart()
                            if (activeFocus) {
                                if (text.length === 0) {
                                    operatorPopup.open()
                                } else {
                                    operatorPopup.close()
                                }
                            }
                        }
                        onActiveFocusChanged: {
                            if (activeFocus && text.length === 0) {
                                operatorPopup.open()
                            } else if (!activeFocus) {
                                operatorPopup.close()
                            }
                        }
                        TapHandler {
                            onTapped: {
                                if (!operatorPopup.opened && (searchField.text.length === 0 || searchField.text.endsWith(" "))) {
                                    operatorPopup.open()
                                }
                            }
                        }
                        Keys.onEscapePressed: {
                            if (text.length > 0) {
                                text = ""
                            } else {
                                operatorPopup.close()
                            }
                        }
                    }

                    Controls.ToolButton {
                        id: clearSearchBtn
                        visible: searchField.text.length > 0
                        implicitWidth: 22
                        implicitHeight: 22
                        padding: 0
                        flat: true
                        contentItem: Controls.Label {
                            text: "×"
                            color: Theme.disabledTextColor
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignVCenter
                            font.pixelSize: 14
                        }
                        onClicked: searchField.text = ""
                    }
                }
            }

            Controls.ToolButton {
                visible: searchField.text.trim().length > 0
                implicitWidth: 28
                implicitHeight: 28
                padding: 0
                text: "★"
                onClicked: appSettings.addSavedSearch(searchField.text.trim(), searchField.text.trim())
                ActionToolTip { text: qsTr("Pin Saved Search") }
            }

            Controls.ToolButton {
                id: syncBtn
                implicitWidth: 28
                implicitHeight: 28
                padding: 0
                onClicked: folderModel.syncNow(0)
                ActionToolTip { text: threadListModel.syncing ? qsTr("Syncing…") : qsTr("Check for New Mail") }
                contentItem: Controls.Label {
                    id: syncIconLabel
                    text: "↻"
                    font.pixelSize: 15
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                    color: Theme.textColor
                    RotationAnimator on rotation {
                        from: 0
                        to: 360
                        duration: 900
                        loops: Animation.Infinite
                        running: threadListModel.syncing
                    }
                }
            }
        }
    }

    Rectangle {
        Layout.fillWidth: true
        height: 1
        color: Theme.separatorColor
    }

    Controls.Popup {
        id: operatorPopup
        x: Theme.largeSpacing
        y: searchHeader.height + 2
        width: listPane.width - Theme.largeSpacing * 2
        padding: 0
        focus: false
        closePolicy: Controls.Popup.CloseOnEscape | Controls.Popup.CloseOnPressOutsideParent

        background: Rectangle {
            radius: 8
            color: Theme.alternateBackgroundColor
            border.width: 1
            border.color: Theme.separatorColor
        }

        contentItem: ListView {
            implicitHeight: Math.min(contentHeight, 260)
            model: listPane.searchOperators
            delegate: Controls.ItemDelegate {
                width: ListView.view.width
                background: Rectangle {
                    color: parent.hovered ? Theme.hoverColor : "transparent"
                }
                contentItem: RowLayout {
                    spacing: Theme.smallSpacing
                    Controls.Label {
                        text: modelData.op
                        color: Theme.linkColor
                        font.bold: true
                    }
                    Controls.Label {
                        Layout.fillWidth: true
                        text: modelData.hint
                        color: Theme.disabledTextColor
                    }
                }
                onClicked: {
                    const prefix = searchField.text.length > 0 && !searchField.text.endsWith(" ") ? " " : ""
                    searchField.text += prefix + modelData.op + " "
                    searchField.forceActiveFocus()
                    operatorPopup.close()
                }
            }
        }
    }

    Controls.Label {
        visible: threadListModel.searchingServer
        Layout.fillWidth: true
        Layout.leftMargin: Theme.smallSpacing
        Layout.topMargin: 2
        text: qsTr("Searching server…")
        font.pointSize: Theme.smallFont.pointSize
        opacity: 0.7
    }

    // Row 2: Select Checkbox Pill + Bulk Actions
    Rectangle {
        Layout.fillWidth: true
        implicitHeight: 42
        color: Theme.baseColor

        RowLayout {
            anchors {
                fill: parent
                leftMargin: Theme.largeSpacing
                rightMargin: Theme.largeSpacing
            }
            spacing: 6

            Rectangle {
                id: selectPill
                implicitWidth: selectPillRow.implicitWidth + 12
                implicitHeight: 28
                radius: 7
                color: Theme.isDark ? Qt.rgba(1, 1, 1, 0.08) : Qt.rgba(0, 0, 0, 0.06)
                border.width: 1
                border.color: listPane.selectionMode ? Theme.highlightColor : Theme.separatorColor

                RowLayout {
                    id: selectPillRow
                    anchors.centerIn: parent
                    spacing: 5

                    Rectangle {
                        width: 17
                        height: 17
                        radius: 4
                        color: listPane.selectionMode ? Theme.highlightColor : "transparent"
                        border.width: listPane.selectionMode ? 0 : 1.5
                        border.color: Theme.disabledTextColor

                        Image {
                            visible: listPane.selectionMode
                            anchors.centerIn: parent
                            width: 11
                            height: 11
                            sourceSize.width: 22
                            sourceSize.height: 22
                            source: listPane.listIconSvg("check", "#ffffff")
                        }

                        MouseArea {
                            anchors.fill: parent
                            cursorShape: Qt.PointingHandCursor
                            onClicked: {
                                if (listPane.selectionMode) {
                                    listPane.clearSelection()
                                } else {
                                    listPane.selectAll("all")
                                }
                            }
                        }
                    }

                    Controls.Label {
                        text: "▾"
                        color: Theme.disabledTextColor
                        font.pixelSize: 11

                        MouseArea {
                            anchors.fill: parent
                            anchors.margins: -4
                            cursorShape: Qt.PointingHandCursor
                            onClicked: selectFilterMenu.popup()
                        }
                    }
                }

                Controls.Menu {
                    id: selectFilterMenu
                    Controls.MenuItem {
                        text: qsTr("Select All")
                        onTriggered: listPane.selectAll("all")
                    }
                    Controls.MenuItem {
                        text: qsTr("Select Unread")
                        onTriggered: listPane.selectAll("unread")
                    }
                    Controls.MenuItem {
                        text: qsTr("Select Starred")
                        onTriggered: listPane.selectAll("starred")
                    }
                    Controls.MenuSeparator {}
                    Controls.MenuItem {
                        text: qsTr("Clear Selection")
                        enabled: listPane.selectionMode
                        onTriggered: listPane.clearSelection()
                    }
                }
            }

            Controls.Label {
                visible: !listPane.selectionMode && listPane.currentFolderName.length > 0
                Layout.fillWidth: true
                Layout.leftMargin: 4
                text: listPane.currentFolderName
                color: Theme.textColor
                font.bold: true
                elide: Text.ElideRight
            }

            Rectangle {
                visible: listPane.selectionMode
                width: 1
                Layout.fillHeight: true
                Layout.topMargin: 9
                Layout.bottomMargin: 9
                color: Theme.separatorColor
            }

            Controls.ToolButton {
                visible: listPane.selectionMode
                implicitWidth: 30
                implicitHeight: 28
                padding: 0
                ActionToolTip { text: qsTr("Mark Read") }
                background: Rectangle { radius: 5; color: parent.hovered ? Theme.hoverColor : "transparent" }
                contentItem: Item {
                    Image {
                        anchors.centerIn: parent; width: 15; height: 15; sourceSize.width: 30; sourceSize.height: 30
                        source: listPane.listIconSvg("read", Theme.textColor)
                    }
                }
                onClicked: {
                    for (const id of listPane.selectedIds) {
                        messageController.toggleRead(id, true)
                    }
                    listPane.clearSelection()
                }
            }

            Rectangle {
                visible: listPane.selectionMode
                width: 1
                Layout.fillHeight: true
                Layout.topMargin: 9
                Layout.bottomMargin: 9
                color: Theme.separatorColor
            }

            Controls.ToolButton {
                visible: listPane.selectionMode
                implicitWidth: 30
                implicitHeight: 28
                padding: 0
                ActionToolTip { text: qsTr("Delete") }
                background: Rectangle { radius: 5; color: parent.hovered ? Theme.hoverColor : "transparent" }
                contentItem: Item {
                    Image {
                        anchors.centerIn: parent; width: 15; height: 15; sourceSize.width: 30; sourceSize.height: 30
                        source: listPane.listIconSvg("delete", Theme.textColor)
                    }
                }
                onClicked: {
                    let removedSelectedRow = -1
                    const ids = listPane.selectedIds.slice()
                    for (const id of ids) {
                        if (id === listPane.selectedMessageId) {
                            removedSelectedRow = Math.max(0, messageList.currentIndex)
                        }
                        messageController.deleteMessage(id)
                        threadListModel.removeMessageOptimistic(id)
                    }
                    listPane.clearSelection()
                    if (removedSelectedRow >= 0) {
                        const nextRow = Math.min(removedSelectedRow, messageList.count - 1)
                        if (nextRow >= 0) {
                            listPane.openRow(nextRow)
                        } else {
                            listPane.selectedMessageId = 0
                        }
                    }
                }
            }

            Controls.ToolButton {
                visible: listPane.selectionMode
                implicitWidth: 30
                implicitHeight: 28
                padding: 0
                ActionToolTip { text: qsTr("Archive") }
                background: Rectangle { radius: 5; color: parent.hovered ? Theme.hoverColor : "transparent" }
                contentItem: Item {
                    Image {
                        anchors.centerIn: parent; width: 15; height: 15; sourceSize.width: 30; sourceSize.height: 30
                        source: listPane.listIconSvg("archive", Theme.textColor)
                    }
                }
                onClicked: {
                    for (const id of listPane.selectedIds) {
                        messageController.archiveMessage(id)
                        threadListModel.removeMessageOptimistic(id)
                    }
                    listPane.clearSelection()
                }
            }

            Controls.ToolButton {
                visible: listPane.selectionMode
                implicitWidth: 30
                implicitHeight: 28
                padding: 0
                ActionToolTip { text: qsTr("Star") }
                background: Rectangle { radius: 5; color: parent.hovered ? Theme.hoverColor : "transparent" }
                contentItem: Item {
                    Image {
                        anchors.centerIn: parent; width: 15; height: 15; sourceSize.width: 30; sourceSize.height: 30
                        source: listPane.listIconSvg("star", Theme.textColor)
                    }
                }
                onClicked: {
                    for (const id of listPane.selectedIds) {
                        messageController.toggleStar(id, true)
                    }
                    listPane.clearSelection()
                }
            }

            Item {
                visible: listPane.selectionMode || listPane.currentFolderName.length === 0
                Layout.fillWidth: true
            }

            // Filter & Sort Pill
            Rectangle {
                id: filterPill
                readonly property bool hasActiveFilter: listPane.filterUnread || listPane.filterRead || listPane.filterHasAttachments || listPane.sortOrder !== "newest"
                implicitWidth: filterPillRow.implicitWidth + 16
                implicitHeight: 28
                radius: 7
                color: filterPopup.opened || hasActiveFilter
                    ? Theme.hoverColor
                    : (filterPillMouse.containsMouse ? Theme.hoverColor : "transparent")
                border.width: 1
                border.color: filterPopup.opened || hasActiveFilter ? Theme.highlightColor : Theme.separatorColor

                RowLayout {
                    id: filterPillRow
                    anchors.centerIn: parent
                    spacing: 5
                    Image {
                        Layout.preferredWidth: 13
                        Layout.preferredHeight: 13
                        sourceSize.width: 26
                        sourceSize.height: 26
                        source: listPane.listIconSvg("filter", filterPill.hasActiveFilter ? Theme.highlightColor : Theme.textColor)
                    }
                    Controls.Label {
                        text: qsTr("Filter")
                        color: filterPill.hasActiveFilter ? Theme.highlightColor : Theme.textColor
                        font.pointSize: Theme.smallFont.pointSize
                        font.bold: filterPill.hasActiveFilter
                    }
                }

                MouseArea {
                    id: filterPillMouse
                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: filterPopup.open()
                }

                Controls.Popup {
                    id: filterPopup
                    x: filterPill.width - width
                    y: filterPill.height + 6
                    width: 220
                    padding: 0
                    closePolicy: Controls.Popup.CloseOnEscape | Controls.Popup.CloseOnPressOutside

                    background: Rectangle {
                        radius: 8
                        color: Theme.alternateBackgroundColor
                        border.width: 1
                        border.color: Theme.separatorColor
                    }

                    contentItem: ColumnLayout {
                        spacing: 0

                        Controls.Label {
                            Layout.leftMargin: 12
                            Layout.topMargin: 10
                            Layout.bottomMargin: 4
                            text: qsTr("Filter")
                            color: Theme.textColor
                            font.bold: true
                        }

                        Controls.ItemDelegate {
                            Layout.fillWidth: true
                            leftPadding: 12
                            rightPadding: 12
                            background: Rectangle { color: parent.hovered ? Theme.hoverColor : "transparent" }
                            contentItem: RowLayout {
                                Controls.Label {
                                    Layout.fillWidth: true
                                    text: qsTr("Unread")
                                    color: Theme.textColor
                                }
                                Image {
                                    visible: listPane.filterUnread
                                    Layout.preferredWidth: 14
                                    Layout.preferredHeight: 14
                                    sourceSize.width: 28
                                    sourceSize.height: 28
                                    source: listPane.listIconSvg("check", Theme.highlightColor)
                                }
                            }
                            onClicked: {
                                listPane.filterUnread = !listPane.filterUnread
                                if (listPane.filterUnread) {
                                    listPane.filterRead = false
                                }
                                filterPopup.close()
                                listPane.applyFilter()
                            }
                        }

                        Controls.ItemDelegate {
                            Layout.fillWidth: true
                            leftPadding: 12
                            rightPadding: 12
                            background: Rectangle { color: parent.hovered ? Theme.hoverColor : "transparent" }
                            contentItem: RowLayout {
                                Controls.Label {
                                    Layout.fillWidth: true
                                    text: qsTr("Read")
                                    color: Theme.textColor
                                }
                                Image {
                                    visible: listPane.filterRead
                                    Layout.preferredWidth: 14
                                    Layout.preferredHeight: 14
                                    sourceSize.width: 28
                                    sourceSize.height: 28
                                    source: listPane.listIconSvg("check", Theme.highlightColor)
                                }
                            }
                            onClicked: {
                                listPane.filterRead = !listPane.filterRead
                                if (listPane.filterRead) {
                                    listPane.filterUnread = false
                                }
                                filterPopup.close()
                                listPane.applyFilter()
                            }
                        }

                        Controls.ItemDelegate {
                            Layout.fillWidth: true
                            leftPadding: 12
                            rightPadding: 12
                            background: Rectangle { color: parent.hovered ? Theme.hoverColor : "transparent" }
                            contentItem: RowLayout {
                                Controls.Label {
                                    Layout.fillWidth: true
                                    text: qsTr("Has attachments")
                                    color: Theme.textColor
                                }
                                Image {
                                    visible: listPane.filterHasAttachments
                                    Layout.preferredWidth: 14
                                    Layout.preferredHeight: 14
                                    sourceSize.width: 28
                                    sourceSize.height: 28
                                    source: listPane.listIconSvg("check", Theme.highlightColor)
                                }
                            }
                            onClicked: {
                                listPane.filterHasAttachments = !listPane.filterHasAttachments
                                filterPopup.close()
                                listPane.applyFilter()
                            }
                        }

                        Rectangle {
                            Layout.fillWidth: true
                            Layout.topMargin: 4
                            Layout.bottomMargin: 4
                            height: 1
                            color: Theme.separatorColor
                        }

                        Controls.Label {
                            Layout.leftMargin: 12
                            Layout.topMargin: 4
                            Layout.bottomMargin: 4
                            text: qsTr("Sort by")
                            color: Theme.textColor
                            font.bold: true
                        }

                        Repeater {
                            model: [
                                { key: "newest", label: qsTr("Newest first"), icon: "sort-desc" },
                                { key: "oldest", label: qsTr("Oldest first"), icon: "sort-asc" },
                                { key: "largest", label: qsTr("Largest first"), icon: "sort-desc" },
                                { key: "smallest", label: qsTr("Smallest first"), icon: "sort-asc" }
                            ]
                            delegate: Controls.ItemDelegate {
                                Layout.fillWidth: true
                                leftPadding: 12
                                rightPadding: 12
                                background: Rectangle { color: parent.hovered ? Theme.hoverColor : "transparent" }
                                contentItem: RowLayout {
                                    spacing: 8
                                    Image {
                                        Layout.preferredWidth: 14
                                        Layout.preferredHeight: 14
                                        sourceSize.width: 28
                                        sourceSize.height: 28
                                        source: listPane.listIconSvg(modelData.icon, Theme.textColor)
                                    }
                                    Controls.Label {
                                        Layout.fillWidth: true
                                        text: modelData.label
                                        color: Theme.textColor
                                    }
                                    Image {
                                        visible: listPane.sortOrder === modelData.key
                                        Layout.preferredWidth: 14
                                        Layout.preferredHeight: 14
                                        sourceSize.width: 28
                                        sourceSize.height: 28
                                        source: listPane.listIconSvg("check", Theme.highlightColor)
                                    }
                                }
                                onClicked: {
                                    listPane.sortOrder = modelData.key
                                    threadListModel.setSortOrder(modelData.key)
                                    filterPopup.close()
                                }
                            }
                        }

                        Item { height: 6 }
                    }
                }
            }
        }
    }

    Rectangle {
        Layout.fillWidth: true
        height: 1
        color: Theme.separatorColor
    }

    // Row 3: Selected Count Banner
    Rectangle {
        visible: listPane.selectionMode
        Layout.fillWidth: true
        implicitHeight: 34
        color: Theme.baseColor

        RowLayout {
            anchors.centerIn: parent
            spacing: 8

            Controls.Label {
                text: listPane.selectAllFolderActive
                    ? qsTr("All %1 messages in %2 selected.").arg(listPane.currentFolderTotal).arg(listPane.currentFolderName)
                    : qsTr("You selected %1 messages.").arg(listPane.selectedIds.length)
                color: Theme.textColor
                font.pointSize: Theme.smallFont.pointSize
                font.bold: true
            }

            Controls.Label {
                visible: !listPane.selectAllFolderActive && listPane.currentFolderTotal > listPane.selectedIds.length
                text: qsTr("Select all %1 in %2").arg(listPane.currentFolderTotal).arg(listPane.currentFolderName)
                color: Theme.linkColor
                font.pointSize: Theme.smallFont.pointSize
                font.underline: true

                MouseArea {
                    anchors.fill: parent
                    cursorShape: Qt.PointingHandCursor
                    onClicked: listPane.selectAllFolderActive = true
                }
            }

            Controls.Label {
                visible: listPane.selectAllFolderActive || listPane.currentFolderTotal <= listPane.selectedIds.length
                text: qsTr("Clear")
                color: Theme.linkColor
                font.pointSize: Theme.smallFont.pointSize
                font.underline: true

                MouseArea {
                    anchors.fill: parent
                    cursorShape: Qt.PointingHandCursor
                    onClicked: listPane.clearSelection()
                }
            }
        }
    }

    Rectangle {
        visible: listPane.selectionMode
        Layout.fillWidth: true
        height: 1
        color: Theme.separatorColor
    }

    Rectangle {
        Layout.fillWidth: true
        Layout.fillHeight: true
        color: Theme.baseColor

        ListView {
            id: messageList
            anchors.fill: parent
            clip: true
            focus: true
            Accessible.role: Accessible.List
            Accessible.name: qsTr("Messages")
            Keys.onUpPressed: decrementCurrentIndex()
            Keys.onDownPressed: incrementCurrentIndex()
            Keys.onPressed: (event) => {
                if (event.key === Qt.Key_Home && count > 0) {
                    currentIndex = 0
                    event.accepted = true
                } else if (event.key === Qt.Key_End && count > 0) {
                    currentIndex = count - 1
                    event.accepted = true
                } else if (event.key === Qt.Key_PageUp && count > 0) {
                    currentIndex = Math.max(0, currentIndex - 10)
                    event.accepted = true
                } else if (event.key === Qt.Key_PageDown && count > 0) {
                    currentIndex = Math.min(count - 1, currentIndex + 10)
                    event.accepted = true
                }
            }
            model: threadListModel
            section.property: appSettings.groupByDate ? "dateGroup" : ""
            section.delegate: Rectangle {
                width: messageList.width
                height: 28
                color: Theme.alternateBackgroundColor
                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 12
                    anchors.rightMargin: 12
                    spacing: 6
                    Image {
                        Layout.preferredWidth: 12
                        Layout.preferredHeight: 12
                        sourceSize.width: 24
                        sourceSize.height: 24
                        fillMode: Image.PreserveAspectFit
                        source: {
                            const c = encodeURIComponent(Theme.disabledTextColor.toString())
                            const path = listPane.collapsedDateGroups[section]
                                ? "<path d='M6 4l4 4-4 4' fill='none' stroke='" + c + "' stroke-width='1.6' stroke-linecap='round' stroke-linejoin='round'/>"
                                : "<path d='M4 6l4 4 4-4' fill='none' stroke='" + c + "' stroke-width='1.6' stroke-linecap='round' stroke-linejoin='round'/>"
                            return "data:image/svg+xml;utf8,<svg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 16 16'>" + path + "</svg>"
                        }
                    }
                    Controls.Label {
                        Layout.fillWidth: true
                        text: section
                        font.bold: true
                        font.pointSize: Theme.smallFont.pointSize
                        color: Theme.disabledTextColor
                    }
                }
                MouseArea {
                    anchors.fill: parent
                    cursorShape: Qt.PointingHandCursor
                    onClicked: listPane.toggleDateGroup(section)
                }
            }
            footer: ColumnLayout {
                width: messageList.width
                spacing: 4
                Controls.Button {
                    visible: searchField.text.trim().length > 0
                    Layout.alignment: Qt.AlignHCenter
                    Layout.topMargin: 8
                    Layout.bottomMargin: 8
                    text: threadListModel.searchingServer ? qsTr("Searching server…") : qsTr("Search further on server")
                    enabled: !threadListModel.searchingServer
                    onClicked: threadListModel.search(listPane.effectiveQuery(), listPane.activeFolderId, true, listPane.activeFolderRole)
                }
                Controls.Button {
                    visible: threadListModel.hasMore && messageList.count > 0 && searchField.text.trim().length === 0
                    Layout.alignment: Qt.AlignHCenter
                    Layout.topMargin: 6
                    Layout.bottomMargin: 10
                    text: qsTr("Load older messages")
                    onClicked: threadListModel.loadMore()
                }
            }
            property real savedContentY: 0
            property bool resetScrollOnNextReset: false
            onContentYChanged: {
                prefetchDebounce.restart()
                if (contentHeight > 0 && contentY + height >= contentHeight - 300) {
                    threadListModel.loadMore()
                }
            }

            Connections {
                target: threadListModel
                function onModelAboutToBeReset() {
                    messageList.savedContentY = messageList.resetScrollOnNextReset ? 0 : messageList.contentY
                }
                function onModelReset() {
                    const targetY = messageList.savedContentY
                    messageList.resetScrollOnNextReset = false
                    if (targetY > 0) {
                        Qt.callLater(function() {
                            const maxY = Math.max(0, messageList.contentHeight - messageList.height)
                            messageList.contentY = Math.min(targetY, maxY)
                        })
                    }
                }
                function onMessageRemovedAt(removedMessageId, row) {
                    if (listPane.selectionMode || removedMessageId !== listPane.selectedMessageId) {
                        return
                    }
                    const nextRow = Math.min(row, messageList.count - 1)
                    if (nextRow >= 0) {
                        listPane.openRow(nextRow)
                    } else {
                        listPane.selectedMessageId = 0
                    }
                }
            }

            Controls.ScrollBar.vertical: Controls.ScrollBar {
                id: messageScrollBar
                policy: Controls.ScrollBar.AsNeeded
            }

            delegate: Controls.ItemDelegate {
                id: msgDelegate
                width: messageList.width
                readonly property bool groupCollapsed: appSettings.groupByDate && !!listPane.collapsedDateGroups[model.dateGroup]
                visible: !groupCollapsed
                implicitHeight: visible ? (msgDelegateCol.implicitHeight + (listPane.isCompact ? 6 : 10)) : 0
                highlighted: listPane.selectedIds.indexOf(model.messageId) >= 0 || model.messageId === listPane.selectedMessageId

                Drag.active: dragArea.drag.active
                Drag.dragType: Drag.Automatic
                Drag.mimeData: { "text/plain": String(model.messageId) }

                Keys.onReturnPressed: listPane.openInNewWindow(model.accountId, model.messageId)
                Keys.onEnterPressed: listPane.openInNewWindow(model.accountId, model.messageId)

                background: Rectangle {
                    color: msgDelegate.highlighted
                        ? Theme.highlightColor
                        : (msgDelegate.hovered ? Theme.hoverColor : "transparent")
                    Rectangle {
                        visible: accountController.accountCount > 1
                        width: 3
                        anchors { left: parent.left; top: parent.top; bottom: parent.bottom; topMargin: 4; bottomMargin: 4 }
                        color: listPane.accountColor(model.accountId)
                    }
                }

                contentItem: Item {}

                ColumnLayout {
                    id: msgDelegateCol
                    anchors {
                        left: parent.left
                        right: parent.right
                        top: parent.top
                        topMargin: 10
                        leftMargin: 12
                        rightMargin: messageScrollBar.visible ? messageScrollBar.width + 12 : 12
                    }
                    spacing: 10

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 12

                        Item {
                            Layout.preferredWidth: listPane.isCompact ? 30 : 40
                            Layout.preferredHeight: listPane.isCompact ? 30 : 40
                            Layout.alignment: Qt.AlignVCenter

                            Rectangle {
                                anchors.fill: parent
                                radius: listPane.isCompact ? 6 : 8
                                visible: avatarImage.status !== Image.Ready
                                color: listPane.avatarColor(model.senderName)

                                Controls.Label {
                                    anchors.centerIn: parent
                                    text: listPane.avatarInitials(model.senderName)
                                    color: "#ffffff"
                                    font.bold: true
                                    font.pointSize: Theme.smallFont.pointSize + 1
                                }
                            }

                            Image {
                                id: avatarImage
                                anchors.fill: parent
                                asynchronous: true
                                cache: true
                                sourceSize.width: 80
                                sourceSize.height: 80
                                visible: status === Image.Ready
                                source: model.senderEmail && model.senderEmail.length > 0
                                    ? ("image://avatar/rect/" + encodeURIComponent(model.senderEmail))
                                    : ""
                            }
                        }

                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 3

                            // Line 1: Sender (bold if unread) + blue unread dot + Right-aligned Timestamp
                            RowLayout {
                                id: line1Row
                                Layout.fillWidth: true
                                spacing: 6

                                Controls.Label {
                                    id: senderLabel
                                    Layout.fillWidth: false
                                    Layout.maximumWidth: Math.max(40, line1Row.width - dateLabel.implicitWidth - (model.unread ? 14 : 0) - 12)
                                    text: model.senderName
                                    color: msgDelegate.highlighted ? Theme.highlightedTextColor : Theme.textColor
                                    font.bold: model.unread
                                    opacity: msgDelegate.highlighted ? 1.0 : (model.unread ? 1.0 : 0.85)
                                    maximumLineCount: 1
                                    elide: Text.ElideRight
                                }
                                Rectangle {
                                    visible: model.unread
                                    width: 7
                                    height: 7
                                    radius: 3.5
                                    Layout.alignment: Qt.AlignVCenter
                                    color: msgDelegate.highlighted
                                        ? Theme.highlightedTextColor
                                        : Theme.highlightColor
                                }
                                Item { Layout.fillWidth: true }
                                Controls.Label {
                                    id: dateLabel
                                    text: model.timestampText
                                    color: msgDelegate.highlighted ? Theme.highlightedTextColor : Theme.textColor
                                    font.bold: model.unread
                                    opacity: msgDelegate.highlighted ? 0.9 : (model.unread ? 0.75 : 0.55)
                                    font.pointSize: Theme.smallFont.pointSize
                                }
                            }

                            // Line 2: Subject + optional attachment icon & thread count badge
                            RowLayout {
                                Layout.fillWidth: true
                                spacing: Theme.smallSpacing
                                Controls.Label {
                                    Layout.fillWidth: true
                                    text: model.subject.length > 0 ? model.subject : qsTr("(No Subject)")
                                    color: msgDelegate.highlighted ? Theme.highlightedTextColor : Theme.textColor
                                    font.bold: model.unread
                                    opacity: msgDelegate.highlighted ? 1.0 : (model.unread ? 1.0 : 0.85)
                                    maximumLineCount: 1
                                    elide: Text.ElideRight
                                }
                                Image {
                                    visible: model.hasAttachments
                                    Layout.preferredWidth: 13
                                    Layout.preferredHeight: 13
                                    Layout.alignment: Qt.AlignVCenter
                                    sourceSize.width: 26
                                    sourceSize.height: 26
                                    source: listPane.listIconSvg(
                                        "attachment",
                                        msgDelegate.highlighted ? Theme.highlightedTextColor : Theme.disabledTextColor
                                    )
                                }
                                Rectangle {
                                    visible: model.threadCount > 1
                                    radius: height / 2
                                    implicitHeight: threadCountLabel.implicitHeight + 2
                                    implicitWidth: Math.max(implicitHeight, threadCountLabel.implicitWidth + 10)
                                    color: msgDelegate.highlighted
                                        ? Qt.rgba(1, 1, 1, 0.25)
                                        : Theme.separatorColor

                                    Controls.Label {
                                        id: threadCountLabel
                                        anchors.centerIn: parent
                                        text: model.threadCount
                                        color: msgDelegate.highlighted ? Theme.highlightedTextColor : Theme.textColor
                                        font.pointSize: Theme.smallFont.pointSize
                                        font.bold: true
                                        opacity: 0.85
                                    }
                                }
                            }

                            // Line 3: Body Preview Snippet (toggleable in Settings, configurable 0-3 lines)
                            Controls.Label {
                                visible: appSettings.showBodyPreview && appSettings.previewLines > 0
                                Layout.fillWidth: true
                                text: model.snippet.replace(/[\r\n]+/g, " ").trim()
                                color: msgDelegate.highlighted ? Theme.highlightedTextColor : Theme.textColor
                                opacity: msgDelegate.highlighted ? 0.85 : 0.65
                                maximumLineCount: Math.max(1, appSettings.previewLines)
                                wrapMode: appSettings.previewLines > 1 ? Text.Wrap : Text.NoWrap
                                elide: Text.ElideRight
                            }
                        }
                    }

                    Rectangle {
                        Layout.fillWidth: true
                        height: 1
                        color: msgDelegate.highlighted ? "transparent" : Theme.separatorColor
                    }
                }

                onClicked: {
                    if (listPane.selectionMode) {
                        listPane.toggleSelection(model.messageId)
                        return
                    }
                    messageList.currentIndex = index
                    listPane.selectedMessageId = model.messageId
                    markReadTimer.stop()
                    if (model.unread) {
                        const delay = appSettings.markReadDelay
                        if (delay === "immediately") {
                            messageController.toggleRead(model.messageId, true)
                            threadListModel.updateFlagsOptimistic(model.messageId, false, model.starred)
                        } else if (delay === "2s" || delay === "5s") {
                            markReadTimer.pendingMessageId = model.messageId
                            markReadTimer.pendingStarred = model.starred
                            markReadTimer.interval = (delay === "5s") ? 5000 : 2000
                            markReadTimer.restart()
                        }
                    }
                    listPane.messageSelected(model.accountId, model.messageId, model.senderName, model.subject, model.snippet)
                }

                onDoubleClicked: {
                    listPane.openInNewWindow(model.accountId, model.messageId)
                }

                MouseArea {
                    id: dragArea
                    anchors.fill: parent
                    acceptedButtons: Qt.LeftButton
                    drag.target: dragDummy
                    drag.threshold: 12
                    propagateComposedEvents: true
                    onPressed: (mouse) => { mouse.accepted = false }
                    Item { id: dragDummy }
                }

                Controls.Menu {
                    id: rowContextMenu
                    Controls.MenuItem {
                        text: qsTr("Open in New Window")
                        onTriggered: listPane.openInNewWindow(model.accountId, model.messageId)
                    }
                    Controls.MenuItem {
                        text: model.unread ? qsTr("Mark as Read") : qsTr("Mark as Unread")
                        onTriggered: {
                            messageController.toggleRead(model.messageId, model.unread)
                            threadListModel.updateFlagsOptimistic(model.messageId, !model.unread, model.starred)
                        }
                    }
                    Controls.MenuItem {
                        text: model.starred ? qsTr("Remove Star") : qsTr("Star")
                        onTriggered: {
                            messageController.toggleStar(model.messageId, !model.starred)
                            threadListModel.updateFlagsOptimistic(model.messageId, model.unread, !model.starred)
                        }
                    }
                    Controls.MenuSeparator {}
                    Controls.MenuItem {
                        text: qsTr("Archive")
                        onTriggered: {
                            messageController.archiveMessage(model.messageId)
                            threadListModel.removeMessageOptimistic(model.messageId)
                        }
                    }
                    Controls.MenuItem {
                        text: qsTr("Delete")
                        onTriggered: {
                            messageController.deleteMessage(model.messageId)
                            threadListModel.removeMessageOptimistic(model.messageId)
                        }
                    }
                    Controls.MenuItem {
                        text: qsTr("Snooze for 1 Hour")
                        onTriggered: {
                            messageController.snoozeMessage(model.messageId, Math.floor(Date.now() / 1000) + 3600)
                            threadListModel.removeMessageOptimistic(model.messageId)
                        }
                    }
                }

                TapHandler {
                    acceptedButtons: Qt.RightButton
                    onTapped: rowContextMenu.popup()
                }
            }
        }

        PlaceholderView {
            anchors.centerIn: parent
            visible: messageList.count === 0
            width: parent.width - Theme.largeSpacing * 2
            text: threadListModel.syncing ? qsTr("Syncing mail…") : qsTr("No Messages")
            explanation: threadListModel.syncing
                ? qsTr("Fetching folders and message headers from server…")
                : (accountController.accountCount === 0
                    ? qsTr("Use File → Add Account… to start syncing.")
                    : qsTr("No messages match this folder or search."))
            iconName: threadListModel.syncing ? "view-refresh" : "mail-receive"
        }
    }
}
