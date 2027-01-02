import QtQuick
import QtQuick.Controls as Controls
import QtQuick.Layouts
import com.pelliper.app
import "components"
import "pages"
import "dialogs"

Controls.ApplicationWindow {
    id: root
    title: qsTr("Pelliper")
    color: Theme.backgroundColor
    width: appSettings.windowWidth
    height: appSettings.windowHeight
    visibility: appSettings.windowMaximized ? Window.Maximized : Window.Windowed
    minimumWidth: 320
    minimumHeight: 420

    readonly property bool wideScreen: width >= 720
    property double selectedFolderId: 0
    property string selectedFolderRole: "inbox"
    property bool mobileShowingMessage: false

    readonly property string currentViewMode: !accountController.accountsLoaded
        ? "loading"
        : (accountController.accountCount === 0 ? "welcome" : "main")

    function showPassiveNotification(text, duration, actionText, callback) {
        toastBanner.show(text, duration, actionText, callback)
    }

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
        const comp = Qt.createComponent("windows/ViewerWindow.qml")
        if (comp.status === Component.Ready) {
            comp.createObject(root, {
                "selectedFolderId": root.selectedFolderId,
                "selectedFolderRole": root.selectedFolderRole
            })
        }
    }

    function openCalendarWindow() {
        if (!appSettings.launchCalendarApp()) {
            root.showPassiveNotification(qsTr("Unable to launch Pelliper Calendar"), "long")
        }
    }

    function openContactsWindow() {
        if (!appSettings.launchContactsApp()) {
            root.showPassiveNotification(qsTr("Unable to launch Pelliper Contacts"), "long")
        }
    }

    function isTextInputFocused() {
        const item = activeFocusItem
        return item && (item.toString().indexOf("TextField") >= 0
                        || item.toString().indexOf("TextArea") >= 0
                        || item.toString().indexOf("SearchField") >= 0)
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

    AppMenuBar {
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
                qsTr("Sending in %1s…").arg(delay),
                delay * 1000,
                qsTr("Undo"),
                function() {
                    undoSendTimer.stop()
                    undoSendTimer.pendingPayload = null
                    root.showPassiveNotification(qsTr("Send cancelled"), "short")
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
            root.showPassiveNotification(qsTr("Upcoming event: %1").arg(title), "long")
        }
    }

    Connections {
        target: messageController
        function onOutboxStatus(status, error) {
            if (status === "queued") {
                root.showPassiveNotification(qsTr("Sending message…"), "short")
            } else if (status === "scheduled") {
                root.showPassiveNotification(qsTr("Message scheduled to send later"), "short")
            } else if (status === "sent") {
                root.showPassiveNotification(qsTr("Message sent"), "short")
            } else if (status === "failed" || status === "retrying") {
                root.showPassiveNotification(qsTr("Send issue: %1").arg(error), "long")
            }
        }
        function onUnsubscribeCompleted(unsubscribed, method, targetOrUrl, error) {
            if (error && error.length > 0) {
                root.showPassiveNotification(qsTr("Unsubscribe failed: %1").arg(error), "long")
            } else if (unsubscribed) {
                root.showPassiveNotification(qsTr("Unsubscribed via %1").arg(method), "short")
            } else {
                root.showPassiveNotification(qsTr("Opened unsubscribe page in browser"), "short")
            }
        }
        function onReminderTriggered(messageId, subject, kind) {
            const label = kind === "snooze" ? qsTr("Snoozed message returned: %1") : qsTr("Reply reminder: %1")
            root.showPassiveNotification(label.arg(subject), "long")
        }
        function onPgpDecrypted(verified, plaintext, details, error) {
            if (error && error.length > 0) {
                root.showPassiveNotification(qsTr("PGP error: %1").arg(error), "long")
            } else if (verified) {
                root.showPassiveNotification(qsTr("PGP signature verified"), "short")
            } else {
                root.showPassiveNotification(qsTr("PGP message decrypted"), "short")
            }
        }
        function onAttachmentSaved(path) {
            root.showPassiveNotification(qsTr("Saved attachment to %1").arg(path), "short")
        }
        function onAttachmentError(error) {
            root.showPassiveNotification(qsTr("Attachment error: %1").arg(error), "long")
        }
        function onMessageRemoved(id) {
            if (!root.wideScreen) {
                root.mobileShowingMessage = false
            }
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
            if (mainStack.currentItem && mainStack.currentItem.focusSearch) {
                mainStack.currentItem.focusSearch()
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

    FolderDrawer {
        id: folderDrawer
        enabled: root.currentViewMode === "main" && !root.wideScreen
        onFolderSelected: (folderId, folderName, folderRole) => {
            root.selectedFolderId = folderId
            root.selectedFolderRole = folderRole
            threadListModel.search("", folderId, false, folderRole)
            if (!root.wideScreen) {
                root.mobileShowingMessage = false
            }
        }
    }

    onCurrentViewModeChanged: {
        if (mainStack.depth === 0) {
            return
        }
        if (currentViewMode === "loading") {
            mainStack.replace(loadingAccountsPage)
        } else if (currentViewMode === "welcome") {
            mainStack.replace(welcomeAddAccountPage)
        } else {
            mainStack.replace(threePanePage)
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

    Controls.StackView {
        id: mainStack
        anchors.fill: parent
        initialItem: !accountController.accountsLoaded
            ? loadingAccountsPage
            : (accountController.accountCount === 0 ? welcomeAddAccountPage : threePanePage)
    }

    ToastBanner {
        id: toastBanner
        anchors {
            bottom: parent.bottom
            horizontalCenter: parent.horizontalCenter
            bottomMargin: Theme.largeSpacing * 2
        }
    }
}
