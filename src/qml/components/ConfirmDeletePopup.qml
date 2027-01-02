import QtQuick
import QtQuick.Controls as Controls
import QtQuick.Layouts
import com.pelliper.app

Controls.Popup {
    id: confirmPopup
    signal confirmed()

    modal: true
    anchors.centerIn: parent
    width: Math.min((parent ? parent.width : 400) - 40, 360)
    padding: Theme.largeSpacing

    ColumnLayout {
        anchors.fill: parent
        spacing: Theme.largeSpacing
        Controls.Label {
            text: qsTr("Delete Message Permanently?")
            font.bold: true
        }
        Controls.Label {
            Layout.fillWidth: true
            text: qsTr("This will permanently remove the message from the server and cannot be undone.")
            wrapMode: Text.WordWrap
        }
        RowLayout {
            Layout.alignment: Qt.AlignRight
            Controls.Button {
                text: qsTr("Cancel")
                onClicked: confirmPopup.close()
            }
            Controls.Button {
                text: qsTr("Delete Permanently")
                highlighted: true
                palette.buttonText: Theme.highlightedTextColor
                palette.brightText: Theme.highlightedTextColor
                contentItem: Controls.Label {
                    text: parent.text
                    font: parent.font
                    color: Theme.highlightedTextColor
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                    elide: Text.ElideRight
                }
                onClicked: {
                    confirmPopup.confirmed()
                    confirmPopup.close()
                }
            }
        }
    }
}
