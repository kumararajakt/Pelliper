import QtQuick
import QtQuick.Controls as Controls

Controls.MenuBar {
    id: menuBarRoot

    signal newMessageRequested()
    signal addAccountRequested()
    signal settingsRequested()
    signal aboutRequested()

    Controls.Menu {
        title: qsTr("&File")
        Controls.MenuItem {
            text: qsTr("&New Message…")
            icon.name: "mail-message-new"
            visible: accountController.accountCount > 0
            enabled: accountController.accountCount > 0
            onTriggered: menuBarRoot.newMessageRequested()
        }
        Controls.MenuItem {
            text: qsTr("&Add Account…")
            icon.name: "list-add-user"
            onTriggered: menuBarRoot.addAccountRequested()
        }
        Controls.MenuItem {
            text: qsTr("&Settings…")
            icon.name: "configure"
            onTriggered: menuBarRoot.settingsRequested()
        }
        Controls.MenuSeparator {}
        Controls.MenuItem {
            text: qsTr("&Quit")
            icon.name: "application-exit"
            onTriggered: Qt.quit()
        }
    }

    Controls.Menu {
        title: qsTr("&View")
        Controls.Menu {
            title: qsTr("&Folder Modes")
            Controls.ActionGroup {
                id: folderModeGroup
            }
            Controls.MenuItem {
                text: qsTr("&Unified")
                checkable: true
                checked: appSettings.folderMode === "unified"
                Controls.ActionGroup.group: folderModeGroup
                onTriggered: {
                    appSettings.folderMode = "unified"
                    folderModel.folderMode = "unified"
                }
            }
            Controls.MenuItem {
                text: qsTr("&All Folders")
                checkable: true
                checked: appSettings.folderMode === "all"
                Controls.ActionGroup.group: folderModeGroup
                onTriggered: {
                    appSettings.folderMode = "all"
                    folderModel.folderMode = "all"
                }
            }
        }
    }

    Controls.Menu {
        title: qsTr("&Help")
        Controls.MenuItem {
            text: qsTr("&About Pelliper")
            icon.name: "help-about"
            onTriggered: menuBarRoot.aboutRequested()
        }
    }
}
