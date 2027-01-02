import QtQuick
import QtQuick.Controls as Controls
import QtQuick.Layouts
import com.pelliper.app

Rectangle {
    id: sidebar

    property double selectedFolderId: 0
    property string selectedFolderRole: "inbox"
    property double dialogTargetId: 0
    property string dialogMode: "" // "create" | "rename"
    signal folderSelected(var folderId, string folderName, string folderRole)
    signal savedSearchSelected(string query)

    function accountHasError(accId) {
        if (!accId || accId <= 0) return ""
        const list = accountController.accounts
        for (let i = 0; i < list.length; ++i) {
            if (list[i].id === accId && list[i].last_error && list[i].last_error.length > 0) {
                return list[i].last_error
            }
        }
        return ""
    }

    function chevronIconSvg(expanded, colorStr) {
        const c = encodeURIComponent(colorStr.toString())
        const path = expanded
            ? "<path d='M4 6l4 4 4-4' fill='none' stroke='" + c + "' stroke-width='1.6' stroke-linecap='round' stroke-linejoin='round'/>"
            : "<path d='M6 4l4 4-4 4' fill='none' stroke='" + c + "' stroke-width='1.6' stroke-linecap='round' stroke-linejoin='round'/>"
        return "data:image/svg+xml;utf8,<svg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 16 16'>" + path + "</svg>"
    }

    function folderIconSvg(role, colorStr) {
        const c = encodeURIComponent(colorStr.toString())
        let path = ""
        if (role === "inbox") {
            path = "<path d='M3 5a2 2 0 0 1 2-2h6a2 2 0 0 1 2 2v6a2 2 0 0 1-2 2H5a2 2 0 0 1-2-2V5zm1.5 0v4h2.2l.8 1.5h1L9.3 9h2.2V5h-7z' fill='none' stroke='" + c + "' stroke-width='1.3' stroke-linejoin='round'/>"
        } else if (role === "important") {
            path = "<path d='M8 2.2l1.7 3.5 3.8.5-2.7 2.7.6 3.8L8 10.9l-3.4 1.8.6-3.8-2.7-2.7 3.8-.5z' fill='none' stroke='" + c + "' stroke-width='1.3' stroke-linejoin='round'/>"
        } else if (role === "drafts") {
            path = "<path d='M11.5 2.5l2 2-7.5 7.5H4v-2l7.5-7.5zM3 13.5h10' fill='none' stroke='" + c + "' stroke-width='1.3' stroke-linecap='round' stroke-linejoin='round'/>"
        } else if (role === "sent") {
            path = "<path d='M13.5 2.5L2.5 7l4.2 1.8L8.5 13l5-10.5zM6.7 8.8l3.5-3.5' fill='none' stroke='" + c + "' stroke-width='1.3' stroke-linecap='round' stroke-linejoin='round'/>"
        } else if (role === "archive") {
            path = "<path d='M2.5 3.5h11v2.5h-11V3.5zm1 2.5v6.5h9V6M6.5 8.5h3' fill='none' stroke='" + c + "' stroke-width='1.3' stroke-linecap='round' stroke-linejoin='round'/>"
        } else if (role === "spam") {
            path = "<path d='M5.5 2.5h5l3 3v5l-3 3h-5l-3-3v-5l3-3zM8 5.2v3.3M8 10.6v.4' fill='none' stroke='" + c + "' stroke-width='1.3' stroke-linecap='round' stroke-linejoin='round'/>"
        } else if (role === "trash") {
            path = "<path d='M3.5 4.5h9M6 4.5V3h4v1.5M4.5 4.5l.7 8.5h5.6l.7-8.5' fill='none' stroke='" + c + "' stroke-width='1.3' stroke-linecap='round' stroke-linejoin='round'/>"
        } else {
            path = "<path d='M2.5 4.5a1 1 0 0 1 1-1h3l1.2 1.5h4.8a1 1 0 0 1 1 1v6a1 1 0 0 1-1 1h-9a1 1 0 0 1-1-1v-7.5z' fill='none' stroke='" + c + "' stroke-width='1.3' stroke-linejoin='round'/>"
        }
        return "data:image/svg+xml;utf8,<svg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 16 16'>" + path + "</svg>"
    }

    Connections {
        target: folderModel
        function onModelReset() {
            if (folderModel.rowCount() > 0 && sidebar.selectedFolderId === 0) {
                for (let i = 0; i < folderModel.rowCount(); ++i) {
                    const idx = folderModel.index(i, 0)
                    const isHeader = folderModel.data(idx, 263) // IsHeaderRole
                    const role = folderModel.data(idx, 260) // RoleTypeRole
                    if (!isHeader && role === "inbox") {
                        const fid = folderModel.data(idx, 257) // IdRole
                        const fname = folderModel.data(idx, 259) // NameRole
                        sidebar.selectedFolderId = fid
                        sidebar.selectedFolderRole = role
                        sidebar.folderSelected(fid, fname, role)
                        break
                    }
                }
            }
        }
    }

    Controls.Dialog {
        id: folderNameDialog
        title: sidebar.dialogMode === "rename" ? qsTr("Rename Folder") : qsTr("New Folder")
        modal: true
        anchors.centerIn: Controls.Overlay.overlay
        standardButtons: Controls.Dialog.Ok | Controls.Dialog.Cancel
        padding: Theme.largeSpacing
        onAccepted: {
            if (sidebar.dialogMode === "rename") {
                folderModel.renameFolder(sidebar.dialogTargetId, folderNameInput.text)
            } else {
                folderModel.createFolder(sidebar.dialogTargetId, folderNameInput.text)
            }
        }
        Controls.TextField {
            id: folderNameInput
            width: 280
            placeholderText: qsTr("Folder name (e.g. Work/Receipts)")
        }
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        ListView {
            id: folderList
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.topMargin: Theme.smallSpacing
            clip: true
            model: folderModel
            Controls.ScrollBar.vertical: Controls.ScrollBar {
                id: folderScrollBar
                policy: Controls.ScrollBar.AsNeeded
            }

            delegate: Controls.ItemDelegate {
                id: folderDelegate
                width: folderList.width
                readonly property bool isHiddenFolder: !model.isHeader && (model.fullPath || "").length > 0 && appSettings.isFolderHidden(model.fullPath)
                visible: !isHiddenFolder
                implicitHeight: visible ? (folderRow.implicitHeight + Theme.mediumSpacing * 2) : 0
                highlighted: !model.isHeader && ((model.folderId > 0 && model.folderId === sidebar.selectedFolderId)
                    || (model.isUnified && model.folderRole === sidebar.selectedFolderRole && sidebar.selectedFolderId === 0))
                Controls.ToolTip.visible: hovered && folderNameLabel.truncated
                Controls.ToolTip.text: model.name
                Controls.ToolTip.delay: 400

                background: Rectangle {
                    color: folderDelegate.highlighted
                        ? Theme.highlightColor
                        : (folderDelegate.hovered && !model.isHeader ? Theme.hoverColor : "transparent")
                }

                contentItem: Item {}

                RowLayout {
                    id: folderRow
                    anchors {
                        left: parent.left
                        right: parent.right
                        verticalCenter: parent.verticalCenter
                        leftMargin: Theme.largeSpacing
                        rightMargin: folderScrollBar.visible ? folderScrollBar.width + Theme.largeSpacing : Theme.largeSpacing
                    }
                    spacing: Theme.smallSpacing
                    Item {
                        visible: !model.isHeader && (model.depth > 0 || !model.isUnified)
                        Layout.preferredWidth: (model.depth + (model.isUnified ? 0 : 1)) * Theme.largeSpacing
                    }
                    Controls.ToolButton {
                        id: expandBtn
                        visible: !model.isHeader || model.hasChildren
                        enabled: model.hasChildren
                        opacity: model.hasChildren ? 1.0 : 0.0
                        implicitWidth: Theme.iconSizeSmall
                        implicitHeight: Theme.iconSizeSmall
                        padding: 0
                        flat: true
                        background: Item {}
                        contentItem: Image {
                            sourceSize.width: 28
                            sourceSize.height: 28
                            width: 14
                            height: 14
                            fillMode: Image.PreserveAspectFit
                            opacity: (folderDelegate.highlighted || expandBtn.hovered) ? 1.0 : 0.75
                            source: sidebar.chevronIconSvg(
                                model.expanded,
                                folderDelegate.highlighted ? Theme.highlightedTextColor : Theme.textColor
                            )
                        }
                        onClicked: folderModel.toggleCollapsed(model.collapseKey)
                    }
                    Image {
                        visible: !model.isHeader
                        Layout.preferredWidth: Theme.iconSizeSmall
                        Layout.preferredHeight: Theme.iconSizeSmall
                        sourceSize.width: 32
                        sourceSize.height: 32
                        source: sidebar.folderIconSvg(
                            model.folderRole,
                            folderDelegate.highlighted ? Theme.highlightedTextColor : Theme.textColor
                        )
                    }
                    Controls.Label {
                        id: folderNameLabel
                        Layout.fillWidth: true
                        text: model.name
                        color: folderDelegate.highlighted ? Theme.highlightedTextColor : Theme.textColor
                        font.bold: model.isHeader || model.unreadCount > 0
                        opacity: model.isHeader ? 0.7 : 1.0
                        elide: Text.ElideRight
                    }
                    Rectangle {
                        visible: model.isHeader && sidebar.accountHasError(model.accountId).length > 0
                        radius: height / 2
                        implicitWidth: 18
                        implicitHeight: 18
                        color: Theme.negativeTextColor
                        Controls.ToolTip.visible: errHover.hovered
                        Controls.ToolTip.text: sidebar.accountHasError(model.accountId)
                        HoverHandler { id: errHover }
                        Controls.Label {
                            anchors.centerIn: parent
                            text: "!"
                            color: "#ffffff"
                            font.bold: true
                            font.pointSize: Theme.smallFont.pointSize
                        }
                    }
                    Rectangle {
                        visible: !model.isHeader && model.unreadCount > 0
                        radius: height / 2
                        implicitHeight: unreadBadgeLabel.implicitHeight + 4
                        implicitWidth: Math.max(implicitHeight, unreadBadgeLabel.implicitWidth + 12)
                        color: folderDelegate.highlighted
                            ? Qt.rgba(1, 1, 1, 0.25)
                            : Theme.highlightColor

                        Controls.Label {
                            id: unreadBadgeLabel
                            anchors.centerIn: parent
                            text: model.unreadCount
                            font.bold: true
                            font.pointSize: Theme.smallFont.pointSize
                            color: Theme.highlightedTextColor
                        }
                    }
                }

                onClicked: {
                    if (model.isHeader) {
                        if (model.hasChildren) {
                            folderModel.toggleCollapsed(model.collapseKey)
                        }
                        return
                    }
                    sidebar.selectedFolderId = model.folderId
                    sidebar.selectedFolderRole = model.folderRole
                    sidebar.folderSelected(model.folderId, model.name, model.folderRole)
                }

                Controls.Menu {
                    id: folderContextMenu
                    Controls.MenuItem {
                        text: qsTr("Mark Folder as Read")
                        enabled: model.folderId > 0
                        onTriggered: folderModel.markFolderRead(model.folderId)
                    }
                    Controls.MenuSeparator {}
                    Controls.MenuItem {
                        text: qsTr("New Folder…")
                        enabled: model.accountId > 0
                        onTriggered: {
                            sidebar.dialogMode = "create"
                            sidebar.dialogTargetId = model.accountId
                            folderNameInput.text = ""
                            folderNameDialog.open()
                        }
                    }
                    Controls.MenuItem {
                        text: qsTr("Rename Folder…")
                        enabled: model.folderId > 0 && model.folderRole === "custom"
                        onTriggered: {
                            sidebar.dialogMode = "rename"
                            sidebar.dialogTargetId = model.folderId
                            folderNameInput.text = model.name
                            folderNameDialog.open()
                        }
                    }
                    Controls.MenuItem {
                        text: qsTr("Delete Folder")
                        enabled: model.folderId > 0 && model.folderRole === "custom"
                        onTriggered: folderModel.deleteFolder(model.folderId)
                    }
                    Controls.MenuItem {
                        text: qsTr("Hide Folder")
                        enabled: model.folderId > 0 && (model.fullPath || "").length > 0
                        onTriggered: appSettings.toggleFolderHidden(model.fullPath)
                    }
                    Controls.MenuItem {
                        visible: model.folderRole === "trash" || model.folderRole === "spam"
                        text: model.folderRole === "trash" ? qsTr("Empty Trash") : qsTr("Empty Spam")
                        enabled: model.folderId > 0
                        onTriggered: folderModel.emptyFolder(model.folderId)
                    }
                }

                TapHandler {
                    acceptedButtons: Qt.RightButton
                    onTapped: if (!model.isHeader && model.folderId > 0) folderContextMenu.popup()
                }

                Timer {
                    id: springExpandTimer
                    interval: 600
                    onTriggered: {
                        if (model.hasChildren && !model.expanded) {
                            folderModel.toggleCollapsed(model.collapseKey)
                        }
                    }
                }

                DropArea {
                    anchors.fill: parent
                    onEntered: (drag) => {
                        if (model.hasChildren && !model.expanded) {
                            springExpandTimer.restart()
                        }
                    }
                    onExited: springExpandTimer.stop()
                    onDropped: (drop) => {
                        springExpandTimer.stop()
                        if (!model.isHeader && model.folderId > 0 && drop.hasText) {
                            const msgId = Number(drop.text)
                            if (msgId > 0) {
                                messageController.moveMessage(msgId, model.folderId)
                            }
                        }
                    }
                }
            }
        }

        // Pinned Saved Searches
        ColumnLayout {
            visible: appSettings.savedSearches.length > 0
            Layout.fillWidth: true
            spacing: 2

            Rectangle {
                Layout.fillWidth: true
                height: 1
                color: Theme.separatorColor
            }

            Controls.Label {
                Layout.leftMargin: Theme.largeSpacing
                Layout.topMargin: Theme.smallSpacing
                text: qsTr("Saved Searches")
                font.bold: true
                font.pointSize: Theme.smallFont.pointSize
                color: Theme.disabledTextColor
            }

            Repeater {
                model: appSettings.savedSearches
                delegate: RowLayout {
                    Layout.fillWidth: true
                    Layout.leftMargin: Theme.smallSpacing
                    Layout.rightMargin: Theme.smallSpacing
                    spacing: 2

                    Controls.ItemDelegate {
                        Layout.fillWidth: true
                        text: "★ " + (modelData.name || modelData.query)
                        onClicked: sidebar.savedSearchSelected(modelData.query)
                    }
                    Controls.ToolButton {
                        text: "×"
                        onClicked: appSettings.removeSavedSearch(index)
                    }
                }
            }
        }
    }
}
