import QtQuick
import QtQuick.Controls as Controls
import com.pelliper.app

Controls.Dialog {
    id: rawSourceDialog
    property alias rawText: rawSourceArea.text
    signal saveEmlRequested()

    title: qsTr("Message Source (.eml)")
    modal: true
    anchors.centerIn: Controls.Overlay.overlay
    width: 680
    height: 520
    padding: Theme.largeSpacing

    footer: Controls.DialogButtonBox {
        Controls.Button {
            text: qsTr("Save .eml…")
            icon.name: "document-save-as"
            onClicked: rawSourceDialog.saveEmlRequested()
        }
        Controls.Button {
            text: qsTr("Close")
            Controls.DialogButtonBox.buttonRole: Controls.DialogButtonBox.RejectRole
            onClicked: rawSourceDialog.close()
        }
    }

    Controls.ScrollView {
        anchors.fill: parent
        Controls.TextArea {
            id: rawSourceArea
            readOnly: true
            font.family: "monospace"
            wrapMode: TextEdit.NoWrap
        }
    }
}
