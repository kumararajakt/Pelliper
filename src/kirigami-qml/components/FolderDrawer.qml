import QtQuick
import org.kde.kirigami as Kirigami

Kirigami.OverlayDrawer {
    id: drawerRoot

    property bool wideScreen: true
    property real desktopWidth: 230
    signal folderSelected(var folderId, string folderName, string folderRole)

    edge: Qt.LeftEdge
    modal: !wideScreen
    drawerOpen: wideScreen
    handleVisible: !wideScreen
    width: wideScreen ? desktopWidth : 230
    leftPadding: 0
    rightPadding: 0
    topPadding: 0
    bottomPadding: 0

    contentItem: Item {
        implicitWidth: drawerRoot.width

        FolderSidebar {
            anchors.fill: parent
            onFolderSelected: (folderId, folderName, folderRole) => {
                drawerRoot.folderSelected(folderId, folderName, folderRole)
                if (!drawerRoot.wideScreen) {
                    drawerRoot.close()
                }
            }
        }

        MouseArea {
            visible: drawerRoot.wideScreen
            anchors.top: parent.top
            anchors.bottom: parent.bottom
            anchors.right: parent.right
            width: 6
            cursorShape: Qt.SplitHCursor
            property real startX: 0

            onPressed: (mouse) => {
                startX = mouse.x
            }
            onPositionChanged: (mouse) => {
                if (pressed) {
                    const nextWidth = drawerRoot.desktopWidth + (mouse.x - startX)
                    drawerRoot.desktopWidth = Math.max(160, Math.min(420, nextWidth))
                }
            }
        }
    }
}
