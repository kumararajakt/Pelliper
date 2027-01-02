import QtQuick
import QtQuick.Controls as Controls
import com.pelliper.app
import "../components"

Controls.Page {
    id: welcomePage

    background: Rectangle {
        color: Theme.backgroundColor
    }

    signal addAccountRequested()

    PlaceholderView {
        anchors.centerIn: parent
        width: parent.width - Theme.largeSpacing * 4
        text: qsTr("Welcome to Pelliper")
        iconName: "mail-client"
        actionText: qsTr("Add Account")
        onActionTriggered: welcomePage.addAccountRequested()
    }
}
