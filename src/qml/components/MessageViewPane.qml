import QtQuick
import QtQuick.Controls as Controls
import QtQuick.Dialogs
import QtQuick.Layouts
import com.pelliper.app

Item {
    id: viewPane

    property bool showBackButton: false
    property bool preferPlainText: false
    property double pendingSaveAttId: 0
    property bool headerDetailsExpanded: false
    property bool allowRemoteImagesForMessage: false
    property bool senderTrustedForImages: false
    property bool showOriginalColors: false
    property string previewAttachmentTitle: ""
    property string previewAttachmentMime: ""
    property string previewAttachmentPath: ""
    readonly property bool effectiveAllowRemoteImages: !appSettings.blockRemoteImages || allowRemoteImagesForMessage || senderTrustedForImages

    onEffectiveAllowRemoteImagesChanged: {
        if (bodyLoader.item && bodyLoader.item.hasOwnProperty("allowRemoteImages")) {
            bodyLoader.item.allowRemoteImages = viewPane.effectiveAllowRemoteImages
        }
    }
    onShowOriginalColorsChanged: {
        if (bodyLoader.item && bodyLoader.item.hasOwnProperty("forceOriginalColors")) {
            bodyLoader.item.forceOriginalColors = viewPane.showOriginalColors
        }
    }

    Connections {
        target: messageController
        function onMessageChanged() {
            viewPane.headerDetailsExpanded = false
            viewPane.allowRemoteImagesForMessage = false
            viewPane.showOriginalColors = false
            viewPane.senderTrustedForImages = appSettings.isSenderTrustedForImages(messageController.senderAddress)
        }
        function onAttachmentPreviewReady(attId, filename, mimeType, localPath) {
            viewPane.previewAttachmentTitle = filename
            viewPane.previewAttachmentMime = mimeType
            viewPane.previewAttachmentPath = localPath
            attachmentPreviewPopup.open()
        }
    }

    Connections {
        target: appSettings
        function onTrustedImageSendersChanged() {
            viewPane.senderTrustedForImages = appSettings.isSenderTrustedForImages(messageController.senderAddress)
        }
    }

    signal backRequested()
    signal replyRequested()
    signal replyAllRequested()
    signal forwardRequested()
    signal editAsNewRequested()
    signal composeToRequested(string address)
    signal searchAddressRequested(string address)

    function extractEmail(raw) {
        const s = (raw || "").trim()
        const m = s.match(/<([^>]+)>/)
        return m ? m[1].trim() : s.split(",")[0].trim()
    }

    function initialLetter(raw) {
        const s = (raw || "?").replace(/["<>]/g, "").trim()
        return s.length > 0 ? s[0].toUpperCase() : "?"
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

    function openAddressPopup(targetItem, displayText, addressOnly) {
        addressPopup.displayEmail = addressOnly || extractEmail(displayText)
        addressPopup.displayInitial = initialLetter(displayText || addressPopup.displayEmail)
        addressPopup.parent = targetItem
        addressPopup.x = 0
        addressPopup.y = targetItem.height + 4
        addressPopup.open()
    }

    function copyToClipboard(text) {
        clipboardHelper.text = text
        clipboardHelper.selectAll()
        clipboardHelper.copy()
    }

    TextInput {
        id: clipboardHelper
        visible: false
    }

    function formatBytes(b) {
        if (!b || b <= 0) return ""
        if (b < 1024) return b + " B"
        if (b < 1048576) return Math.round(b / 1024) + " KB"
        return (b / 1048576).toFixed(1) + " MB"
    }

    function viewIconSvg(name, colorStr) {
        const c = encodeURIComponent(colorStr.toString())
        let path = ""
        if (name === "back") {
            path = "<path d='M10 3.5L5.5 8l4.5 4.5' fill='none' stroke='" + c + "' stroke-width='1.5' stroke-linecap='round' stroke-linejoin='round'/>"
        } else if (name === "unread") {
            path = "<path d='M2.5 5.5A1.5 1.5 0 0 1 4 4h6m3.5 2.5V12A1.5 1.5 0 0 1 12 13.5H4A1.5 1.5 0 0 1 2.5 12V5.5zm0 .5L8 9.5 12.2 6.8' fill='none' stroke='" + c + "' stroke-width='1.3' stroke-linecap='round' stroke-linejoin='round'/><circle cx='12.8' cy='3.8' r='1.8' fill='" + encodeURIComponent(Theme.highlightColor.toString()) + "'/>"
        } else if (name === "read") {
            path = "<path d='M2.5 6.2L8 2.8l5.5 3.4V12A1.5 1.5 0 0 1 12 13.5H4A1.5 1.5 0 0 1 2.5 12V6.2zm0 .3L8 10l5.5-3.5' fill='none' stroke='" + c + "' stroke-width='1.3' stroke-linecap='round' stroke-linejoin='round'/>"
        } else if (name === "delete") {
            path = "<path d='M3.5 4.5h9M6 4.5V3h4v1.5M4.5 4.5l.7 8.5h5.6l.7-8.5M6.8 7v4M9.2 7v4' fill='none' stroke='" + c + "' stroke-width='1.3' stroke-linecap='round' stroke-linejoin='round'/>"
        } else if (name === "archive") {
            path = "<path d='M2.5 3.5h11v2.5h-11V3.5zm1 2.5v6.5h9V6M6.5 8.5h3' fill='none' stroke='" + c + "' stroke-width='1.3' stroke-linecap='round' stroke-linejoin='round'/>"
        } else if (name === "star") {
            path = "<path d='M8 2.2l1.7 3.5 3.8.5-2.7 2.7.6 3.8L8 10.9l-3.4 1.8.6-3.8-2.7-2.7 3.8-.5z' fill='none' stroke='" + c + "' stroke-width='1.3' stroke-linejoin='round'/>"
        } else if (name === "star-filled") {
            const gold = encodeURIComponent("#f1c40f")
            path = "<path d='M8 2.2l1.7 3.5 3.8.5-2.7 2.7.6 3.8L8 10.9l-3.4 1.8.6-3.8-2.7-2.7 3.8-.5z' fill='" + gold + "' stroke='" + gold + "' stroke-width='1.2' stroke-linejoin='round'/>"
        } else if (name === "more") {
            path = "<circle cx='4' cy='8' r='1.1' fill='" + c + "'/><circle cx='8' cy='8' r='1.1' fill='" + c + "'/><circle cx='12' cy='8' r='1.1' fill='" + c + "'/>"
        } else if (name === "reply") {
            path = "<path d='M6.5 4.5L3 8l3.5 3.5M3 8h6.5a3.5 3.5 0 0 1 3.5 3.5v1' fill='none' stroke='" + c + "' stroke-width='1.4' stroke-linecap='round' stroke-linejoin='round'/>"
        } else if (name === "reply-all") {
            path = "<path d='M5 4.5L1.8 8 5 11.5M8.2 4.5L5 8l3.2 3.5M5.2 8h5.3A3.5 3.5 0 0 1 14 11.5v1' fill='none' stroke='" + c + "' stroke-width='1.35' stroke-linecap='round' stroke-linejoin='round'/>"
        } else if (name === "forward") {
            path = "<path d='M9.5 4.5L13 8l-3.5 3.5M13 8H6.5A3.5 3.5 0 0 0 3 11.5v1' fill='none' stroke='" + c + "' stroke-width='1.4' stroke-linecap='round' stroke-linejoin='round'/>"
        } else if (name === "copy") {
            path = "<rect x='5.5' y='5.5' width='7.5' height='7.5' rx='1.2' fill='none' stroke='" + c + "' stroke-width='1.3'/><path d='M3.5 10.5H3A1.2 1.2 0 0 1 1.8 9.3V3A1.2 1.2 0 0 1 3 1.8h6.3A1.2 1.2 0 0 1 10.5 3v.5' fill='none' stroke='" + c + "' stroke-width='1.3' stroke-linecap='round'/>"
        } else if (name === "compose") {
            path = "<path d='M11.5 2.5l2 2-7.5 7.5H4v-2l7.5-7.5zM3 13.5h10' fill='none' stroke='" + c + "' stroke-width='1.3' stroke-linecap='round' stroke-linejoin='round'/>"
        } else if (name === "search-mail") {
            path = "<path d='M2 4.5A1.5 1.5 0 0 1 3.5 3h9A1.5 1.5 0 0 1 14 4.5v6a1.5 1.5 0 0 1-1.5 1.5h-9A1.5 1.5 0 0 1 2 10.5v-6zm0 .5l6 4 6-4' fill='none' stroke='" + c + "' stroke-width='1.3' stroke-linejoin='round'/>"
        } else if (name === "chevron-down") {
            path = "<path d='M4 6l4 4 4-4' fill='none' stroke='" + c + "' stroke-width='1.5' stroke-linecap='round' stroke-linejoin='round'/>"
        } else if (name === "chevron-up") {
            path = "<path d='M4 10l4-4 4 4' fill='none' stroke='" + c + "' stroke-width='1.5' stroke-linecap='round' stroke-linejoin='round'/>"
        }
        return "data:image/svg+xml;utf8,<svg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 16 16'>" + path + "</svg>"
    }

    FileDialog {
        id: saveFileDialog
        fileMode: FileDialog.SaveFile
        onAccepted: messageController.saveAttachmentAs(viewPane.pendingSaveAttId, selectedFile)
    }

    FolderDialog {
        id: saveAllFolderDialog
        onAccepted: messageController.saveAllAttachments(selectedFolder)
    }

    FileDialog {
        id: saveEmlDialog
        fileMode: FileDialog.SaveFile
        nameFilters: [qsTr("Email Message (*.eml)")]
        onAccepted: messageController.saveEml(selectedFile, rawSourceArea.text)
    }

    FileDialog {
        id: exportPdfDialog
        fileMode: FileDialog.SaveFile
        nameFilters: [qsTr("PDF Document (*.pdf)")]
        onAccepted: messageController.exportPdf(selectedFile)
    }

    Connections {
        target: messageController
        function onRawSourceReady(rawText) {
            rawSourceArea.text = rawText
            rawSourceDialog.open()
        }
    }

    Controls.Dialog {
        id: rawSourceDialog
        title: qsTr("Message Source (.eml)")
        modal: true
        anchors.centerIn: Controls.Overlay.overlay
        width: 680
        height: 520
        padding: Theme.largeSpacing

        footer: Controls.DialogButtonBox {
            Controls.Button {
                text: qsTr("Save .eml…")
                icon.name: "document-save-as"
                onClicked: {
                    saveEmlDialog.currentFile = "message.eml"
                    saveEmlDialog.open()
                }
            }
            Controls.Button {
                text: qsTr("Close")
                Controls.DialogButtonBox.buttonRole: Controls.DialogButtonBox.RejectRole
                onClicked: rawSourceDialog.close()
            }
        }

        Controls.ScrollView {
            anchors.fill: parent
            Controls.TextArea {
                id: rawSourceArea
                readOnly: true
                font.family: "monospace"
                wrapMode: TextEdit.NoWrap
            }
        }
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: Theme.largeSpacing
        visible: messageController.messageId > 0
        spacing: Theme.smallSpacing

        // Segmented Action Toolbar
        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: false
            spacing: Theme.largeSpacing

            Controls.ToolButton {
                visible: viewPane.showBackButton
                implicitWidth: 32
                implicitHeight: 30
                padding: 0
                onClicked: viewPane.backRequested()
                Controls.ToolTip.visible: hovered
                Controls.ToolTip.text: qsTr("Back")
                contentItem: Item {
                    Image {
                        anchors.centerIn: parent
                        width: 15
                        height: 15
                        sourceSize.width: 30
                        sourceSize.height: 30
                        source: viewPane.viewIconSvg("back", Theme.textColor)
                    }
                    }
            }

            // Left Segmented Pill: Triage & More
            Rectangle {
                radius: 6
                color: "transparent"
                border.width: 1
                border.color: Theme.separatorColor
                implicitWidth: leftPillRow.implicitWidth
                implicitHeight: 30

                RowLayout {
                    id: leftPillRow
                    anchors.fill: parent
                    spacing: 0

                    Controls.ToolButton {
                        implicitWidth: 34
                        implicitHeight: 30
                        padding: 0
                        onClicked: {
                            const markRead = messageController.unread
                            messageController.toggleRead(messageController.messageId, markRead)
                            threadListModel.updateFlagsOptimistic(messageController.messageId, !markRead, messageController.starred)
                        }
                        Controls.ToolTip.visible: hovered
                        Controls.ToolTip.text: messageController.unread ? qsTr("Mark Read") : qsTr("Mark Unread")
                        background: Rectangle {
                            radius: 5
                            color: parent.hovered ? Theme.hoverColor : "transparent"
                        }
                        contentItem: Item {
                            Image {
                                anchors.centerIn: parent
                                width: 15
                                height: 15
                                sourceSize.width: 30
                                sourceSize.height: 30
                                source: viewPane.viewIconSvg(messageController.unread ? "read" : "unread", Theme.textColor)
                            }
                            }
                    }

                    Rectangle { width: 1; Layout.fillHeight: true; Layout.topMargin: 5; Layout.bottomMargin: 5; color: Theme.separatorColor }

                    Controls.ToolButton {
                        implicitWidth: 34
                        implicitHeight: 30
                        padding: 0
                        onClicked: {
                            const id = messageController.messageId
                            messageController.deleteMessage(id)
                            threadListModel.removeMessageOptimistic(id)
                        }
                        Controls.ToolTip.visible: hovered
                        Controls.ToolTip.text: qsTr("Delete")
                        background: Rectangle {
                            radius: 5
                            color: parent.hovered ? Theme.hoverColor : "transparent"
                        }
                        contentItem: Item {
                            Image {
                                anchors.centerIn: parent
                                width: 15
                                height: 15
                                sourceSize.width: 30
                                sourceSize.height: 30
                                source: viewPane.viewIconSvg("delete", Theme.textColor)
                            }
                            }
                    }

                    Rectangle { width: 1; Layout.fillHeight: true; Layout.topMargin: 5; Layout.bottomMargin: 5; color: Theme.separatorColor }

                    Controls.ToolButton {
                        implicitWidth: 34
                        implicitHeight: 30
                        padding: 0
                        onClicked: {
                            const id = messageController.messageId
                            messageController.archiveMessage(id)
                            threadListModel.removeMessageOptimistic(id)
                        }
                        Controls.ToolTip.visible: hovered
                        Controls.ToolTip.text: qsTr("Archive")
                        background: Rectangle {
                            radius: 5
                            color: parent.hovered ? Theme.hoverColor : "transparent"
                        }
                        contentItem: Item {
                            Image {
                                anchors.centerIn: parent
                                width: 15
                                height: 15
                                sourceSize.width: 30
                                sourceSize.height: 30
                                source: viewPane.viewIconSvg("archive", Theme.textColor)
                            }
                            }
                    }

                    Rectangle { width: 1; Layout.fillHeight: true; Layout.topMargin: 5; Layout.bottomMargin: 5; color: Theme.separatorColor }

                    Controls.ToolButton {
                        implicitWidth: 34
                        implicitHeight: 30
                        padding: 0
                        onClicked: {
                            const nextStar = !messageController.starred
                            messageController.toggleStar(messageController.messageId, nextStar)
                            threadListModel.updateFlagsOptimistic(messageController.messageId, messageController.unread, nextStar)
                        }
                        Controls.ToolTip.visible: hovered
                        Controls.ToolTip.text: messageController.starred ? qsTr("Unstar") : qsTr("Star")
                        background: Rectangle {
                            radius: 5
                            color: parent.hovered ? Theme.hoverColor : "transparent"
                        }
                        contentItem: Item {
                            Image {
                                anchors.centerIn: parent
                                width: 15
                                height: 15
                                sourceSize.width: 30
                                sourceSize.height: 30
                                source: viewPane.viewIconSvg(messageController.starred ? "star-filled" : "star", Theme.textColor)
                            }
                            }
                    }

                    Rectangle { width: 1; Layout.fillHeight: true; Layout.topMargin: 5; Layout.bottomMargin: 5; color: Theme.separatorColor }

                    Controls.ToolButton {
                        implicitWidth: 34
                        implicitHeight: 30
                        padding: 0
                        onClicked: moreMenu.popup()
                        Controls.ToolTip.visible: hovered
                        Controls.ToolTip.text: qsTr("More")
                        background: Rectangle {
                            radius: 5
                            color: parent.hovered || moreMenu.opened ? Theme.hoverColor : "transparent"
                        }
                        contentItem: Item {
                            Image {
                                anchors.centerIn: parent
                                width: 15
                                height: 15
                                sourceSize.width: 30
                                sourceSize.height: 30
                                source: viewPane.viewIconSvg("more", Theme.textColor)
                            }
                            }

                        Controls.Menu {
                            id: moreMenu
                            Controls.MenuItem {
                                visible: messageController.textHtml.length > 0 && messageController.textPlain.length > 0
                                text: viewPane.preferPlainText ? qsTr("Show HTML") : qsTr("Show Plain Text")
                                onTriggered: viewPane.preferPlainText = !viewPane.preferPlainText
                            }
                            Controls.MenuItem {
                                visible: bodyLoader.useWebEngine && Theme.backgroundColor.hslLightness < 0.5
                                text: viewPane.showOriginalColors ? qsTr("Use Dark Mode") : qsTr("Show Original Colors")
                                onTriggered: viewPane.showOriginalColors = !viewPane.showOriginalColors
                            }
                            Controls.MenuItem {
                                visible: messageController.textPlain.indexOf("-----BEGIN PGP") >= 0
                                text: qsTr("Decrypt / Verify PGP")
                                onTriggered: messageController.decryptPgpMessage(messageController.messageId)
                            }
                            Controls.MenuItem {
                                text: qsTr("Edit as New…")
                                onTriggered: viewPane.editAsNewRequested()
                            }
                            Controls.MenuItem {
                                text: qsTr("Move to…")
                                onTriggered: moveFolderPopup.open()
                            }
                            Controls.MenuItem {
                                text: qsTr("Delete Permanently…")
                                onTriggered: deletePermConfirmPopup.open()
                            }
                            Controls.MenuItem {
                                text: qsTr("View Source / Headers (.eml)…")
                                onTriggered: messageController.fetchRawSource(messageController.messageId)
                            }
                            Controls.MenuItem {
                                visible: messageController.textHtml.length > 0
                                text: qsTr("Show HTML Source…")
                                onTriggered: {
                                    rawSourceArea.text = messageController.textHtml
                                    rawSourceDialog.open()
                                }
                            }
                            Controls.MenuItem {
                                text: qsTr("Open in Browser")
                                onTriggered: messageController.openInBrowser()
                            }
                            Controls.MenuItem {
                                text: qsTr("Export as PDF…")
                                onTriggered: {
                                    exportPdfDialog.currentFile = "message.pdf"
                                    exportPdfDialog.open()
                                }
                            }
                            Controls.MenuItem {
                                visible: messageController.senderAddress.length > 0
                                text: qsTr("Create Rule: Archive from Sender")
                                onTriggered: {
                                    const conds = JSON.stringify([{ field: "from", op: "contains", value: messageController.senderAddress }])
                                    const acts = JSON.stringify([{ type: "archive", value: "" }])
                                    accountController.addRule(
                                        messageController.accountId,
                                        qsTr("Archive %1").arg(messageController.senderAddress),
                                        "all",
                                        conds,
                                        acts,
                                        true
                                    )
                                }
                            }
                            Controls.MenuSeparator {}
                            Controls.MenuItem {
                                text: qsTr("Snooze for 1 Hour")
                                onTriggered: {
                                    const id = messageController.messageId
                                    messageController.snoozeMessage(id, Math.floor(Date.now() / 1000) + 3600)
                                }
                            }
                            Controls.MenuItem {
                                text: qsTr("Snooze until Tomorrow")
                                onTriggered: {
                                    const id = messageController.messageId
                                    messageController.snoozeMessage(id, Math.floor(Date.now() / 1000) + 86400)
                                }
                            }
                            Controls.MenuItem {
                                text: qsTr("Remind to Reply Tomorrow")
                                onTriggered: messageController.setReplyReminder(messageController.messageId, Math.floor(Date.now() / 1000) + 86400)
                            }
                            Controls.MenuSeparator {}
                            Controls.MenuItem {
                                visible: messageController.listUnsubscribe.length > 0
                                text: qsTr("Unsubscribe")
                                onTriggered: messageController.unsubscribeMessage(messageController.messageId)
                            }
                            Controls.MenuItem {
                                visible: messageController.senderAddress.length > 0
                                text: qsTr("Block Sender (%1)").arg(messageController.senderAddress)
                                onTriggered: accountController.blockSender(messageController.accountId, messageController.senderAddress)
                            }
                        }
                    }
                }
            }

            Item { Layout.fillWidth: true }

            // Right Segmented Pill: Reply / Reply All / Forward
            Rectangle {
                radius: 6
                color: "transparent"
                border.width: 1
                border.color: Theme.separatorColor
                implicitWidth: rightPillRow.implicitWidth
                implicitHeight: 30

                RowLayout {
                    id: rightPillRow
                    anchors.fill: parent
                    spacing: 0

                    Controls.ToolButton {
                        implicitWidth: 34
                        implicitHeight: 30
                        padding: 0
                        onClicked: viewPane.replyRequested()
                        Controls.ToolTip.visible: hovered
                        Controls.ToolTip.text: qsTr("Reply")
                        background: Rectangle {
                            radius: 5
                            color: parent.hovered ? Theme.hoverColor : "transparent"
                        }
                        contentItem: Item {
                            Image {
                                anchors.centerIn: parent
                                width: 15
                                height: 15
                                sourceSize.width: 30
                                sourceSize.height: 30
                                source: viewPane.viewIconSvg("reply", Theme.textColor)
                            }
                            }
                    }

                    Rectangle { width: 1; Layout.fillHeight: true; Layout.topMargin: 5; Layout.bottomMargin: 5; color: Theme.separatorColor }

                    Controls.ToolButton {
                        implicitWidth: 34
                        implicitHeight: 30
                        padding: 0
                        onClicked: viewPane.replyAllRequested()
                        Controls.ToolTip.visible: hovered
                        Controls.ToolTip.text: qsTr("Reply All")
                        background: Rectangle {
                            radius: 5
                            color: parent.hovered ? Theme.hoverColor : "transparent"
                        }
                        contentItem: Item {
                            Image {
                                anchors.centerIn: parent
                                width: 15
                                height: 15
                                sourceSize.width: 30
                                sourceSize.height: 30
                                source: viewPane.viewIconSvg("reply-all", Theme.textColor)
                            }
                            }
                    }

                    Rectangle { width: 1; Layout.fillHeight: true; Layout.topMargin: 5; Layout.bottomMargin: 5; color: Theme.separatorColor }

                    Controls.ToolButton {
                        implicitWidth: 34
                        implicitHeight: 30
                        padding: 0
                        onClicked: viewPane.forwardRequested()
                        Controls.ToolTip.visible: hovered
                        Controls.ToolTip.text: qsTr("Forward")
                        background: Rectangle {
                            radius: 5
                            color: parent.hovered ? Theme.hoverColor : "transparent"
                        }
                        contentItem: Item {
                            Image {
                                anchors.centerIn: parent
                                width: 15
                                height: 15
                                sourceSize.width: 30
                                sourceSize.height: 30
                                source: viewPane.viewIconSvg("forward", Theme.textColor)
                            }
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

        // Padded Header Box: Subject + Compact From Header + Expandable Details + Attachments
        ColumnLayout {
            Layout.fillWidth: true
            Layout.leftMargin: Theme.largeSpacing
            Layout.rightMargin: Theme.largeSpacing
            Layout.topMargin: Theme.smallSpacing
            Layout.bottomMargin: Theme.smallSpacing
            spacing: Theme.largeSpacing

            Controls.Label {
                Layout.fillWidth: true
                text: messageController.subject.length > 0 ? messageController.subject : qsTr("(No Subject)")
                color: Theme.textColor
                font.bold: true
                font.pixelSize: 20
                wrapMode: Text.WordWrap
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: 12

                Item {
                    Layout.preferredWidth: 40
                    Layout.preferredHeight: 40
                    Layout.alignment: Qt.AlignVCenter

                    Rectangle {
                        anchors.fill: parent
                        radius: 20
                        visible: headerAvatarImage.status !== Image.Ready
                        color: viewPane.avatarColor(messageController.senderName.length > 0 ? messageController.senderName : messageController.senderAddress)

                        Controls.Label {
                            anchors.centerIn: parent
                            text: viewPane.avatarInitials(messageController.senderName.length > 0 ? messageController.senderName : messageController.senderAddress)
                            color: "#ffffff"
                            font.bold: true
                            font.pointSize: Theme.smallFont.pointSize + 1
                        }
                    }

                    Image {
                        id: headerAvatarImage
                        anchors.fill: parent
                        asynchronous: true
                        cache: true
                        sourceSize.width: 80
                        sourceSize.height: 80
                        visible: status === Image.Ready
                        source: messageController.senderAddress && messageController.senderAddress.length > 0
                            ? ("image://avatar/" + encodeURIComponent(messageController.senderAddress))
                            : ""
                    }
                }

                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 2

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: Theme.largeSpacing

                        Controls.Label {
                            id: fromNameLabel
                            Layout.fillWidth: true
                            text: messageController.senderName.length > 0
                                ? messageController.senderName
                                : messageController.senderAddress
                            color: fromMouse.containsMouse ? Theme.linkColor : Theme.textColor
                            font.bold: true
                            font.underline: fromMouse.containsMouse
                            elide: Text.ElideRight

                            MouseArea {
                                id: fromMouse
                                anchors.fill: parent
                                hoverEnabled: true
                                cursorShape: Qt.PointingHandCursor
                                onClicked: viewPane.openAddressPopup(
                                    fromNameLabel,
                                    messageController.senderName.length > 0 && messageController.senderName !== messageController.senderAddress
                                        ? (messageController.senderName + " <" + messageController.senderAddress + ">")
                                        : messageController.senderAddress,
                                    messageController.senderAddress
                                )
                            }
                        }

                        Rectangle {
                            visible: messageController.dkimStatus === "pass" && messageController.dmarcStatus === "pass"
                            radius: 4
                            color: Qt.rgba(0.18, 0.65, 0.35, 0.18)
                            border.width: 1
                            border.color: Qt.rgba(0.18, 0.65, 0.35, 0.45)
                            implicitWidth: authBadgeLbl.implicitWidth + 12
                            implicitHeight: authBadgeLbl.implicitHeight + 4
                            Controls.ToolTip.visible: authHover.hovered
                            Controls.ToolTip.text: qsTr("DKIM: %1 | DMARC: %2 | SPF: %3")
                                .arg(messageController.dkimStatus || "-")
                                .arg(messageController.dmarcStatus || "-")
                                .arg(messageController.spfStatus || "-")
                            HoverHandler { id: authHover }
                            Controls.Label {
                                id: authBadgeLbl
                                anchors.centerIn: parent
                                text: messageController.bimiVerified ? qsTr("✓ BIMI Verified") : qsTr("✓ Verified")
                                font.pointSize: Theme.smallFont.pointSize
                                font.bold: true
                                color: Theme.positiveTextColor
                            }
                        }

                        Controls.Label {
                            text: messageController.dateText
                            color: Theme.disabledTextColor
                            font.pointSize: Theme.smallFont.pointSize
                        }
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 4

                        Controls.Label {
                            id: fromSummaryLabel
                            Layout.fillWidth: false
                            Layout.maximumWidth: Math.max(80, parent.width - detailsToggleBtn.width - 8)
                            text: messageController.senderAddress
                            color: Theme.disabledTextColor
                            font.pointSize: Theme.smallFont.pointSize
                            elide: Text.ElideRight
                        }

                        Controls.ToolButton {
                            id: detailsToggleBtn
                            implicitWidth: 22
                            implicitHeight: 20
                            padding: 0
                            Layout.alignment: Qt.AlignVCenter
                            onClicked: viewPane.headerDetailsExpanded = !viewPane.headerDetailsExpanded
                            Controls.ToolTip.visible: hovered
                            Controls.ToolTip.text: viewPane.headerDetailsExpanded ? qsTr("Hide details") : qsTr("Show details")
                            background: Rectangle {
                                radius: 4
                                color: parent.hovered ? Theme.hoverColor : "transparent"
                            }
                            contentItem: Item {
                                Image {
                                    anchors.centerIn: parent
                                    width: 14
                                    height: 14
                                    sourceSize.width: 28
                                    sourceSize.height: 28
                                    source: viewPane.viewIconSvg(
                                        viewPane.headerDetailsExpanded ? "chevron-up" : "chevron-down",
                                        Theme.disabledTextColor
                                    )
                                }
                            }
                        }

                        Item { Layout.fillWidth: true }
                    }
                }
            }

            Rectangle {
                visible: messageController.dispositionNotificationTo.length > 0 && !messageController.readReceiptSent
                Layout.fillWidth: true
                radius: 6
                color: Theme.alternateBackgroundColor
                border.width: 1
                border.color: Theme.separatorColor
                implicitHeight: rrRow.implicitHeight + Theme.smallSpacing * 2

                RowLayout {
                    id: rrRow
                    anchors {
                        left: parent.left
                        right: parent.right
                        verticalCenter: parent.verticalCenter
                        leftMargin: Theme.largeSpacing
                        rightMargin: Theme.largeSpacing
                    }
                    spacing: Theme.smallSpacing

                    Controls.Label {
                        Layout.fillWidth: true
                        text: qsTr("The sender requested a read receipt (%1).").arg(messageController.dispositionNotificationTo)
                        elide: Text.ElideRight
                        color: Theme.textColor
                    }
                    Controls.Button {
                        text: qsTr("Send Receipt")
                        highlighted: true
                        onClicked: messageController.sendReadReceipt(messageController.messageId, true)
                    }
                    Controls.Button {
                        text: qsTr("Ignore")
                        onClicked: messageController.sendReadReceipt(messageController.messageId, false)
                    }
                }
            }

            Rectangle {
                visible: bodyLoader.useWebEngine && bodyLoader.item && bodyLoader.item.hasRemoteImages && !viewPane.effectiveAllowRemoteImages
                Layout.fillWidth: true
                radius: 6
                color: Theme.alternateBackgroundColor
                border.width: 1
                border.color: Theme.separatorColor
                implicitHeight: imgBlockRow.implicitHeight + Theme.smallSpacing * 2

                RowLayout {
                    id: imgBlockRow
                    anchors {
                        left: parent.left
                        right: parent.right
                        verticalCenter: parent.verticalCenter
                        leftMargin: Theme.largeSpacing
                        rightMargin: Theme.largeSpacing
                    }
                    spacing: Theme.smallSpacing

                    Controls.Label {
                        Layout.fillWidth: true
                        text: qsTr("Remote images are blocked to protect your privacy.")
                        elide: Text.ElideRight
                        color: Theme.textColor
                    }
                    Controls.Button {
                        text: qsTr("Load Images")
                        highlighted: true
                        onClicked: viewPane.allowRemoteImagesForMessage = true
                    }
                    Controls.Button {
                        visible: messageController.senderAddress.length > 0
                        text: qsTr("Always Load from Sender")
                        onClicked: appSettings.trustSenderForImages(messageController.senderAddress)
                    }
                }
            }

            // Verification Code (OTP / 2FA) Banner
            Rectangle {
                visible: messageController.otpCode.length > 0
                Layout.fillWidth: true
                radius: 6
                color: Qt.rgba(Theme.highlightColor.r, Theme.highlightColor.g, Theme.highlightColor.b, 0.12)
                border.width: 1
                border.color: Theme.highlightColor
                implicitHeight: otpRow.implicitHeight + Theme.smallSpacing * 2

                RowLayout {
                    id: otpRow
                    anchors {
                        left: parent.left
                        right: parent.right
                        verticalCenter: parent.verticalCenter
                        leftMargin: Theme.largeSpacing
                        rightMargin: Theme.largeSpacing
                    }
                    spacing: Theme.smallSpacing

                    Controls.Label {
                        Layout.fillWidth: true
                        text: qsTr("Verification code: %1").arg(messageController.otpCode)
                        font.bold: true
                        color: Theme.textColor
                    }
                    Controls.Button {
                        text: qsTr("Copy Code")
                        highlighted: true
                        onClicked: messageController.copyToClipboard(messageController.otpCode)
                    }
                }
            }

            // Reply-Reminder & Snooze Status Banner
            Rectangle {
                visible: messageController.replyReminderAt > 0 || messageController.snoozedUntil > 0
                Layout.fillWidth: true
                radius: 6
                color: Theme.alternateBackgroundColor
                border.width: 1
                border.color: Theme.separatorColor
                implicitHeight: reminderRow.implicitHeight + Theme.smallSpacing * 2

                RowLayout {
                    id: reminderRow
                    anchors {
                        left: parent.left
                        right: parent.right
                        verticalCenter: parent.verticalCenter
                        leftMargin: Theme.largeSpacing
                        rightMargin: Theme.largeSpacing
                    }
                    spacing: Theme.smallSpacing

                    Controls.Label {
                        Layout.fillWidth: true
                        text: {
                            if (messageController.replyReminderAt > 0) {
                                return qsTr("Reply reminder scheduled for %1")
                                    .arg(new Date(messageController.replyReminderAt * 1000).toLocaleString())
                            }
                            if (messageController.snoozedUntil > 0) {
                                return qsTr("Snoozed until %1")
                                    .arg(new Date(messageController.snoozedUntil * 1000).toLocaleString())
                            }
                            return ""
                        }
                        color: Theme.textColor
                    }
                    Controls.Button {
                        visible: messageController.replyReminderAt > 0
                        text: qsTr("Clear Reminder")
                        onClicked: messageController.setReplyReminder(messageController.messageId, 0)
                    }
                }
            }

            // ICS Calendar Invitation RSVP Card
            Rectangle {
                visible: messageController.textPlain.indexOf("BEGIN:VEVENT") >= 0
                Layout.fillWidth: true
                radius: 6
                color: Theme.alternateBackgroundColor
                border.width: 1
                border.color: Theme.highlightColor
                implicitHeight: icsRow.implicitHeight + Theme.smallSpacing * 2

                RowLayout {
                    id: icsRow
                    anchors {
                        left: parent.left
                        right: parent.right
                        verticalCenter: parent.verticalCenter
                        leftMargin: Theme.largeSpacing
                        rightMargin: Theme.largeSpacing
                    }
                    spacing: Theme.smallSpacing

                    Controls.Label {
                        Layout.fillWidth: true
                        text: qsTr("Calendar invitation included in this message")
                        font.bold: true
                        color: Theme.textColor
                    }
                    Controls.Button {
                        text: qsTr("Accept")
                        highlighted: true
                        onClicked: calendarController.importIcsAndRespond(messageController.accountId, messageController.textPlain, "accepted")
                    }
                    Controls.Button {
                        text: qsTr("Maybe")
                        onClicked: calendarController.importIcsAndRespond(messageController.accountId, messageController.textPlain, "tentative")
                    }
                    Controls.Button {
                        text: qsTr("Decline")
                        onClicked: calendarController.importIcsAndRespond(messageController.accountId, messageController.textPlain, "declined")
                    }
                }
            }

            Rectangle {
                visible: viewPane.headerDetailsExpanded
                Layout.fillWidth: true
                radius: 6
                color: Theme.alternateBackgroundColor
                border.width: 1
                border.color: Theme.separatorColor
                implicitHeight: detailsGrid.implicitHeight + Theme.largeSpacing * 2

                GridLayout {
                    id: detailsGrid
                    anchors {
                        left: parent.left
                        right: parent.right
                        top: parent.top
                        margins: Theme.largeSpacing
                    }
                    columns: 2
                    columnSpacing: Theme.largeSpacing * 1.5
                    rowSpacing: 4

                    // From
                    Controls.Label {
                        text: qsTr("From")
                        color: Theme.disabledTextColor
                        font.pointSize: Theme.smallFont.pointSize
                        Layout.preferredWidth: 38
                        Layout.alignment: Qt.AlignTop
                    }
                    Controls.Label {
                        id: detailFromLabel
                        Layout.fillWidth: true
                        text: messageController.senderName.length > 0 && messageController.senderName !== messageController.senderAddress
                            ? (messageController.senderName + " <" + messageController.senderAddress + ">")
                            : messageController.senderAddress
                        color: detailFromMouse.containsMouse ? Theme.linkColor : Theme.textColor
                        font.pointSize: Theme.smallFont.pointSize
                        font.underline: detailFromMouse.containsMouse
                        wrapMode: Text.Wrap

                        MouseArea {
                            id: detailFromMouse
                            anchors.fill: parent
                            hoverEnabled: true
                            cursorShape: Qt.PointingHandCursor
                            onClicked: viewPane.openAddressPopup(detailFromLabel, detailFromLabel.text, messageController.senderAddress)
                        }
                    }

                    // To
                    Controls.Label {
                        visible: messageController.toText.length > 0
                        text: qsTr("To")
                        color: Theme.disabledTextColor
                        font.pointSize: Theme.smallFont.pointSize
                        Layout.preferredWidth: 38
                        Layout.alignment: Qt.AlignTop
                    }
                    Controls.Label {
                        id: toValueLabel
                        visible: messageController.toText.length > 0
                        Layout.fillWidth: true
                        text: messageController.toText
                        color: toMouse.containsMouse ? Theme.linkColor : Theme.textColor
                        font.pointSize: Theme.smallFont.pointSize
                        font.underline: toMouse.containsMouse
                        wrapMode: Text.Wrap

                        MouseArea {
                            id: toMouse
                            anchors.fill: parent
                            hoverEnabled: true
                            cursorShape: Qt.PointingHandCursor
                            onClicked: viewPane.openAddressPopup(toValueLabel, messageController.toText, "")
                        }
                    }

                    // Cc
                    Controls.Label {
                        visible: messageController.ccText.length > 0
                        text: qsTr("Cc")
                        color: Theme.disabledTextColor
                        font.pointSize: Theme.smallFont.pointSize
                        Layout.preferredWidth: 38
                        Layout.alignment: Qt.AlignTop
                    }
                    Controls.Label {
                        id: ccValueLabel
                        visible: messageController.ccText.length > 0
                        Layout.fillWidth: true
                        text: messageController.ccText
                        color: ccMouse.containsMouse ? Theme.linkColor : Theme.textColor
                        font.pointSize: Theme.smallFont.pointSize
                        font.underline: ccMouse.containsMouse
                        wrapMode: Text.Wrap

                        MouseArea {
                            id: ccMouse
                            anchors.fill: parent
                            hoverEnabled: true
                            cursorShape: Qt.PointingHandCursor
                            onClicked: viewPane.openAddressPopup(ccValueLabel, messageController.ccText, "")
                        }
                    }

                    // Bcc
                    Controls.Label {
                        visible: messageController.bccText.length > 0
                        text: qsTr("Bcc")
                        color: Theme.disabledTextColor
                        font.pointSize: Theme.smallFont.pointSize
                        Layout.preferredWidth: 38
                        Layout.alignment: Qt.AlignTop
                    }
                    Controls.Label {
                        id: bccValueLabel
                        visible: messageController.bccText.length > 0
                        Layout.fillWidth: true
                        text: messageController.bccText
                        color: bccMouse.containsMouse ? Theme.linkColor : Theme.textColor
                        font.pointSize: Theme.smallFont.pointSize
                        font.underline: bccMouse.containsMouse
                        wrapMode: Text.Wrap

                        MouseArea {
                            id: bccMouse
                            anchors.fill: parent
                            hoverEnabled: true
                            cursorShape: Qt.PointingHandCursor
                            onClicked: viewPane.openAddressPopup(bccValueLabel, messageController.bccText, "")
                        }
                    }

                    // Date
                    Controls.Label {
                        visible: messageController.dateText.length > 0
                        text: qsTr("Date")
                        color: Theme.disabledTextColor
                        font.pointSize: Theme.smallFont.pointSize
                        Layout.preferredWidth: 38
                        Layout.alignment: Qt.AlignTop
                    }
                    Controls.Label {
                        visible: messageController.dateText.length > 0
                        Layout.fillWidth: true
                        text: messageController.dateText
                        color: Theme.textColor
                        font.pointSize: Theme.smallFont.pointSize
                        wrapMode: Text.Wrap
                    }
                }
            }

            Flow {
                visible: messageController.attachments.length > 0
                Layout.fillWidth: true
                spacing: Theme.smallSpacing
                Repeater {
                    model: messageController.attachments
                    delegate: Controls.Button {
                        icon.name: "mail-attachment"
                        text: {
                            const sz = viewPane.formatBytes(modelData.size_bytes)
                            return sz.length > 0 ? (modelData.filename + " (" + sz + ")") : modelData.filename
                        }
                        onClicked: messageController.openAttachment(modelData.id)

                        Controls.Menu {
                            id: attMenu
                            Controls.MenuItem {
                                visible: (modelData.mime_type || "").startsWith("image/") || (modelData.mime_type || "") === "application/pdf"
                                text: qsTr("Preview")
                                onTriggered: messageController.prepareAttachmentPreview(modelData.id)
                            }
                            Controls.MenuItem {
                                text: qsTr("Open")
                                icon.name: "document-open"
                                onTriggered: messageController.openAttachment(modelData.id)
                            }
                            Controls.MenuItem {
                                text: qsTr("Save As…")
                                icon.name: "document-save-as"
                                onTriggered: {
                                    viewPane.pendingSaveAttId = modelData.id
                                    saveFileDialog.currentFile = modelData.filename
                                    saveFileDialog.open()
                                }
                            }
                        }

                        TapHandler {
                            acceptedButtons: Qt.RightButton
                            onTapped: attMenu.popup()
                        }
                    }
                }
                Controls.ToolButton {
                    visible: messageController.attachments.length > 1
                    icon.name: "document-save-all"
                    text: qsTr("Save All")
                    onClicked: saveAllFolderDialog.open()
                }
            }
        }

        Controls.Popup {
            id: addressPopup
            property string displayEmail: ""
            property string displayInitial: "?"
            width: 300
            padding: 0
            modal: false
            closePolicy: Controls.Popup.CloseOnEscape | Controls.Popup.CloseOnPressOutside

            background: Rectangle {
                radius: 8
                color: Theme.alternateBackgroundColor
                border.width: 1
                border.color: Theme.separatorColor
            }

            contentItem: ColumnLayout {
                spacing: 0

                RowLayout {
                    Layout.fillWidth: true
                    Layout.margins: Theme.largeSpacing * 1.25
                    spacing: Theme.largeSpacing

                    Rectangle {
                        Layout.preferredWidth: 28
                        Layout.preferredHeight: 28
                        radius: 6
                        color: Theme.buttonColor

                        Controls.Label {
                            anchors.centerIn: parent
                            text: addressPopup.displayInitial
                            color: Theme.textColor
                            font.bold: true
                        }
                    }

                    Controls.Label {
                        Layout.fillWidth: true
                        text: addressPopup.displayEmail
                        color: Theme.textColor
                        elide: Text.ElideRight
                    }

                    Controls.ToolButton {
                        implicitWidth: 28
                        implicitHeight: 28
                        padding: 0
                        Controls.ToolTip.visible: hovered
                        Controls.ToolTip.text: qsTr("Copy address")
                        background: Rectangle {
                            radius: 5
                            color: parent.hovered ? Theme.hoverColor : "transparent"
                        }
                        contentItem: Item {
                            Image {
                                anchors.centerIn: parent
                                width: 15
                                height: 15
                                sourceSize.width: 30
                                sourceSize.height: 30
                                source: viewPane.viewIconSvg("copy", Theme.textColor)
                            }
                        }
                        onClicked: {
                            viewPane.copyToClipboard(addressPopup.displayEmail)
                            addressPopup.close()
                        }
                    }
                }

                Rectangle {
                    Layout.fillWidth: true
                    height: 1
                    color: Theme.separatorColor
                }

                Controls.ItemDelegate {
                    Layout.fillWidth: true
                    leftPadding: Theme.largeSpacing * 1.25
                    rightPadding: Theme.largeSpacing * 1.25
                    background: Rectangle {
                        color: parent.hovered ? Theme.hoverColor : "transparent"
                    }
                    contentItem: RowLayout {
                        spacing: Theme.largeSpacing
                        Image {
                            Layout.preferredWidth: 15
                            Layout.preferredHeight: 15
                            sourceSize.width: 30
                            sourceSize.height: 30
                            source: viewPane.viewIconSvg("compose", Theme.textColor)
                        }
                        Controls.Label {
                            Layout.fillWidth: true
                            text: qsTr("New message")
                            color: Theme.textColor
                        }
                    }
                    onClicked: {
                        const addr = addressPopup.displayEmail
                        addressPopup.close()
                        viewPane.composeToRequested(addr)
                    }
                }

                Controls.ItemDelegate {
                    Layout.fillWidth: true
                    leftPadding: Theme.largeSpacing * 1.25
                    rightPadding: Theme.largeSpacing * 1.25
                    background: Rectangle {
                        color: parent.hovered ? Theme.hoverColor : "transparent"
                    }
                    contentItem: RowLayout {
                        spacing: Theme.largeSpacing
                        Image {
                            Layout.preferredWidth: 15
                            Layout.preferredHeight: 15
                            sourceSize.width: 30
                            sourceSize.height: 30
                            source: viewPane.viewIconSvg("search-mail", Theme.textColor)
                        }
                        Controls.Label {
                            Layout.fillWidth: true
                            text: qsTr("Messages with this contact")
                            color: Theme.textColor
                        }
                    }
                    onClicked: {
                        const addr = addressPopup.displayEmail
                        addressPopup.close()
                        viewPane.searchAddressRequested(addr)
                    }
                }
            }
        }

        Rectangle {
            Layout.fillWidth: true
            height: 1
            color: Theme.separatorColor
        }

        Controls.ScrollView {
            Layout.fillWidth: true
            Layout.fillHeight: true
            visible: messageController.threadMessages.length > 1

            ColumnLayout {
                width: viewPane.width - Theme.largeSpacing * 3
                spacing: Theme.smallSpacing

                Repeater {
                    model: messageController.threadMessages
                    delegate: Rectangle {
                        id: threadCard
                        Layout.fillWidth: true
                        property bool isExpanded: modelData.expanded
                        implicitHeight: threadCardCol.implicitHeight + Theme.largeSpacing * 2
                        radius: 6
                        color: Theme.baseColor
                        border.width: 1
                        border.color: Theme.separatorColor

                        ColumnLayout {
                            id: threadCardCol
                            anchors {
                                left: parent.left
                                right: parent.right
                                top: parent.top
                                margins: Theme.largeSpacing
                            }
                            spacing: Theme.smallSpacing

                            RowLayout {
                                Layout.fillWidth: true
                                Controls.Label {
                                    Layout.fillWidth: true
                                    text: modelData.senderName
                                    font.bold: true
                                    elide: Text.ElideRight
                                }
                                Controls.Label {
                                    text: modelData.dateText
                                    opacity: 0.7
                                    font.pointSize: Theme.smallFont.pointSize
                                }
                                TapHandler {
                                    onTapped: threadCard.isExpanded = !threadCard.isExpanded
                                }
                            }

                            Controls.Label {
                                visible: !threadCard.isExpanded
                                Layout.fillWidth: true
                                text: modelData.snippet
                                opacity: 0.7
                                elide: Text.ElideRight
                            }

                            Controls.TextArea {
                                visible: threadCard.isExpanded
                                Layout.fillWidth: true
                                readOnly: true
                                wrapMode: TextEdit.Wrap
                                textFormat: (!viewPane.preferPlainText && modelData.textHtml && modelData.textHtml.length > 0)
                                    ? TextEdit.RichText
                                    : TextEdit.PlainText
                                text: {
                                    if (!modelData.bodySynced && (!modelData.textPlain || modelData.textPlain.length === 0)) {
                                        return qsTr("Loading message body…")
                                    }
                                    if (!viewPane.preferPlainText && modelData.textHtml && modelData.textHtml.length > 0) {
                                        return modelData.textHtml
                                    }
                                    return modelData.textPlain || ""
                                }
                                background: null
                            }
                        }
                    }
                }
            }
        }

        Item {
            Layout.fillWidth: true
            Layout.fillHeight: true
            visible: messageController.threadMessages.length <= 1
                && !messageController.bodySynced
                && messageController.textPlain.length === 0
                && messageController.textHtml.length === 0

            ColumnLayout {
                anchors.centerIn: parent
                spacing: Theme.smallSpacing
                Controls.BusyIndicator {
                    Layout.alignment: Qt.AlignHCenter
                    running: parent.parent.visible
                }
                Controls.Label {
                    Layout.alignment: Qt.AlignHCenter
                    text: qsTr("Loading message body…")
                    opacity: 0.7
                }
            }
        }

        Loader {
            id: bodyLoader
            Layout.fillWidth: true
            Layout.fillHeight: true
            visible: messageController.threadMessages.length <= 1
                && (messageController.bodySynced || messageController.textPlain.length > 0 || messageController.textHtml.length > 0)
            property bool useWebEngine: typeof hasWebEngine !== "undefined" && hasWebEngine
                && !viewPane.preferPlainText
                && messageController.textHtml.length > 0
            source: useWebEngine ? "HtmlWebView.qml" : "HtmlFallbackView.qml"
            onLoaded: syncBody()
            function syncBody() {
                if (!item) return
                if (item.hasOwnProperty("allowRemoteImages")) {
                    item.allowRemoteImages = viewPane.effectiveAllowRemoteImages
                }
                if (item.hasOwnProperty("forceOriginalColors")) {
                    item.forceOriginalColors = viewPane.showOriginalColors
                }
                item.richText = !viewPane.preferPlainText && messageController.textHtml.length > 0
                if (!messageController.bodySynced && messageController.textPlain.length === 0 && messageController.textHtml.length === 0) {
                    item.htmlContent = qsTr("Loading message body…")
                } else if (!viewPane.preferPlainText && messageController.textHtml.length > 0) {
                    item.htmlContent = messageController.textHtml
                } else {
                    item.htmlContent = messageController.textPlain
                }
            }
            Connections {
                target: messageController
                function onMessageChanged() { bodyLoader.syncBody() }
            }
            Connections {
                target: viewPane
                function onPreferPlainTextChanged() { bodyLoader.syncBody() }
            }
        }
    }

    PlaceholderView {
        anchors.centerIn: parent
        visible: messageController.messageId <= 0
        width: parent.width - Theme.largeSpacing * 2
        text: qsTr("Select a conversation to read")
        iconName: "mail-read"
    }

    Controls.Popup {
        id: attachmentPreviewPopup
        modal: true
        anchors.centerIn: parent
        width: Math.min(viewPane.width - 40, 760)
        height: Math.min(viewPane.height - 40, 620)
        padding: Theme.largeSpacing

        ColumnLayout {
            anchors.fill: parent
            spacing: Theme.smallSpacing

            RowLayout {
                Layout.fillWidth: true
                Controls.Label {
                    Layout.fillWidth: true
                    text: viewPane.previewAttachmentTitle
                    font.bold: true
                    elide: Text.ElideRight
                }
                Controls.Button {
                    text: qsTr("Open Externally")
                    onClicked: {
                        if (viewPane.previewAttachmentPath.length > 0) {
                            Qt.openUrlExternally("file://" + viewPane.previewAttachmentPath)
                        }
                    }
                }
                Controls.Button {
                    text: qsTr("Close")
                    onClicked: attachmentPreviewPopup.close()
                }
            }

            Rectangle {
                Layout.fillWidth: true
                Layout.fillHeight: true
                color: Theme.alternateBackgroundColor
                border.width: 1
                border.color: Theme.separatorColor
                clip: true

                Image {
                    anchors.fill: parent
                    anchors.margins: 8
                    visible: viewPane.previewAttachmentMime.startsWith("image/")
                    fillMode: Image.PreserveAspectFit
                    source: visible && viewPane.previewAttachmentPath.length > 0
                        ? ("file://" + viewPane.previewAttachmentPath)
                        : ""
                }

                Controls.Label {
                    anchors.centerIn: parent
                    visible: !viewPane.previewAttachmentMime.startsWith("image/")
                    text: qsTr("Preview ready: %1\nClick 'Open Externally' to view in your PDF/document viewer.")
                        .arg(viewPane.previewAttachmentTitle)
                    horizontalAlignment: Text.AlignHCenter
                    wrapMode: Text.WordWrap
                }
            }
        }
    }

    Controls.Popup {
        id: moveFolderPopup
        modal: true
        anchors.centerIn: parent
        width: Math.min(viewPane.width - 40, 340)
        height: Math.min(viewPane.height - 40, 360)
        padding: Theme.largeSpacing

        ColumnLayout {
            anchors.fill: parent
            spacing: Theme.smallSpacing
            Controls.Label {
                text: qsTr("Move Message to Folder")
                font.bold: true
            }
            ListView {
                Layout.fillWidth: true
                Layout.fillHeight: true
                clip: true
                model: folderListModel
                delegate: Controls.ItemDelegate {
                    width: ListView.view.width
                    visible: model.accountId === messageController.accountId
                    height: visible ? implicitHeight : 0
                    text: model.name
                    onClicked: {
                        messageController.moveMessage(messageController.messageId, model.id)
                        moveFolderPopup.close()
                    }
                }
            }
            Controls.Button {
                Layout.alignment: Qt.AlignRight
                text: qsTr("Cancel")
                onClicked: moveFolderPopup.close()
            }
        }
    }

    Controls.Popup {
        id: deletePermConfirmPopup
        modal: true
        anchors.centerIn: parent
        width: Math.min(viewPane.width - 40, 360)
        padding: Theme.largeSpacing

        ColumnLayout {
            anchors.fill: parent
            spacing: Theme.largeSpacing
            Controls.Label {
                text: qsTr("Delete Message Permanently?")
                font.bold: true
            }
            Controls.Label {
                Layout.fillWidth: true
                text: qsTr("This will permanently remove the message from the server and cannot be undone.")
                wrapMode: Text.WordWrap
            }
            RowLayout {
                Layout.alignment: Qt.AlignRight
                Controls.Button {
                    text: qsTr("Cancel")
                    onClicked: deletePermConfirmPopup.close()
                }
                Controls.Button {
                    text: qsTr("Delete Permanently")
                    highlighted: true
                    onClicked: {
                        messageController.deleteMessagePermanently(messageController.messageId)
                        deletePermConfirmPopup.close()
                    }
                }
            }
        }
    }
}
