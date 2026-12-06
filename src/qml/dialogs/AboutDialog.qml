import QtQuick
import QtQuick.Controls as Controls
import QtQuick.Layouts
import com.pelliper.app

Controls.Dialog {
    title: qsTr("About Pelliper")
    modal: true
    anchors.centerIn: Controls.Overlay.overlay
    standardButtons: Controls.Dialog.Close
    padding: Theme.largeSpacing

    ColumnLayout {
        spacing: Theme.smallSpacing
        Controls.Label {
            text: qsTr("Pelliper 0.1.0")
            font.bold: true
            font.pixelSize: Math.round(Theme.defaultFont.pixelSize > 0 ? Theme.defaultFont.pixelSize * 1.25 : 16)
        }
        Controls.Label {
            text: qsTr("Qt 6 email client")
            wrapMode: Text.WordWrap
        }
        Controls.Label {
            text: qsTr("Daemon status: %1").arg(daemonClient.statusText)
            opacity: 0.75
        }
    }
}
