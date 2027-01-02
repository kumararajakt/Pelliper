import QtQuick
import QtQuick.Controls as Controls
import org.kde.kirigami as Kirigami
import com.pelliper.app

Kirigami.ApplicationWindow {
    id: msgWin
    width: 820
    height: 680
    visible: true
    color: Kirigami.Theme.backgroundColor
    title: messageController.subject.length > 0 ? messageController.subject : i18n("Message")

    property double accountId: 0
    property double messageId: 0

    Component.onCompleted: {
        if (messageId > 0) {
            messageController.openMessage(accountId, messageId)
        }
    }

    onClosing: destroy()

    pageStack.initialPage: Kirigami.Page {
        title: msgWin.title
        padding: 0
        globalToolBarStyle: Kirigami.ApplicationHeaderStyle.None

        MessageViewPane {
            anchors.fill: parent
            showBackButton: false
        }
    }
}
