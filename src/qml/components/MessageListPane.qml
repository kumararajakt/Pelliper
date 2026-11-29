import QtQuick
import QtQuick.Controls as Controls
import QtQuick.Layouts
import org.kde.kirigami as Kirigami

ColumnLayout {
    id: listPane
    spacing: 0

    property bool showDrawerButton: false
    property double activeFolderId: 0
    property string activeFolderRole: "inbox"
    property double selectedMessageId: 0
    property var selectedIds: []
    property bool selectionMode: selectedIds.length > 0
    signal openDrawerRequested()
    signal messageSelected(var accountId, var messageId, string senderName, string subject, string snippet)

    function toggleSelection(msgId) {
        const next = selectedIds.slice()
        const idx = next.indexOf(msgId)
        if (idx >= 0) next.splice(idx, 1)
        else next.push(msgId)
        selectedIds = next
    }

    function clearSelection() {
        selectedIds = []
    }

    function focusSearch() {
        searchField.forceActiveFocus()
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
        { op: "from:", hint: i18n("an email address") },
        { op: "to:", hint: i18n("an email address") },
        { op: "in:", hint: i18n("folder or label") },
        { op: "before:", hint: i18n("date received or range") },
        { op: "since:", hint: i18n("date received or range") },
        { op: "is:", hint: i18n("unread, starred") },
        { op: "has:", hint: i18n("attachment") },
        { op: "subject:", hint: i18n("an email subject") }
    ]

    onActiveFolderIdChanged: messageList.resetScrollOnNextReset = true
    onActiveFolderRoleChanged: messageList.resetScrollOnNextReset = true

    Timer {
        id: searchDebounce
        interval: 150
        onTriggered: {
            messageList.resetScrollOnNextReset = true
            threadListModel.search(searchField.text, listPane.activeFolderId, false, listPane.activeFolderRole)
        }
    }

    Timer {
        id: serverSearchDebounce
        interval: 450
        onTriggered: {
            if (searchField.text.trim().length > 0) {
                threadListModel.search(searchField.text, listPane.activeFolderId, true, listPane.activeFolderRole)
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

    Controls.ToolBar {
        Layout.fillWidth: true
        contentItem: RowLayout {
            spacing: Kirigami.Units.smallSpacing
            Controls.ToolButton {
                visible: listPane.showDrawerButton
                icon.name: "application-menu"
                onClicked: listPane.openDrawerRequested()
                Controls.ToolTip.visible: hovered
                Controls.ToolTip.text: i18n("Folders")
            }
            Kirigami.SearchField {
                id: searchField
                Layout.fillWidth: true
                placeholderText: i18n("Search (from:, in:, is:, has:)…")
                onTextChanged: {
                    searchDebounce.restart()
                    serverSearchDebounce.restart()
                }
                onActiveFocusChanged: {
                    if (activeFocus) {
                        operatorPopup.open()
                    }
                }
            }
        }
    }

    Controls.Popup {
        id: operatorPopup
        x: searchField.x
        y: searchField.y + searchField.height + Kirigami.Units.smallSpacing
        width: listPane.width - Kirigami.Units.largeSpacing
        padding: 0
        focus: false
        closePolicy: Controls.Popup.CloseOnEscape | Controls.Popup.CloseOnPressOutsideParent

        contentItem: ListView {
            implicitHeight: Math.min(contentHeight, 260)
            model: listPane.searchOperators
            delegate: Controls.ItemDelegate {
                width: ListView.view.width
                contentItem: RowLayout {
                    spacing: Kirigami.Units.smallSpacing
                    Controls.Label {
                        text: modelData.op
                        color: Kirigami.Theme.linkColor
                        font.bold: true
                    }
                    Controls.Label {
                        Layout.fillWidth: true
                        text: modelData.hint
                        opacity: 0.7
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
        Layout.leftMargin: Kirigami.Units.smallSpacing
        Layout.topMargin: 2
        text: i18n("Searching server…")
        font.pointSize: Kirigami.Theme.smallFont.pointSize
        opacity: 0.7
    }

    Controls.ToolBar {
        visible: listPane.selectionMode
        Layout.fillWidth: true
        RowLayout {
            anchors.fill: parent
            Controls.Label {
                text: i18np("%1 selected", "%1 selected", listPane.selectedIds.length)
                font.bold: true
            }
            Item { Layout.fillWidth: true }
            Controls.ToolButton {
                icon.name: "mail-mark-read"
                Controls.ToolTip.text: i18n("Mark Read")
                onClicked: {
                    for (const id of listPane.selectedIds) {
                        messageController.toggleRead(id, true)
                    }
                    listPane.clearSelection()
                }
            }
            Controls.ToolButton {
                icon.name: "starred-symbolic"
                Controls.ToolTip.text: i18n("Star")
                onClicked: {
                    for (const id of listPane.selectedIds) {
                        messageController.toggleStar(id, true)
                    }
                    listPane.clearSelection()
                }
            }
            Controls.ToolButton {
                icon.name: "folder-archive"
                Controls.ToolTip.text: i18n("Archive")
                onClicked: {
                    for (const id of listPane.selectedIds) {
                        messageController.archiveMessage(id)
                        threadListModel.removeMessageOptimistic(id)
                    }
                    listPane.clearSelection()
                }
            }
            Controls.ToolButton {
                icon.name: "edit-delete"
                Controls.ToolTip.text: i18n("Delete")
                onClicked: {
                    for (const id of listPane.selectedIds) {
                        messageController.deleteMessage(id)
                        threadListModel.removeMessageOptimistic(id)
                    }
                    listPane.clearSelection()
                }
            }
            Controls.ToolButton {
                icon.name: "dialog-cancel"
                onClicked: listPane.clearSelection()
            }
        }
    }

    Item {
        Layout.fillWidth: true
        Layout.fillHeight: true

        ListView {
            id: messageList
            anchors.fill: parent
            clip: true
            model: threadListModel
            property real savedContentY: 0
            property bool resetScrollOnNextReset: false
            onContentYChanged: prefetchDebounce.restart()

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
            }

            Controls.ScrollBar.vertical: Controls.ScrollBar {
                id: messageScrollBar
                policy: Controls.ScrollBar.AsNeeded
            }

            delegate: Controls.ItemDelegate {
                width: messageList.width
                rightPadding: messageScrollBar.visible ? messageScrollBar.width + Kirigami.Units.smallSpacing : Kirigami.Units.smallSpacing
                highlighted: listPane.selectedIds.indexOf(model.messageId) >= 0 || model.messageId === listPane.selectedMessageId

                contentItem: ColumnLayout {
                    spacing: Kirigami.Units.smallSpacing

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: Kirigami.Units.mediumSpacing

                        Item {
                            Layout.preferredWidth: 36
                            Layout.preferredHeight: 36
                            Layout.alignment: Qt.AlignVCenter

                            Rectangle {
                                anchors.fill: parent
                                radius: 18
                                visible: avatarImage.status !== Image.Ready
                                color: listPane.avatarColor(model.senderName)

                                Controls.Label {
                                    anchors.centerIn: parent
                                    text: listPane.avatarInitials(model.senderName)
                                    color: "#ffffff"
                                    font.bold: true
                                    font.pointSize: Kirigami.Theme.smallFont.pointSize + 1
                                }
                            }

                            Image {
                                id: avatarImage
                                anchors.fill: parent
                                asynchronous: true
                                cache: true
                                sourceSize.width: 72
                                sourceSize.height: 72
                                visible: status === Image.Ready
                                source: model.senderEmail && model.senderEmail.length > 0
                                    ? ("image://avatar/" + encodeURIComponent(model.senderEmail))
                                    : ""
                            }
                        }

                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 2

                            // Line 1: Unread dot + Sender (bold if unread) + Right-aligned Timestamp
                            RowLayout {
                                Layout.fillWidth: true
                                spacing: Kirigami.Units.smallSpacing
                                Rectangle {
                                    visible: model.unread
                                    width: 8
                                    height: 8
                                    radius: 4
                                    Layout.alignment: Qt.AlignVCenter
                                    color: highlighted
                                        ? Kirigami.Theme.highlightedTextColor
                                        : Kirigami.Theme.highlightColor
                                }
                                Controls.Label {
                                    Layout.fillWidth: true
                                    text: model.senderName
                                    font.bold: model.unread
                                    opacity: model.unread ? 1.0 : 0.8
                                    maximumLineCount: 1
                                    elide: Text.ElideRight
                                }
                                Controls.Label {
                                    text: model.timestampText
                                    font.bold: model.unread
                                    opacity: model.unread ? 0.9 : 0.6
                                    font.pointSize: Kirigami.Theme.smallFont.pointSize
                                }
                            }

                            // Line 2: Subject + optional thread count badge
                            RowLayout {
                                Layout.fillWidth: true
                                spacing: Kirigami.Units.smallSpacing
                                Controls.Label {
                                    Layout.fillWidth: true
                                    text: model.subject.length > 0 ? model.subject : i18n("(No Subject)")
                                    font.bold: model.unread
                                    opacity: model.unread ? 1.0 : 0.8
                                    maximumLineCount: 1
                                    elide: Text.ElideRight
                                }
                                Rectangle {
                                    visible: model.threadCount > 1
                                    radius: height / 2
                                    implicitHeight: threadCountLabel.implicitHeight + 2
                                    implicitWidth: Math.max(implicitHeight, threadCountLabel.implicitWidth + 10)
                                    color: highlighted
                                        ? Qt.rgba(1, 1, 1, 0.22)
                                        : Qt.rgba(Kirigami.Theme.textColor.r, Kirigami.Theme.textColor.g, Kirigami.Theme.textColor.b, 0.14)

                                    Controls.Label {
                                        id: threadCountLabel
                                        anchors.centerIn: parent
                                        text: model.threadCount
                                        font.pointSize: Kirigami.Theme.smallFont.pointSize
                                        font.bold: true
                                        opacity: 0.85
                                    }
                                }
                            }

                            // Line 3: Body Preview Snippet (toggleable in Settings, fills live once cached)
                            Controls.Label {
                                visible: appSettings.showBodyPreview
                                Layout.fillWidth: true
                                text: model.snippet.replace(/[\r\n]+/g, " ").trim()
                                opacity: 0.65
                                maximumLineCount: 1
                                elide: Text.ElideRight
                            }
                        }
                    }

                    Kirigami.Separator {
                        Layout.fillWidth: true
                    }
                }

                onClicked: {
                    if (listPane.selectionMode) {
                        listPane.toggleSelection(model.messageId)
                        return
                    }
                    listPane.selectedMessageId = model.messageId
                    if (model.unread) {
                        messageController.toggleRead(model.messageId, true)
                        threadListModel.updateFlagsOptimistic(model.messageId, false, model.starred)
                    }
                    listPane.messageSelected(model.accountId, model.messageId, model.senderName, model.subject, model.snippet)
                }

                TapHandler {
                    acceptedButtons: Qt.RightButton
                    onTapped: listPane.toggleSelection(model.messageId)
                }
            }
        }

        Kirigami.PlaceholderMessage {
            anchors.centerIn: parent
            visible: messageList.count === 0
            width: parent.width - Kirigami.Units.largeSpacing * 2
            text: threadListModel.syncing ? i18n("Syncing mail…") : i18n("No Messages")
            explanation: threadListModel.syncing
                ? i18n("Fetching folders and message headers from server…")
                : (accountController.accountCount === 0
                    ? i18n("Use File → Add Account… to start syncing.")
                    : i18n("No messages match this folder or search."))
            icon.name: threadListModel.syncing ? "view-refresh" : "mail-receive"
        }
    }
}
