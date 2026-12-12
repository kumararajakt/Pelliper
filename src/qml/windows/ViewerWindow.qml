import QtQuick
import QtQuick.Controls as Controls
import com.pelliper.app
import "../pages"

Controls.ApplicationWindow {
    id: viewerWin
    width: 1120
    height: 740
    visible: true
    color: Theme.backgroundColor
    title: qsTr("Pelliper — Viewer")

    property double selectedFolderId: 0
    property string selectedFolderRole: "inbox"

    onClosing: destroy()

    MailPage {
        anchors.fill: parent
        wideScreen: viewerWin.width >= 720
        selectedFolderId: viewerWin.selectedFolderId
        selectedFolderRole: viewerWin.selectedFolderRole
        onFolderSelected: (folderId, folderName, folderRole) => {
            viewerWin.selectedFolderId = folderId
            viewerWin.selectedFolderRole = folderRole
            threadListModel.search("", folderId, false, folderRole)
        }
    }
}
