import QtQuick
import QtQuick.Controls as Controls
import org.kde.kirigami as Kirigami

Kirigami.Page {
    Controls.BusyIndicator {
        anchors.centerIn: parent
        running: true
    }
}
