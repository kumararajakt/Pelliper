import QtQuick
import QtQuick.Controls as Controls
import com.pelliper.app
import "../components"

Controls.ApplicationWindow {
    id: msgWin
    width: 820
    height: 680
    visible: true
    color: Theme.backgroundColor
    title: messageController.subject.length > 0 ? messageController.subject : qsTr("Message")

    property double accountId: 0
    property double messageId: 0

    Component.onCompleted: {
        if (messageId > 0) {
            messageController.openMessage(accountId, messageId)
        }
    }

    onClosing: destroy()

    MessageViewPane {
        anchors.fill: parent
        showBackButton: false
    }
}
