import QtQuick
import QtQuick.Controls as Controls
import com.pelliper.app

Controls.Page {
    background: Rectangle {
        color: Theme.backgroundColor
    }

    Controls.BusyIndicator {
        anchors.centerIn: parent
        running: true
    }
}
