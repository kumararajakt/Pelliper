import QtQuick
import org.kde.kirigami as Kirigami

Kirigami.Page {
    id: welcomePage

    signal addAccountRequested()

    Kirigami.PlaceholderMessage {
        anchors.centerIn: parent
        width: parent.width - Kirigami.Units.largeSpacing * 4
        text: i18n("Welcome to Pelliper")
        icon.name: "mail-client"
        helpfulAction: Kirigami.Action {
            text: i18n("Add Account")
            icon.name: "list-add-user"
            onTriggered: welcomePage.addAccountRequested()
        }
    }
}
