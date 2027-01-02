import QtQuick
import QtQuick.Controls as Controls
import QtQuick.Dialogs
import QtQuick.Layouts
import com.pelliper.app
import "../components"

Controls.ApplicationWindow {
    id: composer
    title: qsTr("New Message")
    width: 700
    height: 560
    color: Theme.backgroundColor

    function open() {
        show()
        raise()
        requestActivate()
    }

    property double accountId: 1
    property double draftId: 0
    property bool dirty: false
    property string draftStatusText: ""
    property var attachmentsList: []
    property bool showCcBcc: false
    property bool richTextMode: false
    property bool shrinkImages: true
    property var spellErrors: []

    function wrapSelection(prefix, suffix) {
        const s = bodyArea.selectionStart
        const e = bodyArea.selectionEnd
        const txt = bodyArea.text
        if (e > s) {
            bodyArea.text = txt.slice(0, s) + prefix + txt.slice(s, e) + suffix + txt.slice(e)
            bodyArea.cursorPosition = e + prefix.length + suffix.length
        } else {
            bodyArea.text = txt.slice(0, bodyArea.cursorPosition) + prefix + suffix + txt.slice(bodyArea.cursorPosition)
            bodyArea.cursorPosition += prefix.length
        }
        bodyArea.forceActiveFocus()
    }

    function insertSignature(sigBody) {
        if (!sigBody || sigBody.trim().length === 0) return
        const sep = appSettings.signatureSeparator ? "\n\n-- \n" : "\n\n"
        bodyArea.text += sep + sigBody
    }

    function performSend() {
        draftAutoSaveTimer.stop()
        messageController.discardDraft(composer.draftId)
        const nowSec = Math.floor(Date.now() / 1000)
        let sendAfter = 0
        if (sendLaterCombo.currentIndex === 1) {
            sendAfter = nowSec + 3600
        } else if (sendLaterCombo.currentIndex === 2) {
            sendAfter = nowSec + 86400
        }
        composer.sendRequested(
            composer.accountId,
            toField.text.trim(),
            ccField.text.trim(),
            bccField.text.trim(),
            subjectField.text,
            bodyArea.text,
            composer.attachmentsList,
            0,
            sendAfter,
            receiptCheck.checked,
            pgpSignCheck.checked,
            pgpEncryptCheck.checked
        )
        composer.close()
    }

    signal sendRequested(var accountId, string to, string cc, string bcc, string subject, string body, var attachments, var identityId, var sendAfter, bool requestReadReceipt, bool pgpSign, bool pgpEncrypt)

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
            composer.draftStatusText = qsTr("Draft saved")
        }
        function onContactSuggestionsChanged() {
            const lastPart = toField.text.split(",").pop().trim()
            if (toField.activeFocus && lastPart.length > 0 && messageController.contactSuggestions.length > 0) {
                contactPopup.open()
            } else {
                contactPopup.close()
            }
        }
    }

    function openCompose(accId, initialTo) {
        accountId = defaultAccountId(accId)
        syncFromCombo()
        draftId = 0
        dirty = false
        draftStatusText = ""
        title = qsTr("New Message")
        toField.text = initialTo || ""
        ccField.text = ""
        bccField.text = ""
        showCcBcc = false
        subjectField.text = ""
        bodyArea.text = signatureForAccount(accountId)
        attachmentsList = []
        open()
        if (toField.text.length > 0) {
            subjectField.forceActiveFocus()
        } else {
            toField.forceActiveFocus()
        }
    }

    function openReply(accId, senderAddr, senderName, subj, dateStr, origBody) {
        accountId = defaultAccountId(accId)
        syncFromCombo()
        draftId = 0
        dirty = false
        draftStatusText = ""
        title = qsTr("Reply")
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
        title = qsTr("Reply All")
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
        title = qsTr("Forward")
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

    function openEditAsNew(accId, toStr, ccStr, subj, origBody) {
        accountId = defaultAccountId(accId)
        syncFromCombo()
        draftId = 0
        dirty = false
        draftStatusText = ""
        title = qsTr("Edit as New")
        toField.text = toStr || ""
        ccField.text = ccStr || ""
        bccField.text = ""
        showCcBcc = (ccStr || "").length > 0
        subjectField.text = subj || ""
        bodyArea.text = origBody || ""
        attachmentsList = []
        open()
        toField.forceActiveFocus()
    }

    FileDialog {
        id: filePicker
        fileMode: FileDialog.OpenFiles
        onAccepted: {
            const next = composer.attachmentsList.slice()
            for (let i = 0; i < selectedFiles.length; ++i) {
                let path = decodeURIComponent(selectedFiles[i].toString().replace(/^file:\/\//, ""))
                if (composer.shrinkImages && /\.(jpe?g|png|webp)$/i.test(path)) {
                    path = appSettings.shrinkImageAttachment(path)
                }
                const name = path.split("/").pop()
                next.push({ "filename": name, "local_path": path })
            }
            composer.attachmentsList = next
        }
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: Theme.largeSpacing
        spacing: Theme.smallSpacing

        RowLayout {
            Layout.fillWidth: true
            visible: accountController.accountCount > 1
            Controls.Label { text: qsTr("From:"); Layout.preferredWidth: 58 }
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
            Controls.Label { text: qsTr("To:"); Layout.preferredWidth: 58 }
            Controls.TextField {
                id: toField
                Layout.fillWidth: true
                placeholderText: qsTr("recipient@example.com")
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
                text: composer.showCcBcc ? qsTr("Hide Cc/Bcc") : qsTr("Cc/Bcc")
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

        RowLayout {
            visible: composer.showCcBcc
            Layout.fillWidth: true
            Controls.Label { text: qsTr("Cc:"); Layout.preferredWidth: 58 }
            Controls.TextField { id: ccField; Layout.fillWidth: true }
        }

        RowLayout {
            visible: composer.showCcBcc
            Layout.fillWidth: true
            Controls.Label { text: qsTr("Bcc:"); Layout.preferredWidth: 58 }
            Controls.TextField { id: bccField; Layout.fillWidth: true }
        }

        RowLayout {
            Layout.fillWidth: true
            Controls.Label { text: qsTr("Subject:"); Layout.preferredWidth: 58 }
            Controls.TextField {
                id: subjectField
                Layout.fillWidth: true
                placeholderText: qsTr("Subject")
                onTextChanged: { composer.dirty = true; draftAutoSaveTimer.restart() }
            }
        }

        // Formatting, Signature & Spell Check Toolbar
        RowLayout {
            Layout.fillWidth: true
            spacing: 4
            Controls.ToolButton {
                text: "B"
                font.bold: true
                onClicked: composer.wrapSelection("**", "**")
                ActionToolTip { text: qsTr("Bold") }
            }
            Controls.ToolButton {
                text: "I"
                font.italic: true
                onClicked: composer.wrapSelection("*", "*")
                ActionToolTip { text: qsTr("Italic") }
            }
            Controls.ToolButton {
                text: "</>"
                onClicked: composer.wrapSelection("`", "`")
                ActionToolTip { text: qsTr("Code") }
            }
            Controls.ToolButton {
                text: "❝"
                onClicked: composer.wrapSelection("\n> ", "")
                ActionToolTip { text: qsTr("Quote") }
            }
            Controls.ToolButton {
                text: "•"
                onClicked: composer.wrapSelection("\n- ", "")
                ActionToolTip { text: qsTr("Bullet List") }
            }
            Controls.ToolButton {
                visible: appSettings.spellCheckEnabled
                text: qsTr("Spellcheck")
                onClicked: composer.spellErrors = appSettings.checkSpelling(bodyArea.text)
            }
            Controls.Label {
                visible: composer.spellErrors.length > 0
                text: qsTr("%1 misspelled: %2").arg(composer.spellErrors.length).arg(composer.spellErrors.slice(0, 4).join(", "))
                color: Theme.negativeTextColor
                font.pointSize: Theme.smallFont.pointSize
                elide: Text.ElideRight
                Layout.maximumWidth: 200
            }
            Item { Layout.fillWidth: true }
            Controls.CheckBox {
                text: qsTr("Shrink Images")
                checked: composer.shrinkImages
                onToggled: composer.shrinkImages = checked
            }
            Controls.ComboBox {
                visible: appSettings.namedSignatures.length > 0
                model: [qsTr("Insert Signature…")].concat(appSettings.namedSignatures.map(s => s.name))
                currentIndex: 0
                onActivated: (idx) => {
                    if (idx > 0) {
                        composer.insertSignature(appSettings.namedSignatures[idx - 1].body)
                        currentIndex = 0
                    }
                }
            }
        }

        Flow {
            visible: composer.attachmentsList.length > 0
            Layout.fillWidth: true
            spacing: Theme.smallSpacing
            Repeater {
                model: composer.attachmentsList
                delegate: Rectangle {
                    radius: height / 2
                    color: Theme.alternateBackgroundColor
                    border.width: 1
                    border.color: Theme.separatorColor
                    implicitWidth: chipRow.implicitWidth + Theme.largeSpacing * 2
                    implicitHeight: chipRow.implicitHeight + Theme.smallSpacing

                    RowLayout {
                        id: chipRow
                        anchors.centerIn: parent
                        spacing: Theme.smallSpacing
                        Controls.Label {
                            text: modelData.filename || qsTr("Attachment")
                            font.pointSize: Theme.smallFont.pointSize
                        }
                        Controls.ToolButton {
                            text: "×"
                            padding: 0
                            implicitWidth: 18
                            implicitHeight: 18
                            onClicked: {
                                const next = composer.attachmentsList.slice()
                                next.splice(index, 1)
                                composer.attachmentsList = next
                            }
                        }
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
                    Controls.ToolTip.text: qsTr("Bold")
                    onClicked: bodyArea.insert(bodyArea.cursorPosition, "**bold**")
                }
                Controls.ToolButton {
                    icon.name: "format-text-italic"
                    Controls.ToolTip.text: qsTr("Italic")
                    onClicked: bodyArea.insert(bodyArea.cursorPosition, "*italic*")
                }
                Controls.ToolButton {
                    icon.name: "format-list-unordered"
                    Controls.ToolTip.text: qsTr("Bullet List")
                    onClicked: bodyArea.insert(bodyArea.cursorPosition, "\n- ")
                }
                Item { Layout.fillWidth: true }
                Controls.Switch {
                    text: qsTr("Rich Text")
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
                placeholderText: qsTr("Write your message…")
                onTextChanged: { composer.dirty = true; draftAutoSaveTimer.restart() }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            Controls.Button {
                icon.name: "mail-attachment"
                text: qsTr("Attach…")
                onClicked: filePicker.open()
            }
            Controls.Label {
                text: composer.draftStatusText
                opacity: 0.65
                font.pointSize: Theme.smallFont.pointSize
            }
            Item { Layout.fillWidth: true }
            Controls.Button {
                text: qsTr("Discard")
                onClicked: {
                    draftAutoSaveTimer.stop()
                    messageController.discardDraft(composer.draftId)
                    composer.close()
                }
            }
            Controls.CheckBox {
                id: pgpSignCheck
                text: qsTr("PGP Sign")
                checked: false
            }
            Controls.CheckBox {
                id: pgpEncryptCheck
                text: qsTr("PGP Encrypt")
                checked: false
            }
            Controls.CheckBox {
                id: receiptCheck
                text: qsTr("Read Receipt")
                checked: false
            }
            Controls.ComboBox {
                id: sendLaterCombo
                model: [qsTr("Send Now"), qsTr("In 1 Hour"), qsTr("Tomorrow")]
                currentIndex: 0
            }
            Controls.Button {
                highlighted: true
                palette.buttonText: Theme.highlightedTextColor
                palette.brightText: Theme.highlightedTextColor
                icon.name: "mail-send"
                icon.color: Theme.highlightedTextColor
                text: sendLaterCombo.currentIndex > 0 ? qsTr("Schedule") : qsTr("Send")
                contentItem: Controls.Label {
                    text: parent.text
                    font: parent.font
                    color: Theme.highlightedTextColor
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                    elide: Text.ElideRight
                }
                enabled: toField.text.trim().length > 0
                onClicked: {
                    if (appSettings.attachmentReminder
                        && composer.attachmentsList.length === 0
                        && /\b(attach|attached|attachment|attachments|enclosed|resume|cv|pdf)\b/i.test(bodyArea.text)) {
                        attachmentReminderPopup.open()
                        return
                    }
                    composer.performSend()
                }
            }
        }
    }

    DropArea {
        anchors.fill: parent
        onDropped: (drop) => {
            if (!drop.hasUrls) return
            const next = composer.attachmentsList.slice()
            for (let i = 0; i < drop.urls.length; ++i) {
                const raw = drop.urls[i].toString()
                if (!raw.startsWith("file://")) continue
                const path = decodeURIComponent(raw.replace(/^file:\/\//, ""))
                const name = path.split("/").pop()
                next.push({ "filename": name, "local_path": path })
            }
            composer.attachmentsList = next
            composer.markDirty()
        }
    }

    Controls.Popup {
        id: attachmentReminderPopup
        modal: true
        anchors.centerIn: Controls.Overlay.overlay
        width: 380
        padding: Theme.largeSpacing

        ColumnLayout {
            anchors.fill: parent
            spacing: Theme.largeSpacing
            Controls.Label {
                text: qsTr("Did you forget an attachment?")
                font.bold: true
            }
            Controls.Label {
                Layout.fillWidth: true
                text: qsTr("Your message mentions an attachment, but no files are attached.")
                wrapMode: Text.WordWrap
            }
            RowLayout {
                Layout.alignment: Qt.AlignRight
                Controls.Button {
                    text: qsTr("Attach File…")
                    onClicked: {
                        attachmentReminderPopup.close()
                        filePicker.open()
                    }
                }
                Controls.Button {
                    text: qsTr("Send Anyway")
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
                        attachmentReminderPopup.close()
                        composer.performSend()
                    }
                }
            }
        }
    }
}
