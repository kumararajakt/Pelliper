import QtQuick
import QtQuick.Controls as Controls

Controls.Drawer {
    id: drawerRoot

    signal folderSelected(var folderId, string folderName, string folderRole)

    edge: Qt.LeftEdge
    modal: true
    width: 240
    height: parent ? parent.height : 600
    padding: 0

    contentItem: FolderSidebar {
        anchors.fill: parent
        onFolderSelected: (folderId, folderName, folderRole) => {
            drawerRoot.folderSelected(folderId, folderName, folderRole)
            drawerRoot.close()
        }
    }
}
