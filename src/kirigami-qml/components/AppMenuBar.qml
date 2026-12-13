import QtQuick
import QtQuick.Controls as Controls

Controls.MenuBar {
    id: menuBarRoot

    signal newMessageRequested()
    signal newViewerWindowRequested()
    signal calendarRequested()
    signal contactsRequested()
    signal addAccountRequested()
    signal settingsRequested()
    signal aboutRequested()

    Controls.Menu {
        title: i18n("&File")
        Controls.MenuItem {
            text: i18n("&New Message…")
            icon.name: "mail-message-new"
            visible: accountController.accountCount > 0
            enabled: accountController.accountCount > 0
            onTriggered: menuBarRoot.newMessageRequested()
        }
        Controls.MenuItem {
            text: i18n("New &Viewer Window")
            icon.name: "window-new"
            visible: accountController.accountCount > 0
            enabled: accountController.accountCount > 0
            onTriggered: menuBarRoot.newViewerWindowRequested()
        }
        Controls.MenuItem {
            text: i18n("&Add Account…")
            icon.name: "list-add-user"
            onTriggered: menuBarRoot.addAccountRequested()
        }
        Controls.MenuItem {
            text: i18n("&Settings…")
            icon.name: "configure"
            onTriggered: menuBarRoot.settingsRequested()
        }
        Controls.MenuSeparator {}
        Controls.MenuItem {
            text: i18n("&Quit")
            icon.name: "application-exit"
            onTriggered: Qt.quit()
        }
    }

    Controls.Menu {
        title: i18n("&View")
        Controls.MenuItem {
            text: appSettings.sidebarCollapsed ? i18n("Show &Folders") : i18n("Hide &Folders")
            onTriggered: appSettings.sidebarCollapsed = !appSettings.sidebarCollapsed
        }
        Controls.MenuItem {
            text: i18n("&Calendar…")
            icon.name: "view-calendar"
            onTriggered: menuBarRoot.calendarRequested()
        }
        Controls.MenuItem {
            text: i18n("C&ontacts…")
            icon.name: "view-pim-contacts"
            onTriggered: menuBarRoot.contactsRequested()
        }
        Controls.MenuSeparator {}
        Controls.Menu {
            title: i18n("&Folder Modes")
            Controls.ActionGroup {
                id: folderModeGroup
            }
            Controls.MenuItem {
                text: i18n("&Unified")
                checkable: true
                checked: appSettings.folderMode === "unified"
                Controls.ActionGroup.group: folderModeGroup
                onTriggered: {
                    appSettings.folderMode = "unified"
                    folderModel.folderMode = "unified"
                }
            }
            Controls.MenuItem {
                text: i18n("&All Folders")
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
        title: i18n("&Help")
        Controls.MenuItem {
            text: i18n("&About Pelliper")
            icon.name: "help-about"
            onTriggered: menuBarRoot.aboutRequested()
        }
    }
}
