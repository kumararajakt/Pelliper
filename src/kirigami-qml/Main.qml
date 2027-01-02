import QtQuick
import QtQuick.Controls as Controls
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import com.pelliper.app

Kirigami.ApplicationWindow {
    id: root
    title: i18n("Pelliper")
    width: appSettings.windowWidth
    height: appSettings.windowHeight
    visibility: appSettings.windowMaximized ? Window.Maximized : Window.Windowed
    minimumWidth: 320
    minimumHeight: 420

    function saveWindowState() {
        if (!visible) {
            return
        }
        const isMax = (visibility === Window.Maximized)
        appSettings.windowMaximized = isMax
        if (!isMax && visibility !== Window.FullScreen && width >= minimumWidth && height >= minimumHeight) {
            appSettings.windowWidth = width
            appSettings.windowHeight = height
        }
    }

    Timer {
        id: windowSaveTimer
        interval: 250
        onTriggered: root.saveWindowState()
    }

    onWidthChanged: windowSaveTimer.restart()
    onHeightChanged: windowSaveTimer.restart()
    onVisibilityChanged: windowSaveTimer.restart()
    Component.onDestruction: saveWindowState()

    function openComposer() {
        composerDialog.openCompose(messageController.accountId)
    }

    function openMailto(to, subject, body) {
        composerDialog.openEditAsNew(messageController.accountId, to || "", "", subject || "", body || "")
    }

    function openViewerWindow() {
        const comp = Qt.createComponent("com.pelliper.app", "ViewerWindow")
        if (comp.status === Component.Ready) {
            comp.createObject(root, {
                "selectedFolderId": root.selectedFolderId,
                "selectedFolderRole": root.selectedFolderRole
            })
        }
    }

    function openCalendarWindow() {
        if (!appSettings.launchCalendarApp()) {
            root.showPassiveNotification(i18n("Unable to launch Pelliper Calendar"), "long")
        }
    }

    function openContactsWindow() {
        if (!appSettings.launchContactsApp()) {
            root.showPassiveNotification(i18n("Unable to launch Pelliper Contacts"), "long")
        }
    }

    function isTextInputFocused() {
        const item = activeFocusItem
        return item && (item.toString().indexOf("TextField") >= 0 || item.toString().indexOf("TextArea") >= 0 || item.toString().indexOf("SearchField") >= 0)
    }

    onClosing: (close) => {
        saveWindowState()
        if (appSettings.closeToTray) {
            close.accepted = false
            root.hide()
        } else {
            Qt.quit()
        }
    }

    menuBar: AppMenuBar {
        onNewMessageRequested: composerDialog.openCompose(messageController.accountId)
        onNewViewerWindowRequested: root.openViewerWindow()
        onCalendarRequested: root.openCalendarWindow()
        onContactsRequested: root.openContactsWindow()
        onAddAccountRequested: {
            accountSetupDialog.resetWizard()
            accountSetupDialog.open()
        }
        onSettingsRequested: settingsDialog.open()
        onAboutRequested: aboutDialog.open()
    }

    AccountSetupDialog {
        id: accountSetupDialog
    }

    ComposerDialog {
        id: composerDialog
        onSendRequested: (accountId, to, cc, bcc, subject, body, attachments, identityId, sendAfter, requestReadReceipt, pgpSign, pgpEncrypt) => {
            const delay = sendAfter > 0 ? 0 : appSettings.undoSendSecs
            if (delay <= 0) {
                messageController.sendMessage(accountId, to, cc, bcc, subject, body, attachments, identityId, sendAfter, requestReadReceipt, pgpSign, pgpEncrypt)
                return
            }
            undoSendTimer.pendingPayload = {
                "accountId": accountId,
                "to": to,
                "cc": cc,
                "bcc": bcc,
                "subject": subject,
                "body": body,
                "attachments": attachments,
                "identityId": identityId,
                "sendAfter": sendAfter,
                "requestReadReceipt": requestReadReceipt,
                "pgpSign": pgpSign,
                "pgpEncrypt": pgpEncrypt
            }
            undoSendTimer.interval = delay * 1000
            undoSendTimer.restart()
            root.showPassiveNotification(
                i18n("Sending in %1s…", delay),
                delay * 1000,
                i18n("Undo"),
                function() {
                    undoSendTimer.stop()
                    undoSendTimer.pendingPayload = null
                    root.showPassiveNotification(i18n("Send cancelled"), "short")
                    composerDialog.open()
                }
            )
        }
    }

    Timer {
        id: undoSendTimer
        property var pendingPayload: null
        onTriggered: {
            if (pendingPayload) {
                const p = pendingPayload
                pendingPayload = null
                messageController.sendMessage(p.accountId, p.to, p.cc, p.bcc, p.subject, p.body, p.attachments, p.identityId || 0, p.sendAfter || 0, !!p.requestReadReceipt, !!p.pgpSign, !!p.pgpEncrypt)
            }
        }
    }

    Connections {
        target: calendarController
        function onEventReminder(eventId, title, startTs) {
            root.showPassiveNotification(i18n("Upcoming event: %1", title), "long")
        }
    }

    Connections {
        target: messageController
        function onOutboxStatus(status, error) {
            if (status === "queued") {
                root.showPassiveNotification(i18n("Sending message…"), "short")
            } else if (status === "scheduled") {
                root.showPassiveNotification(i18n("Message scheduled to send later"), "short")
            } else if (status === "sent") {
                root.showPassiveNotification(i18n("Message sent"), "short")
            } else if (status === "failed" || status === "retrying") {
                root.showPassiveNotification(i18n("Send issue: %1", error), "long")
            }
        }
        function onUnsubscribeCompleted(unsubscribed, method, targetOrUrl, error) {
            if (error && error.length > 0) {
                root.showPassiveNotification(i18n("Unsubscribe failed: %1", error), "long")
            } else if (unsubscribed) {
                root.showPassiveNotification(i18n("Unsubscribed via %1", method), "short")
            } else {
                root.showPassiveNotification(i18n("Opened unsubscribe page in browser"), "short")
            }
        }
        function onReminderTriggered(messageId, subject, kind) {
            const msg = kind === "snooze"
                ? i18n("Snoozed message returned: %1", subject)
                : i18n("Reply reminder: %1", subject)
            root.showPassiveNotification(msg, "long")
        }
        function onPgpDecrypted(verified, plaintext, details, error) {
            if (error && error.length > 0) {
                root.showPassiveNotification(i18n("PGP error: %1", error), "long")
            } else if (verified) {
                root.showPassiveNotification(i18n("PGP signature verified"), "short")
            } else {
                root.showPassiveNotification(i18n("PGP message decrypted"), "short")
            }
        }
        function onAttachmentSaved(path) {
            root.showPassiveNotification(i18n("Saved attachment to %1", path), "short")
        }
        function onAttachmentError(error) {
            root.showPassiveNotification(i18n("Attachment error: %1", error), "long")
        }
    }

    AppShortcuts {
        textInputFocused: root.isTextInputFocused()
        onComposeRequested: composerDialog.openCompose(messageController.accountId)
        onReplyRequested: composerDialog.openReply(
            messageController.accountId,
            messageController.senderAddress,
            messageController.senderName,
            messageController.subject,
            messageController.dateText,
            messageController.textPlain
        )
        onReplyAllRequested: composerDialog.openReplyAll(
            messageController.accountId,
            messageController.senderAddress,
            messageController.ccText,
            messageController.senderName,
            messageController.subject,
            messageController.dateText,
            messageController.textPlain
        )
        onForwardRequested: composerDialog.openForward(
            messageController.accountId,
            messageController.senderName,
            messageController.toText,
            messageController.subject,
            messageController.dateText,
            messageController.textPlain,
            messageController.attachments
        )
        onFocusSearchRequested: {
            if (root.pageStack.currentItem && root.pageStack.currentItem.focusSearch) {
                root.pageStack.currentItem.focusSearch()
            }
        }
        onSettingsRequested: settingsDialog.open()
    }

    SettingsDialog {
        id: settingsDialog
    }

    AboutDialog {
        id: aboutDialog
    }

    property double selectedFolderId: 0
    property string selectedFolderRole: "inbox"
    property bool mobileShowingMessage: false

    Connections {
        target: messageController
        function onMessageRemoved(id) {
            if (!root.wideScreen) {
                root.mobileShowingMessage = false
            }
        }
    }

    globalDrawer: currentViewMode === "main" ? folderDrawer : null

    FolderDrawer {
        id: folderDrawer
        wideScreen: root.wideScreen
        onFolderSelected: (folderId, folderName, folderRole) => {
            root.selectedFolderId = folderId
            root.selectedFolderRole = folderRole
            threadListModel.search("", folderId, false, folderRole)
            if (!root.wideScreen) {
                root.mobileShowingMessage = false
            }
        }
    }

    property string currentViewMode: !accountController.accountsLoaded
        ? "loading"
        : (accountController.accountCount === 0 ? "welcome" : "main")

    onCurrentViewModeChanged: {
        if (pageStack.depth === 0) {
            return
        }
        if (currentViewMode === "loading") {
            pageStack.replace(loadingAccountsPage)
        } else if (currentViewMode === "welcome") {
            pageStack.replace(welcomeAddAccountPage)
        } else {
            pageStack.replace(threePanePage)
        }
    }

    Component {
        id: loadingAccountsPage
        LoadingPage {}
    }

    Component {
        id: welcomeAddAccountPage
        WelcomePage {
            onAddAccountRequested: {
                accountSetupDialog.resetWizard()
                accountSetupDialog.open()
            }
        }
    }

    Component {
        id: threePanePage
        MailPage {
            wideScreen: root.wideScreen
            selectedFolderId: root.selectedFolderId
            selectedFolderRole: root.selectedFolderRole
            mobileShowingMessage: root.mobileShowingMessage
            onFolderSelected: (folderId, folderName, folderRole) => {
                root.selectedFolderId = folderId
                root.selectedFolderRole = folderRole
                threadListModel.search("", folderId, false, folderRole)
            }
            onOpenDrawerRequested: folderDrawer.open()
            onMessageListRequested: root.mobileShowingMessage = false
            onMessageOpened: {
                if (!root.wideScreen) {
                    root.mobileShowingMessage = true
                }
            }
            onReplyRequested: composerDialog.openReply(
                messageController.accountId,
                messageController.senderAddress,
                messageController.senderName,
                messageController.subject,
                messageController.dateText,
                messageController.textPlain
            )
            onReplyAllRequested: composerDialog.openReplyAll(
                messageController.accountId,
                messageController.senderAddress,
                messageController.ccText,
                messageController.senderName,
                messageController.subject,
                messageController.dateText,
                messageController.textPlain
            )
            onForwardRequested: composerDialog.openForward(
                messageController.accountId,
                messageController.senderName,
                messageController.toText,
                messageController.subject,
                messageController.dateText,
                messageController.textPlain,
                messageController.attachments
            )
            onEditAsNewRequested: composerDialog.openEditAsNew(
                messageController.accountId,
                messageController.toText,
                messageController.ccText,
                messageController.subject,
                messageController.textPlain
            )
            onComposeToRequested: (address) => composerDialog.openCompose(messageController.accountId, address)
        }
    }

    pageStack.initialPage: !accountController.accountsLoaded
        ? loadingAccountsPage
        : (accountController.accountCount === 0 ? welcomeAddAccountPage : threePanePage)
}
