import QtQuick
import QtQuick.Controls as Controls
import com.pelliper.app
import org.kde.kirigami as Kirigami
import "../components"

Kirigami.Page {
    globalToolBarStyle: Kirigami.ApplicationHeaderStyle.None
    id: mainPage

    property bool wideScreen: true
    property double selectedFolderId: 0
    property string selectedFolderRole: "inbox"
    property bool mobileShowingMessage: false

    signal folderSelected(var folderId, string folderName, string folderRole)
    signal openDrawerRequested()
    signal messageOpened()
    signal messageListRequested()
    signal replyRequested()
    signal replyAllRequested()
    signal forwardRequested()
    signal editAsNewRequested()
    signal composeToRequested(string address)

    title: i18n("Inbox")
    padding: 0

    function focusSearch() {
        messageListPane.focusSearch()
    }

    property int focusedPaneIndex: 1
    Shortcut {
        sequence: appSettings.shortcuts.cyclePaneFocus || ""
        enabled: sequence.length > 0
        onActivated: {
            mainPage.focusedPaneIndex = (mainPage.focusedPaneIndex + 1) % 3
            if (mainPage.focusedPaneIndex === 0 && folderSidebar.visible) {
                folderSidebar.forceActiveFocus()
            } else if (mainPage.focusedPaneIndex === 1) {
                messageListPane.forceActiveFocus()
            } else {
                messageViewPane.forceActiveFocus()
            }
        }
    }

    Controls.SplitView {
        anchors.fill: parent
        orientation: Qt.Horizontal

        handle: Item {
            implicitWidth: 5
            Rectangle {
                anchors.horizontalCenter: parent.horizontalCenter
                width: 1
                height: parent.height
                color: Theme.separatorColor
            }
        }

        FolderSidebar {
            id: folderSidebar
            Accessible.role: Accessible.Pane
            Accessible.name: i18n("Folder Sidebar")
            visible: mainPage.wideScreen && !appSettings.sidebarCollapsed
            Controls.SplitView.preferredWidth: (mainPage.wideScreen && !appSettings.sidebarCollapsed) ? 230 : 0
            Controls.SplitView.minimumWidth: (mainPage.wideScreen && !appSettings.sidebarCollapsed) ? 160 : 0
            Controls.SplitView.maximumWidth: 420
            onFolderSelected: (folderId, folderName, folderRole) => {
                mainPage.folderSelected(folderId, folderName, folderRole)
            }
            onSavedSearchSelected: (query) => {
                messageListPane.searchFor(query)
            }
        }

        MessageListPane {
            id: messageListPane
            Accessible.role: Accessible.Pane
            Accessible.name: i18n("Message List")
            visible: mainPage.wideScreen || !mainPage.mobileShowingMessage
            activeFolderId: mainPage.selectedFolderId
            activeFolderRole: mainPage.selectedFolderRole
            showDrawerButton: !mainPage.wideScreen
            Controls.SplitView.preferredWidth: mainPage.wideScreen ? 360 : mainPage.width
            Controls.SplitView.fillWidth: !mainPage.wideScreen
            Controls.SplitView.minimumWidth: mainPage.wideScreen ? 240 : 0
            onOpenDrawerRequested: mainPage.openDrawerRequested()
            onMessageSelected: (accountId, messageId, senderName, subject, snippet) => {
                messageController.openMessage(accountId, messageId)
                mainPage.messageOpened()
            }
        }

        MessageViewPane {
            id: messageViewPane
            Accessible.role: Accessible.Pane
            Accessible.name: i18n("Message View")
            visible: mainPage.wideScreen || mainPage.mobileShowingMessage
            showBackButton: !mainPage.wideScreen
            Controls.SplitView.fillWidth: true
            Controls.SplitView.minimumWidth: mainPage.wideScreen ? 320 : 0
            onBackRequested: mainPage.messageListRequested()
            onReplyRequested: mainPage.replyRequested()
            onReplyAllRequested: mainPage.replyAllRequested()
            onForwardRequested: mainPage.forwardRequested()
            onEditAsNewRequested: mainPage.editAsNewRequested()
            onComposeToRequested: (address) => mainPage.composeToRequested(address)
            onSearchAddressRequested: (address) => messageListPane.searchFor(address)
        }
    }
}
