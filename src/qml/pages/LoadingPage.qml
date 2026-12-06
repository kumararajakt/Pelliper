import QtQuick
import QtQuick.Controls as Controls

Controls.Page {
    Controls.BusyIndicator {
        anchors.centerIn: parent
        running: true
    }
}
