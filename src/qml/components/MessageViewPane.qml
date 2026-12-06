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

        // Action Toolbar
        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: false
            spacing: Theme.smallSpacing

            Controls.ToolButton {
                visible: viewPane.showBackButton
                icon.name: "go-previous"
                onClicked: viewPane.backRequested()
                Controls.ToolTip.visible: hovered
                Controls.ToolTip.text: qsTr("Back")
            }
            Controls.ToolButton {
                icon.name: "mail-reply-sender"
                text: qsTr("Reply")
                display: viewPane.showBackButton ? Controls.AbstractButton.IconOnly : Controls.AbstractButton.TextBesideIcon
                onClicked: viewPane.replyRequested()
            }
            Controls.ToolButton {
                icon.name: "mail-reply-all"
                text: qsTr("Reply All")
                display: viewPane.showBackButton ? Controls.AbstractButton.IconOnly : Controls.AbstractButton.TextBesideIcon
                onClicked: viewPane.replyAllRequested()
            }
            Controls.ToolButton {
                icon.name: "mail-forward"
                text: qsTr("Forward")
                display: viewPane.showBackButton ? Controls.AbstractButton.IconOnly : Controls.AbstractButton.TextBesideIcon
                onClicked: viewPane.forwardRequested()
            }
            Rectangle {
                width: 1
                Layout.preferredHeight: Theme.iconSizeMedium
                Layout.alignment: Qt.AlignVCenter
                color: Theme.separatorColor
            }
            Controls.ToolButton {
                icon.name: messageController.starred ? "starred-symbolic" : "non-starred-symbolic"
                text: messageController.starred ? qsTr("Starred") : qsTr("Star")
                display: viewPane.showBackButton ? Controls.AbstractButton.IconOnly : Controls.AbstractButton.TextBesideIcon
                onClicked: {
                    const nextStar = !messageController.starred
                    messageController.toggleStar(messageController.messageId, nextStar)
                    threadListModel.updateFlagsOptimistic(messageController.messageId, messageController.unread, nextStar)
                }
            }
            Controls.ToolButton {
                icon.name: messageController.unread ? "mail-mark-read" : "mail-mark-unread"
                text: messageController.unread ? qsTr("Mark Read") : qsTr("Mark Unread")
                display: viewPane.showBackButton ? Controls.AbstractButton.IconOnly : Controls.AbstractButton.TextBesideIcon
                onClicked: {
                    const markRead = messageController.unread
                    messageController.toggleRead(messageController.messageId, markRead)
                    threadListModel.updateFlagsOptimistic(messageController.messageId, !markRead, messageController.starred)
                }
            }
            Controls.ToolButton {
                icon.name: "folder-archive"
                text: qsTr("Archive")
                display: viewPane.showBackButton ? Controls.AbstractButton.IconOnly : Controls.AbstractButton.TextBesideIcon
                onClicked: {
                    const id = messageController.messageId
                    messageController.archiveMessage(id)
                    threadListModel.removeMessageOptimistic(id)
                }
            }
            Controls.ToolButton {
                icon.name: "edit-delete"
                text: qsTr("Delete")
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
                text: viewPane.preferPlainText ? qsTr("HTML") : qsTr("Plain Text")
                onClicked: viewPane.preferPlainText = !viewPane.preferPlainText
            }
            Controls.ToolButton {
                icon.name: "application-menu"
                onClicked: moreMenu.popup()
                Controls.Menu {
                    id: moreMenu
                    Controls.MenuItem {
                        text: qsTr("View Source / Headers (.eml)…")
                        icon.name: "view-code"
                        onTriggered: messageController.fetchRawSource(messageController.messageId)
                    }
                    Controls.MenuItem {
                        text: qsTr("Export as PDF…")
                        icon.name: "application-pdf"
                        onTriggered: {
                            exportPdfDialog.currentFile = "message.pdf"
                            exportPdfDialog.open()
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

        Controls.Label {
            Layout.fillWidth: true
            text: messageController.subject.length > 0 ? messageController.subject : qsTr("(No Subject)")
            font.bold: true
            font.pixelSize: Math.round(Theme.defaultFont.pixelSize > 0 ? Theme.defaultFont.pixelSize * 1.25 : 16)
            wrapMode: Text.WordWrap
        }

        RowLayout {
            Layout.fillWidth: true
            Controls.Label {
                Layout.fillWidth: true
                text: qsTr("From: %1 <%2>").arg(messageController.senderName).arg(messageController.senderAddress)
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
            text: qsTr("To: %1").arg(messageController.toText)
            opacity: 0.75
            elide: Text.ElideRight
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
}
