import QtQuick
import Qt.labs.platform as Platform

Platform.MenuBar {
    id: menuBarRoot

    signal newMessageRequested()
    signal newViewerWindowRequested()
    signal calendarRequested()
    signal contactsRequested()
    signal addAccountRequested()
    signal settingsRequested()
    signal aboutRequested()

    Platform.Menu {
        title: qsTr("&File")
        Platform.MenuItem {
            text: qsTr("&New Message…")
            visible: accountController.accountCount > 0
            enabled: accountController.accountCount > 0
            shortcut: StandardKey.New
            onTriggered: menuBarRoot.newMessageRequested()
        }
        Platform.MenuItem {
            text: qsTr("New &Viewer Window")
            visible: accountController.accountCount > 0
            enabled: accountController.accountCount > 0
            onTriggered: menuBarRoot.newViewerWindowRequested()
        }
        Platform.MenuItem {
            text: qsTr("&Add Account…")
            onTriggered: menuBarRoot.addAccountRequested()
        }
        Platform.MenuItem {
            text: qsTr("&Settings…")
            shortcut: StandardKey.Preferences
            onTriggered: menuBarRoot.settingsRequested()
        }
        Platform.MenuSeparator {}
        Platform.MenuItem {
            text: qsTr("&Quit")
            role: Platform.MenuItem.QuitRole
            shortcut: StandardKey.Quit
            onTriggered: Qt.quit()
        }
    }

    Platform.Menu {
        title: qsTr("&View")
        Platform.MenuItem {
            text: appSettings.sidebarCollapsed ? qsTr("Show &Folders") : qsTr("Hide &Folders")
            onTriggered: appSettings.sidebarCollapsed = !appSettings.sidebarCollapsed
        }
        Platform.MenuItem {
            text: qsTr("&Calendar…")
            onTriggered: menuBarRoot.calendarRequested()
        }
        Platform.MenuItem {
            text: qsTr("C&ontacts…")
            onTriggered: menuBarRoot.contactsRequested()
        }
        Platform.MenuSeparator {}
        Platform.Menu {
            title: qsTr("&Folder Modes")
            Platform.MenuItemGroup {
                id: folderModeGroup
            }
            Platform.MenuItem {
                text: qsTr("&Unified")
                checkable: true
                checked: appSettings.folderMode === "unified"
                group: folderModeGroup
                onTriggered: {
                    appSettings.folderMode = "unified"
                    folderModel.folderMode = "unified"
                }
            }
            Platform.MenuItem {
                text: qsTr("&All Folders")
                checkable: true
                checked: appSettings.folderMode === "all"
                group: folderModeGroup
                onTriggered: {
                    appSettings.folderMode = "all"
                    folderModel.folderMode = "all"
                }
            }
        }
    }

    Platform.Menu {
        title: qsTr("&Help")
        Platform.MenuItem {
            text: qsTr("&About Pelliper")
            role: Platform.MenuItem.AboutRole
            onTriggered: menuBarRoot.aboutRequested()
        }
    }
}
