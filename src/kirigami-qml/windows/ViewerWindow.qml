import QtQuick
import QtQuick.Controls as Controls
import org.kde.kirigami as Kirigami
import com.pelliper.app

Kirigami.ApplicationWindow {
    id: viewerWin
    width: 1120
    height: 740
    visible: true
    color: Kirigami.Theme.backgroundColor
    title: i18n("Pelliper — Viewer")

    property double selectedFolderId: 0
    property string selectedFolderRole: "inbox"

    onClosing: destroy()

    pageStack.initialPage: Kirigami.Page {
        title: viewerWin.title
        padding: 0
        globalToolBarStyle: Kirigami.ApplicationHeaderStyle.None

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
}
