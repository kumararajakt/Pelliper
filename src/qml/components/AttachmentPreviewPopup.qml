import QtQuick
import QtQuick.Controls as Controls
import QtQuick.Layouts
import com.pelliper.app

Controls.Popup {
    id: previewPopup
    property string attachmentTitle: ""
    property string attachmentMime: ""
    property string attachmentPath: ""

    modal: true
    anchors.centerIn: parent
    width: Math.min((parent ? parent.width : 800) - 40, 760)
    height: Math.min((parent ? parent.height : 640) - 40, 620)
    padding: Theme.largeSpacing

    ColumnLayout {
        anchors.fill: parent
        spacing: Theme.smallSpacing

        RowLayout {
            Layout.fillWidth: true
            Controls.Label {
                Layout.fillWidth: true
                text: previewPopup.attachmentTitle
                font.bold: true
                elide: Text.ElideRight
            }
            Controls.Button {
                text: qsTr("Open Externally")
                onClicked: {
                    if (previewPopup.attachmentPath.length > 0) {
                        Qt.openUrlExternally("file://" + previewPopup.attachmentPath)
                    }
                }
            }
            Controls.Button {
                text: qsTr("Close")
                onClicked: previewPopup.close()
            }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            color: Theme.alternateBackgroundColor
            border.width: 1
            border.color: Theme.separatorColor
            clip: true

            Image {
                anchors.fill: parent
                anchors.margins: 8
                visible: previewPopup.attachmentMime.startsWith("image/")
                fillMode: Image.PreserveAspectFit
                source: visible && previewPopup.attachmentPath.length > 0
                    ? ("file://" + previewPopup.attachmentPath)
                    : ""
            }

            Controls.Label {
                anchors.centerIn: parent
                visible: !previewPopup.attachmentMime.startsWith("image/")
                text: qsTr("Preview ready: %1\nClick 'Open Externally' to view in your PDF/document viewer.")
                    .arg(previewPopup.attachmentTitle)
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.WordWrap
            }
        }
    }
}
