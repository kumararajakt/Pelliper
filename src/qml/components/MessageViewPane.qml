import QtQuick
import QtQuick.Controls as Controls
import QtQuick.Dialogs
import QtQuick.Layouts
import org.kde.kirigami as Kirigami

Item {
    id: viewPane

    property bool showBackButton: false
    property bool preferPlainText: false
    property double pendingSaveAttId: 0

    signal backRequested()
    signal replyRequested()
    signal replyAllRequested()
    signal forwardRequested()

    function formatBytes(b) {
        if (!b || b <= 0) return ""
        if (b < 1024) return b + " B"
        if (b < 1048576) return Math.round(b / 1024) + " KB"
        return (b / 1048576).toFixed(1) + " MB"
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
        nameFilters: [i18n("Email Message (*.eml)")]
        onAccepted: messageController.saveEml(selectedFile, rawSourceArea.text)
    }

    FileDialog {
        id: exportPdfDialog
        fileMode: FileDialog.SaveFile
        nameFilters: [i18n("PDF Document (*.pdf)")]
        onAccepted: messageController.exportPdf(selectedFile)
    }

    Connections {
        target: messageController
        function onRawSourceReady(rawText) {
            rawSourceArea.text = rawText
            rawSourceDialog.open()
        }
    }

    Kirigami.Dialog {
        id: rawSourceDialog
        title: i18n("Message Source (.eml)")
        width: 680
        height: 520
        padding: Kirigami.Units.largeSpacing
        standardButtons: Kirigami.Dialog.Close
        customFooterActions: [
            Kirigami.Action {
                text: i18n("Save .eml…")
                icon.name: "document-save-as"
                onTriggered: {
                    saveEmlDialog.currentFile = "message.eml"
                    saveEmlDialog.open()
                }
            }
        ]
        Controls.ScrollView {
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
        anchors.margins: Kirigami.Units.largeSpacing
        visible: messageController.messageId > 0
        spacing: Kirigami.Units.smallSpacing

        // Action Toolbar
        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: false
            spacing: Kirigami.Units.smallSpacing

            Controls.ToolButton {
                visible: viewPane.showBackButton
                icon.name: "go-previous"
                onClicked: viewPane.backRequested()
                Controls.ToolTip.visible: hovered
                Controls.ToolTip.text: i18n("Back")
            }
            Controls.ToolButton {
                icon.name: "mail-reply-sender"
                text: i18n("Reply")
                display: viewPane.showBackButton ? Controls.AbstractButton.IconOnly : Controls.AbstractButton.TextBesideIcon
                onClicked: viewPane.replyRequested()
            }
            Controls.ToolButton {
                icon.name: "mail-reply-all"
                text: i18n("Reply All")
                display: viewPane.showBackButton ? Controls.AbstractButton.IconOnly : Controls.AbstractButton.TextBesideIcon
                onClicked: viewPane.replyAllRequested()
            }
            Controls.ToolButton {
                icon.name: "mail-forward"
                text: i18n("Forward")
                display: viewPane.showBackButton ? Controls.AbstractButton.IconOnly : Controls.AbstractButton.TextBesideIcon
                onClicked: viewPane.forwardRequested()
            }
            Kirigami.Separator {
                Layout.preferredHeight: Kirigami.Units.iconSizes.medium
                Layout.alignment: Qt.AlignVCenter
            }
            Controls.ToolButton {
                icon.name: messageController.starred ? "starred-symbolic" : "non-starred-symbolic"
                text: messageController.starred ? i18n("Starred") : i18n("Star")
                display: viewPane.showBackButton ? Controls.AbstractButton.IconOnly : Controls.AbstractButton.TextBesideIcon
                onClicked: {
                    const nextStar = !messageController.starred
                    messageController.toggleStar(messageController.messageId, nextStar)
                    threadListModel.updateFlagsOptimistic(messageController.messageId, messageController.unread, nextStar)
                }
            }
            Controls.ToolButton {
                icon.name: messageController.unread ? "mail-mark-read" : "mail-mark-unread"
                text: messageController.unread ? i18n("Mark Read") : i18n("Mark Unread")
                display: viewPane.showBackButton ? Controls.AbstractButton.IconOnly : Controls.AbstractButton.TextBesideIcon
                onClicked: {
                    const markRead = messageController.unread
                    messageController.toggleRead(messageController.messageId, markRead)
                    threadListModel.updateFlagsOptimistic(messageController.messageId, !markRead, messageController.starred)
                }
            }
            Controls.ToolButton {
                icon.name: "folder-archive"
                text: i18n("Archive")
                display: viewPane.showBackButton ? Controls.AbstractButton.IconOnly : Controls.AbstractButton.TextBesideIcon
                onClicked: {
                    const id = messageController.messageId
                    messageController.archiveMessage(id)
                    threadListModel.removeMessageOptimistic(id)
                }
            }
            Controls.ToolButton {
                icon.name: "edit-delete"
                text: i18n("Delete")
                display: viewPane.showBackButton ? Controls.AbstractButton.IconOnly : Controls.AbstractButton.TextBesideIcon
                onClicked: {
                    const id = messageController.messageId
                    messageController.deleteMessage(id)
                    threadListModel.removeMessageOptimistic(id)
                }
            }
            Item { Layout.fillWidth: true }
            Controls.ToolButton {
                visible: messageController.textHtml.length > 0 && messageController.textPlain.length > 0
                text: viewPane.preferPlainText ? i18n("HTML") : i18n("Plain Text")
                onClicked: viewPane.preferPlainText = !viewPane.preferPlainText
            }
            Controls.ToolButton {
                icon.name: "application-menu"
                onClicked: moreMenu.popup()
                Controls.Menu {
                    id: moreMenu
                    Controls.MenuItem {
                        text: i18n("View Source / Headers (.eml)…")
                        icon.name: "view-code"
                        onTriggered: messageController.fetchRawSource(messageController.messageId)
                    }
                    Controls.MenuItem {
                        text: i18n("Export as PDF…")
                        icon.name: "application-pdf"
                        onTriggered: {
                            exportPdfDialog.currentFile = "message.pdf"
                            exportPdfDialog.open()
                        }
                    }
                }
            }
        }

        Kirigami.Separator { Layout.fillWidth: true }

        Kirigami.Heading {
            Layout.fillWidth: true
            text: messageController.subject.length > 0 ? messageController.subject : i18n("(No Subject)")
            level: 2
            wrapMode: Text.WordWrap
        }

        RowLayout {
            Layout.fillWidth: true
            Controls.Label {
                Layout.fillWidth: true
                text: i18n("From: %1 <%2>", messageController.senderName, messageController.senderAddress)
                font.bold: true
                elide: Text.ElideRight
            }
            Controls.Label {
                text: messageController.dateText
                opacity: 0.7
            }
        }

        Controls.Label {
            visible: messageController.toText.length > 0
            Layout.fillWidth: true
            text: i18n("To: %1", messageController.toText)
            opacity: 0.75
            elide: Text.ElideRight
        }

        Flow {
            visible: messageController.attachments.length > 0
            Layout.fillWidth: true
            spacing: Kirigami.Units.smallSpacing
            Repeater {
                model: messageController.attachments
                delegate: Kirigami.Chip {
                    closable: false
                    icon.name: "mail-attachment"
                    text: {
                        const sz = viewPane.formatBytes(modelData.size_bytes)
                        return sz.length > 0 ? (modelData.filename + " (" + sz + ")") : modelData.filename
                    }
                    onClicked: messageController.openAttachment(modelData.id)

                    Controls.Menu {
                        id: attMenu
                        Controls.MenuItem {
                            text: i18n("Open")
                            icon.name: "document-open"
                            onTriggered: messageController.openAttachment(modelData.id)
                        }
                        Controls.MenuItem {
                            text: i18n("Save As…")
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
                text: i18n("Save All")
                onClicked: saveAllFolderDialog.open()
            }
        }

        Kirigami.Separator { Layout.fillWidth: true }

        Controls.ScrollView {
            Layout.fillWidth: true
            Layout.fillHeight: true
            visible: messageController.threadMessages.length > 1

            ColumnLayout {
                width: viewPane.width - Kirigami.Units.largeSpacing * 3
                spacing: Kirigami.Units.smallSpacing

                Repeater {
                    model: messageController.threadMessages
                    delegate: Kirigami.AbstractCard {
                        id: threadCard
                        Layout.fillWidth: true
                        property bool isExpanded: modelData.expanded

                        contentItem: ColumnLayout {
                            spacing: Kirigami.Units.smallSpacing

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
                                    font.pointSize: Kirigami.Theme.smallFont.pointSize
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
                                        return i18n("Loading message body…")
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
                spacing: Kirigami.Units.smallSpacing
                Controls.BusyIndicator {
                    Layout.alignment: Qt.AlignHCenter
                    running: parent.parent.visible
                }
                Controls.Label {
                    Layout.alignment: Qt.AlignHCenter
                    text: i18n("Loading message body…")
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
                item.richText = !viewPane.preferPlainText && messageController.textHtml.length > 0
                if (!messageController.bodySynced && messageController.textPlain.length === 0 && messageController.textHtml.length === 0) {
                    item.htmlContent = i18n("Loading message body…")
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

    Kirigami.PlaceholderMessage {
        anchors.centerIn: parent
        visible: messageController.messageId <= 0
        width: parent.width - Kirigami.Units.largeSpacing * 2
        text: i18n("Select a conversation to read")
        icon.name: "mail-read"
    }
}
