import QtQuick
import QtQuick.Controls as Controls
import QtQuick.Layouts
import com.pelliper.app

Controls.Popup {
    id: moveFolderPopup
    property double accountId: 0
    signal folderChosen(var folderId)

    modal: true
    anchors.centerIn: parent
    width: Math.min((parent ? parent.width : 400) - 40, 340)
    height: Math.min((parent ? parent.height : 400) - 40, 360)
    padding: Theme.largeSpacing

    ColumnLayout {
        anchors.fill: parent
        spacing: Theme.smallSpacing
        Controls.Label {
            text: qsTr("Move Message to Folder")
            font.bold: true
        }
        ListView {
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            model: folderModel
            delegate: Controls.ItemDelegate {
                width: ListView.view.width
                visible: !model.isHeader && !model.isUnified && model.folderId > 0
                    && model.accountId === moveFolderPopup.accountId
                height: visible ? implicitHeight : 0
                text: model.name
                onClicked: {
                    moveFolderPopup.folderChosen(model.folderId)
                    moveFolderPopup.close()
                }
            }
        }
        Controls.Button {
            Layout.alignment: Qt.AlignRight
            text: qsTr("Cancel")
            onClicked: moveFolderPopup.close()
        }
    }
}
