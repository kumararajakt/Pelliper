import QtQuick
import QtQuick.Controls as Controls
import QtQuick.Dialogs
import QtQuick.Layouts
import org.kde.kirigami as Kirigami

Kirigami.Dialog {
    id: composer
    title: i18n("New Message")
    width: 660
    height: 540
    padding: Kirigami.Units.largeSpacing
    standardButtons: Kirigami.Dialog.NoButton

    property double accountId: 1
    property double draftId: 0
    property bool dirty: false
    property string draftStatusText: ""
    property var attachmentsList: []
    property bool showCcBcc: false
    property bool richTextMode: false

    signal sendRequested(var accountId, string to, string cc, string bcc, string subject, string body, var attachments)

    function defaultAccountId(accId) {
        if (accId > 0) return accId
        const list = accountController.accounts
        return list.length > 0 ? list[0].id : 1
    }

    function syncFromCombo() {
        const list = accountController.accounts
        for (let i = 0; i < list.length; ++i) {
            if (list[i].id === composer.accountId) {
                fromCombo.currentIndex = i
                return
            }
        }
        if (list.length > 0) {
            fromCombo.currentIndex = 0
            composer.accountId = list[0].id
        }
    }

    function signatureForAccount(accId) {
        const list = accountController.accounts
        for (let i = 0; i < list.length; ++i) {
            if (list[i].id === accId && list[i].signature && list[i].signature.length > 0) {
                return "\n\n-- \n" + list[i].signature
            }
        }
        return ""
    }

    Timer {
        id: draftAutoSaveTimer
        interval: 5000
        onTriggered: {
            if (composer.opened && composer.dirty) {
                composer.dirty = false
                messageController.saveDraft(
                    composer.draftId,
                    composer.accountId,
                    toField.text.trim(),
                    ccField.text.trim(),
                    bccField.text.trim(),
                    subjectField.text,
                    bodyArea.text
                )
            }
        }
    }

    Connections {
        target: messageController
        function onDraftSaved(id) {
            composer.draftId = id
            composer.draftStatusText = i18n("Draft saved")
        }
    }

    function openCompose(accId) {
        accountId = defaultAccountId(accId)
        syncFromCombo()
        draftId = 0
        dirty = false
        draftStatusText = ""
        title = i18n("New Message")
        toField.text = ""
        ccField.text = ""
        bccField.text = ""
        showCcBcc = false
        subjectField.text = ""
        bodyArea.text = signatureForAccount(accountId)
        attachmentsList = []
        open()
        toField.forceActiveFocus()
    }

    function openReply(accId, senderAddr, senderName, subj, dateStr, origBody) {
        accountId = defaultAccountId(accId)
        syncFromCombo()
        draftId = 0
        dirty = false
        draftStatusText = ""
        title = i18n("Reply")
        toField.text = senderAddr
        ccField.text = ""
        bccField.text = ""
        showCcBcc = false
        subjectField.text = subj.toLowerCase().startsWith("re:") ? subj : ("Re: " + subj)
        bodyArea.text = signatureForAccount(accountId) + "\n\nOn " + dateStr + ", " + senderName + " wrote:\n> " + origBody.replace(/\n/g, "\n> ")
        attachmentsList = []
        open()
        bodyArea.cursorPosition = 0
        bodyArea.forceActiveFocus()
    }

    function openReplyAll(accId, senderAddr, ccStr, senderName, subj, dateStr, origBody) {
        openReply(accId, senderAddr, senderName, subj, dateStr, origBody)
        title = i18n("Reply All")
        if (ccStr.length > 0) {
            ccField.text = ccStr
            showCcBcc = true
        }
    }

    function openForward(accId, senderName, toStr, subj, dateStr, origBody, origAttachments) {
        accountId = defaultAccountId(accId)
        syncFromCombo()
        draftId = 0
        dirty = false
        draftStatusText = ""
        title = i18n("Forward")
        toField.text = ""
        ccField.text = ""
        bccField.text = ""
        showCcBcc = false
        subjectField.text = subj.toLowerCase().startsWith("fwd:") ? subj : ("Fwd: " + subj)
        bodyArea.text = signatureForAccount(accountId)
            + "\n\n---------- Forwarded message ---------\n"
            + "From: " + senderName + "\n"
            + "Date: " + dateStr + "\n"
            + "Subject: " + subj + "\n"
            + "To: " + toStr + "\n\n"
            + origBody
        attachmentsList = origAttachments || []
        open()
        toField.forceActiveFocus()
    }

    FileDialog {
        id: filePicker
        fileMode: FileDialog.OpenFiles
        onAccepted: {
            const next = composer.attachmentsList.slice()
            for (let i = 0; i < selectedFiles.length; ++i) {
                const path = selectedFiles[i].toString().replace("file://", "")
                const name = path.split("/").pop()
                next.push({ "filename": name, "local_path": path })
            }
            composer.attachmentsList = next
        }
    }

    ColumnLayout {
        spacing: Kirigami.Units.smallSpacing

        RowLayout {
            Layout.fillWidth: true
            visible: accountController.accountCount > 1
            Controls.Label { text: i18n("From:"); Layout.preferredWidth: 58 }
            Controls.ComboBox {
                id: fromCombo
                Layout.fillWidth: true
                model: accountController.accounts
                textRole: "email"
                displayText: {
                    const acc = accountController.accounts[currentIndex]
                    if (!acc) return ""
                    return acc.display_name && acc.display_name.length > 0
                        ? (acc.display_name + " <" + acc.email + ">")
                        : acc.email
                }
                onActivated: (idx) => {
                    const acc = accountController.accounts[idx]
                    if (acc) {
                        composer.accountId = acc.id
                    }
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            Controls.Label { text: i18n("To:"); Layout.preferredWidth: 58 }
            Controls.TextField {
                id: toField
                Layout.fillWidth: true
                placeholderText: i18n("recipient@example.com")
                onTextChanged: {
                    const lastPart = text.split(",").pop().trim()
                    if (lastPart.length > 0) {
                        messageController.suggestContacts(lastPart)
                    } else {
                        contactPopup.close()
                    }
                }
            }
            Controls.Button {
                flat: true
                text: composer.showCcBcc ? i18n("Hide Cc/Bcc") : i18n("Cc/Bcc")
                onClicked: composer.showCcBcc = !composer.showCcBcc
            }
        }

        Controls.Popup {
            id: contactPopup
            parent: toField
            x: 0
            y: toField.height + 2
            width: toField.width
            padding: 0
            contentItem: ListView {
                implicitHeight: Math.min(contentHeight, 160)
                model: messageController.contactSuggestions
                delegate: Controls.ItemDelegate {
                    width: ListView.view.width
                    text: modelData.name && modelData.name.length > 0
                        ? (modelData.name + " <" + modelData.address + ">")
                        : modelData.address
                    onClicked: {
                        const parts = toField.text.split(",")
                        parts.pop()
                        parts.push(" " + modelData.address)
                        toField.text = parts.join(",").replace(/^,\s*/, "").trim() + ", "
                        contactPopup.close()
                        toField.forceActiveFocus()
                    }
                }
            }
        }

        Connections {
            target: messageController
            function onContactSuggestionsChanged() {
                const lastPart = toField.text.split(",").pop().trim()
                if (toField.activeFocus && lastPart.length > 0 && messageController.contactSuggestions.length > 0) {
                    contactPopup.open()
                } else {
                    contactPopup.close()
                }
            }
        }

        RowLayout {
            visible: composer.showCcBcc
            Layout.fillWidth: true
            Controls.Label { text: i18n("Cc:"); Layout.preferredWidth: 58 }
            Controls.TextField { id: ccField; Layout.fillWidth: true }
        }

        RowLayout {
            visible: composer.showCcBcc
            Layout.fillWidth: true
            Controls.Label { text: i18n("Bcc:"); Layout.preferredWidth: 58 }
            Controls.TextField { id: bccField; Layout.fillWidth: true }
        }

        RowLayout {
            Layout.fillWidth: true
            Controls.Label { text: i18n("Subject:"); Layout.preferredWidth: 58 }
            Controls.TextField {
                id: subjectField
                Layout.fillWidth: true
                placeholderText: i18n("Subject")
                onTextChanged: { composer.dirty = true; draftAutoSaveTimer.restart() }
            }
        }

        Flow {
            visible: composer.attachmentsList.length > 0
            Layout.fillWidth: true
            spacing: Kirigami.Units.smallSpacing
            Repeater {
                model: composer.attachmentsList
                delegate: Kirigami.Chip {
                    text: modelData.filename || i18n("Attachment")
                    onRemoved: {
                        const next = composer.attachmentsList.slice()
                        next.splice(index, 1)
                        composer.attachmentsList = next
                    }
                }
            }
        }

        Controls.ToolBar {
            Layout.fillWidth: true
            RowLayout {
                anchors.fill: parent
                Controls.ToolButton {
                    icon.name: "format-text-bold"
                    Controls.ToolTip.text: i18n("Bold")
                    onClicked: bodyArea.insert(bodyArea.cursorPosition, "**bold**")
                }
                Controls.ToolButton {
                    icon.name: "format-text-italic"
                    Controls.ToolTip.text: i18n("Italic")
                    onClicked: bodyArea.insert(bodyArea.cursorPosition, "*italic*")
                }
                Controls.ToolButton {
                    icon.name: "format-list-unordered"
                    Controls.ToolTip.text: i18n("Bullet List")
                    onClicked: bodyArea.insert(bodyArea.cursorPosition, "\n- ")
                }
                Item { Layout.fillWidth: true }
                Controls.Switch {
                    text: i18n("Rich Text")
                    checked: composer.richTextMode
                    onToggled: composer.richTextMode = checked
                }
            }
        }

        Controls.ScrollView {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.minimumHeight: 220
            Controls.TextArea {
                id: bodyArea
                wrapMode: TextEdit.Wrap
                textFormat: composer.richTextMode ? TextEdit.RichText : TextEdit.PlainText
                placeholderText: i18n("Write your message…")
                onTextChanged: { composer.dirty = true; draftAutoSaveTimer.restart() }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            Controls.Button {
                icon.name: "mail-attachment"
                text: i18n("Attach…")
                onClicked: filePicker.open()
            }
            Controls.Label {
                text: composer.draftStatusText
                opacity: 0.65
                font.pointSize: Kirigami.Theme.smallFont.pointSize
            }
            Item { Layout.fillWidth: true }
            Controls.Button {
                text: i18n("Discard")
                onClicked: {
                    draftAutoSaveTimer.stop()
                    messageController.discardDraft(composer.draftId)
                    composer.close()
                }
            }
            Controls.Button {
                highlighted: true
                icon.name: "mail-send"
                text: i18n("Send")
                enabled: toField.text.trim().length > 0
                onClicked: {
                    draftAutoSaveTimer.stop()
                    messageController.discardDraft(composer.draftId)
                    composer.sendRequested(
                        composer.accountId,
                        toField.text.trim(),
                        ccField.text.trim(),
                        bccField.text.trim(),
                        subjectField.text,
                        bodyArea.text,
                        composer.attachmentsList
                    )
                    composer.close()
                }
            }
        }
    }
}
